python3 valhall-wrap/gen_pack.py valhall-wrap/valhall.xml > build/pack.h && python3 valhall-wrap/disasm.py valhall-wrap/ISA.xml > valhall-wrap/disassemble.c && aarch64-linux-android30-clang panwrap/*.c -I include/ -I valhall-wrap/ -I build/ valhall-wrap/*.c -shared -fPIC -ldl -o build/panwrap.so -Wall && adb push build/panwrap.so /data/local/tmp/panwrap.so

