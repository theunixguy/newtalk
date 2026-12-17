#!/usr/bin/env bash
set -euo pipefail

wrap=ON
nat=0

usage() {
    echo "Usage: $0 [--nat] [--without-tcp-wrappers]"
    echo
    echo "  --nat                       Configure TCP ports 62000-62007"
    echo "  --without-tcp-wrappers      Build without libwrap"
    echo
    echo "Builds and installs YTalk and talkd."
    echo "Does not modify firewall or service-manager configuration."
}

while [[ $# -gt 0 ]]; do
    case "$1" in
        --nat) nat=1 ;;
        --without-tcp-wrappers) wrap=OFF ;;
        --help|-h) usage; exit 0 ;;
        *) usage >&2; exit 1 ;;
    esac
    shift
done

if [[ $EUID -eq 0 ]]; then
    echo "Run as a normal user with sudo access." >&2
    exit 1
fi

root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
build="$root/build/install"

mkdir -p "$build/ytalk"

echo "=== Building YTalk ==="
(
    cd "$build/ytalk"
    "$root/ytalk/configure" --prefix=/usr/local
    make -j2
)

echo "=== Building talkd ==="
cmake -S "$root/netkit-ntalk" -B "$build/netkit-ntalk" \
    -DNEWTALK_USE_TCP_WRAPPERS="$wrap"

cmake --build "$build/netkit-ntalk" --parallel 2

echo "=== Installing binaries ==="

sudo install -d -o root -g root -m 0755 \
    /usr/local/libexec/newtalk /usr/local/etc

sudo install --backup=numbered -o root -g root -m 0755 \
    "$build/ytalk/src/ytalk" \
    /usr/local/bin/ytalk

sudo install --backup=numbered -o root -g root -m 0755 \
    "$build/netkit-ntalk/talkd/in.ntalkd" \
    /usr/local/libexec/newtalk/in.ntalkd

if [[ $nat -eq 1 ]]; then
    echo "=== Configuring global TCP listener range ==="

    if sudo grep -Eq '^[[:space:]]*tcp-port-range[[:space:]]' \
        /usr/local/etc/ytalkrc 2>/dev/null; then
        echo "Existing TCP port range preserved:"
        sudo grep 'tcp-port-range' /usr/local/etc/ytalkrc
    else
        printf '\n# NewTalk NAT listener range\ntcp-port-range 62000 62007\n' |
            sudo tee -a /usr/local/etc/ytalkrc
    fi
fi

echo
echo "NewTalk binaries installed successfully."
echo "See docs/DEPLOYMENT.md for service and firewall configuration."

/usr/local/bin/ytalk -v
