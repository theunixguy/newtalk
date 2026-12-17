#!/usr/bin/env bash
set -euo pipefail

if [[ $EUID -ne 0 ]]; then
    echo "Run this isolated test using sudo."
    exit 1
fi

root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
binary="${NEWTALK_TALKD_BINARY:-$root/build/netkit-ntalk-debian/talkd/in.ntalkd}"

if [[ ! -f "$binary" || ! -x "$binary" ]]; then
    echo "Invalid daemon executable: $binary" >&2
    exit 1
fi

echo "=== Daemon executable: $binary ==="

server="newtalk-server-$$"
router="newtalk-router-$$"
peer="newtalk-peer-$$"

created=()
daemon_pid=""
peer_daemon_pid=""
tcp_pid=""
hosts_created=0

tmp=$(mktemp -d)
hostsdir="/etc/netns/$server"
peer_hostsdir="/etc/netns/$peer"
peer_hosts_created=0

cleanup() {
    if [[ -n "$tcp_pid" ]]; then
        kill "$tcp_pid" 2>/dev/null || true
        wait "$tcp_pid" 2>/dev/null || true
    fi

    if [[ -n "$daemon_pid" ]]; then
        kill "$daemon_pid" 2>/dev/null || true
        wait "$daemon_pid" 2>/dev/null || true
    fi

    if [[ -n "$peer_daemon_pid" ]]; then
        kill "$peer_daemon_pid" 2>/dev/null || true
        wait "$peer_daemon_pid" 2>/dev/null || true
    fi

    for ns in "${created[@]}"; do
        ip netns del "$ns" 2>/dev/null || true
    done

    if [[ $hosts_created -eq 1 ]]; then
        rm -rf -- "$hostsdir"
    fi

    if [[ $peer_hosts_created -eq 1 ]]; then
        rm -rf -- "$peer_hostsdir"
    fi

    rm -rf -- "$tmp"
}

trap cleanup EXIT
trap 'exit 130' INT TERM HUP

chmod 755 "$tmp"
install -m 0755 -o root -g root "$binary" "$tmp/in.ntalkd"

echo "=== Creating isolated network namespaces ==="

for ns in "$server" "$router" "$peer"; do
    ip netns add "$ns"
    created+=("$ns")
    ip -n "$ns" link set lo up
done

ip link add ntsrv netns "$server" type veth \
    peer name ntlan netns "$router"

ip link add ntwan netns "$router" type veth \
    peer name ntpeer netns "$peer"

ip -n "$server" addr add 10.78.0.2/24 dev ntsrv
ip -n "$router" addr add 10.78.0.1/24 dev ntlan
ip -n "$router" addr add 198.51.100.1/24 dev ntwan
ip -n "$peer" addr add 198.51.100.2/24 dev ntpeer

ip -n "$server" link set ntsrv up
ip -n "$router" link set ntlan up
ip -n "$router" link set ntwan up
ip -n "$peer" link set ntpeer up

ip -n "$server" route add default via 10.78.0.1
ip -n "$peer" route add default via 198.51.100.1

# Provide local DNS names without contacting external resolvers.
mkdir -p /etc/netns
mkdir "$hostsdir"
hosts_created=1

cat > "$hostsdir/hosts" <<'HOSTS'
127.0.0.1 localhost
10.78.0.1 lab-router
10.78.0.2 lab-server
198.51.100.1 lab-public
198.51.100.2 lab-peer
HOSTS

# Resolve the unchanged system hostname inside each namespace.
printf '127.0.1.1 %s\n' "$(hostname)" >> "$hostsdir/hosts"

echo "=== Configuring simulated NAT router ==="

ip netns exec "$router" sysctl -qw net.ipv4.ip_forward=1

ip netns exec "$router" nft -f - <<'NFT'
table ip newtalk_test {
    chain prerouting {
        type nat hook prerouting priority dstnat;
        policy accept;

        iifname "ntwan" ip daddr 198.51.100.1 \
            udp dport 518 dnat to 10.78.0.2

        iifname "ntwan" ip daddr 198.51.100.1 \
            tcp dport 62000-62007 dnat to 10.78.0.2
    }

    chain postrouting {
        type nat hook postrouting priority srcnat;
        policy accept;

        oifname "ntwan" ip saddr 10.78.0.0/24 masquerade
    }
}
NFT

probe() {
    local ns=$1
    shift
    ip netns exec "$ns" python3 "$root/tests/ntalk-probe.py" "$@"
}

start_daemon() {
    ip netns exec "$server" python3 \
        "$root/tests/ntalk-inetd.py" "$tmp/in.ntalkd" "$@" &

    daemon_pid=$!

    for ((i=0; i<50; i++)); do
        kill -0 "$daemon_pid" 2>/dev/null || return 1

        if ip netns exec "$server" ss -H -lun 'sport = :518' | grep -q .; then
            return 0
        fi

        sleep 0.1
    done

    echo "Daemon failed to start"
    return 1
}

stop_daemon() {
    kill "$daemon_pid" 2>/dev/null || true
    wait "$daemon_pid" 2>/dev/null || true
    daemon_pid=""
}

echo "=== Starting NAT-aware daemon ==="

start_daemon -N 198.51.100.1 -P 62000-62007

if [[ ${1:-} == --interactive ]]; then
    mkdir "$peer_hostsdir"
    peer_hosts_created=1
    cp "$hostsdir/hosts" "$peer_hostsdir/hosts"

    ip netns exec "$peer" python3 \
        "$root/tests/ntalk-inetd.py" "$tmp/in.ntalkd" &

    peer_daemon_pid=$!

    for ((i=0; i<50; i++)); do
        kill -0 "$peer_daemon_pid" 2>/dev/null || exit 1

        if ip netns exec "$peer" ss -H -lun 'sport = :518' | grep -q .; then
            break
        fi
        sleep 0.1
    done

    ip netns exec "$peer" ss -H -lun 'sport = :518' | grep -q .

    echo "=== Interactive NAT laboratory ready ==="
    echo "Server namespace: $server"
    echo "Server private IP: 10.78.0.2"
    echo "Server public IP: 198.51.100.1"
    echo "Peer namespace: $peer"
    echo "Peer IP: 198.51.100.2"
    echo
    read -r -p "Exit both clients, then press Enter to clean up: " _
    exit 0
fi

echo "=== Test 1: Register private invitation ==="

probe "$server" leave 10.78.0.2 caller callee 10.78.0.2 62001

echo "=== Test 2: Internal lookup ==="

probe "$router" lookup 10.78.0.2 callee caller 10.78.0.2 62001

echo "=== Test 3: External lookup through NAT ==="

probe "$peer" lookup 198.51.100.1 callee caller 198.51.100.1 62001

echo "=== Test 4: Port outside configured range ==="

probe "$server" leave 10.78.0.2 caller2 callee2 10.78.0.2 61999
probe "$peer" lookup 198.51.100.1 callee2 caller2 10.78.0.2 61999

echo "=== Test 5: Actual TCP connection through NAT ==="

ip netns exec "$server" python3 -c '
import socket
with socket.socket() as s:
    s.settimeout(15)
    s.bind(("10.78.0.2", 62001))
    s.listen(1)
    conn, addr = s.accept()
    with conn:
        conn.settimeout(5)
        conn.sendall(conn.recv(1))
' &

tcp_pid=$!

for ((i=0; i<50; i++)); do
    if ip netns exec "$server" ss -H -ltn 'sport = :62001' | grep -q .; then
        break
    fi
    sleep 0.1
done

ip netns exec "$peer" python3 -c '
import socket
with socket.create_connection(("198.51.100.1", 62001), timeout=5) as s:
    s.sendall(b"X")
    if s.recv(1) != b"X":
        raise RuntimeError("TCP exchange failed")
print("PASS: TCP connection through NAT")
'

wait "$tcp_pid"
tcp_pid=""

echo "=== Test 6: NAT disabled ==="

stop_daemon
start_daemon

probe "$server" leave 10.78.0.2 caller callee 10.78.0.2 62001
probe "$peer" lookup 198.51.100.1 callee caller 10.78.0.2 62001

echo "=== Test 7: Packet length validation ==="

ip netns exec "$server" python3 -c '
import socket

with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as s:
    s.settimeout(1)
    s.connect(("10.78.0.2", 518))

    for length in (0, 1, 169):
        s.send(bytes(length))

        try:
            s.recv(256)
        except socket.timeout:
            print(f"PASS: Invalid datagram of {length} bytes discarded")
        else:
            raise RuntimeError(
                f"Unexpected response to {length}-byte datagram"
            )
'

# Verify the daemon remains responsive and retains its state.
probe "$peer" lookup 198.51.100.1 callee caller 10.78.0.2 62001

if [[ ${1:-} == --expiry ]]; then
    echo "=== Test 8: Invitation expiration ==="

    probe "$server" leave 10.78.0.2 oldcaller1 oldcallee1 10.78.0.2 62001
    probe "$server" leave 10.78.0.2 oldcaller2 oldcallee2 10.78.0.2 62002

    echo "Waiting 35 seconds..."
    sleep 35

    probe "$server" leave 10.78.0.2 freshcaller freshcallee 10.78.0.2 62003

    echo "Waiting another 27 seconds..."
    sleep 27

    probe "$peer" lookup 198.51.100.1 oldcallee1 oldcaller1 0.0.0.0 0 --not-here
    probe "$peer" lookup 198.51.100.1 oldcallee2 oldcaller2 0.0.0.0 0 --not-here
    probe "$peer" lookup 198.51.100.1 freshcallee freshcaller 10.78.0.2 62003

    echo "PASS: Expired invitations removed, newer invitation preserved"
fi

echo "=== All NAT laboratory tests passed ==="
