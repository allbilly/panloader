mkdir -p build
python3 valhall-wrap/gen_pack.py valhall-wrap/valhall.xml > build/pack.h
aarch64-linux-android30-clang panwrap/*.c -I include/ -I valhall-wrap/ -I build/ valhall-wrap/*.c -shared -fPIC -o build/panwrap.so -Wall
adb push build/panwrap.so /data/local/tmp/panwrap.so

