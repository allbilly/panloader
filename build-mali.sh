python3 valhall-wrap/gen_pack.py valhall-wrap/valhall.xml > build/pack.h && arm-linux-gnueabihf-gcc-10 mali0.c bmp.c -I include/ -I valhall-wrap/ -pthread -ldl -Wall && u a.out
