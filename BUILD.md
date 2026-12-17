# Build Instructions

## Tested platform

- Ubuntu 24.04 LTS, x86_64
- build-essential 12.10ubuntu1
- libncurses-dev 6.4+20240113-1ubuntu2.2

## Dependencies

    sudo apt install build-essential libncurses-dev

## YTalk 3.3.0

From the repository root:

    mkdir -p build/ytalk
    (cd build/ytalk && ../../ytalk/configure)
    make -C build/ytalk

Resulting executable:

    build/ytalk/src/ytalk

## Baseline results

2026-12-17: Original YTalk compiled and linked successfully
without source modifications.

Compiler warnings include ignored write() return values
and potential format string truncation.

Runtime testing has not yet been performed.
