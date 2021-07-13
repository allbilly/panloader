python3 asm.py test.asm dump.bin && adb push dump.bin /data/local/tmp/ && adb shell 'LD_PRELOAD=/data/local/tmp/panwrap.so /data/local/tmp/test-kernel /data/local/tmp/hello.cl'  
