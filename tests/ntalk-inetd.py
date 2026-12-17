#!/usr/bin/env python3
"""Minimal inetd-style launcher for isolated NTALK tests."""

import grp
import os
import pwd
import select
import signal
import socket
import subprocess
import sys

if len(sys.argv) < 2:
    sys.exit("Usage: ntalk-inetd.py daemon [daemon arguments]")

if os.geteuid() != 0:
    sys.exit("Root is required to initialize the test socket")

if os.stat("/proc/self/ns/net").st_ino == os.stat("/proc/1/ns/net").st_ino:
    sys.exit("Refusing to run in the initial network namespace")

uid = pwd.getpwnam("nobody").pw_uid
gid = grp.getgrnam("tty").gr_gid

sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
sock.bind(("0.0.0.0", 518))

# Drop privileges before starting any daemon.
os.setgroups([])
os.setgid(gid)
os.setuid(uid)

child = None


def stop(signum, frame):
    raise SystemExit(0)


signal.signal(signal.SIGTERM, stop)
signal.signal(signal.SIGINT, stop)

try:
    while True:
        # Wait for an incoming request, just like inetd.
        select.select([sock], [], [])

        child = subprocess.Popen(
            sys.argv[1:],
            stdin=sock,
            stdout=sock
        )

        status = child.wait()
        child = None

        if status != 0:
            sys.exit(f"talkd exited with status {status}")

        # A normal idle exit returns us to the listening state.
finally:
    if child is not None and child.poll() is None:
        child.terminate()
        child.wait()

    sock.close()
