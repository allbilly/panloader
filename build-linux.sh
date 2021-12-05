python3 valhall-wrap/gen_pack.py valhall-wrap/valhall.xml > build/pack.h && python3 valhall-wrap/disasm.py valhall-wrap/ISA.xml > valhall-wrap/disassemble.c && arm-linux-gnueabihf-gcc-10  panwrap/*.c -I include/ -I valhall-wrap/ -I build/ valhall-wrap/*.c -shared -fPIC -ldl -o build/panwrap.so -Wall && scp push build/panwrap.so rosenzweig.io:~/rosenzweig.io

