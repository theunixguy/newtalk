#!/usr/bin/env python3
"""Send and validate standard NTALK protocol requests."""

import argparse
import os
import socket
import struct
import sys

LEAVE_INVITE = 0
LOOK_UP = 1
SUCCESS = 0


def talk_address(address, port):
    return struct.pack(
        "!HH4sII", socket.AF_INET, port,
        socket.inet_aton(address), 0, 0
    )


def username(value):
    encoded = value.encode("ascii")
    if not encoded or len(encoded) > 11:
        raise argparse.ArgumentTypeError("Invalid NTALK username length")
    return encoded


parser = argparse.ArgumentParser()
parser.add_argument("operation", choices=["leave", "lookup"])
parser.add_argument("daemon")
parser.add_argument("sender", type=username)
parser.add_argument("recipient", type=username)
parser.add_argument("address")
parser.add_argument("port", type=int)
args = parser.parse_args()

operation = LEAVE_INVITE if args.operation == "leave" else LOOK_UP

with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
    sock.settimeout(5)
    sock.connect((args.daemon, 518))
    source, source_port = sock.getsockname()

    message = (
        struct.pack("!BBBBI", 1, operation, 0, 0, 0)
        + talk_address(
            args.address if operation == LEAVE_INVITE else "0.0.0.0",
            args.port if operation == LEAVE_INVITE else 0
        )
        + talk_address(source, source_port)
        + struct.pack(
            "!I12s12s16s", os.getpid(),
            args.sender, args.recipient, b""
        )
    )

    if len(message) != 84:
        sys.exit("Invalid request size")

    sock.send(message)
    response = sock.recv(256)

if len(response) != 24:
    sys.exit(f"Unexpected response size: {len(response)}")

version, kind, answer, _, invite_id, family, port, address, _, _ = \
    struct.unpack("!BBBBIHH4sII", response)

address = socket.inet_ntoa(address)

if version != 1 or kind != operation or answer != SUCCESS:
    sys.exit(f"FAIL: version={version} type={kind} answer={answer}")

if operation == LOOK_UP:
    if family != socket.AF_INET or (address, port) != (args.address, args.port):
        sys.exit(
            f"FAIL: expected {args.address}:{args.port}, "
            f"received {address}:{port}"
        )
    print(f"PASS: LOOK_UP returned {address}:{port}")
else:
    print(f"PASS: LEAVE_INVITE accepted, id={invite_id}")
