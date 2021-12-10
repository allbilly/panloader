set -e
python3 ~/mesa/src/panfrost/bifrost/valhall/asm.py vs.asm vs.bin
python3 ~/mesa/src/panfrost/bifrost/valhall/asm.py vary.asm vary.bin
python3 ~/mesa/src/panfrost/bifrost/valhall/asm.py fs.asm fs.bin
python3 valhall-wrap/gen_pack.py valhall-wrap/valhall.xml > build/pack.h
arm-linux-gnueabihf-gcc-10 mali0.c bmp.c -I include/ -I valhall-wrap/ -pthread -ldl -Wall
u a.out
#u vs.bin
#u vary.bin
#u fs.bin
