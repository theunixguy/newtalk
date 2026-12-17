#!/usr/bin/env python3
"""Minimal inetd-style launcher for isolated NTALK tests."""

import grp
import os
import pwd
import socket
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

# Reproduce the socket descriptors supplied by inetd.
os.dup2(sock.fileno(), 0)
os.dup2(sock.fileno(), 1)
sock.close()

# Never execute the experimental daemon as root.
os.setgroups([])
os.setgid(gid)
os.setuid(uid)

os.execv(sys.argv[1], sys.argv[1:])
