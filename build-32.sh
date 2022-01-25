#!/bin/bash
set -e
cd $(dirname "$0")
mkdir -p build
python3 valhall-wrap/gen_pack.py valhall-wrap/valhall.xml > build/pack.h
python3 valhall-wrap/disasm.py valhall-wrap/ISA.xml > valhall-wrap/disassemble.c
32 --bind . /tmp/panloader --chdir /tmp/panloader gcc -g panwrap/*.c -I include/ -I valhall-wrap/ -I build/ valhall-wrap/*.c -shared -fPIC -o /tmp/panwrap.so -Wall -ldw -lelf
