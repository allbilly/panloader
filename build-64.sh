#!/bin/bash
set -e
cd $(dirname "$0")
mkdir -p /tmp/plhd
python3 valhall-wrap/gen_pack.py valhall-wrap/valhall.xml > /tmp/plhd/pack.h
python3 valhall-wrap/disasm.py valhall-wrap/ISA.xml > /tmp/plhd/disassemble.c
gcc -g panwrap/*.c -I include/ -I valhall-wrap/ -I /tmp/plhd valhall-wrap/*.c -shared -fPIC -o /tmp/panwrap64.so -Wall -ldw -lelf
