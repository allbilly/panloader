# panloader for rk3588, no hardware required

Compile the kernel module and get 

https://gitlab.com/icecream95/kbase-valhall

Now make a build/ directory, cd in, `meson` then `ninja`. You'll get a
libpanwrap.so out in build/panwrap/libpanwrap.so, LD_PRELOAD it in to
get a trace.

It should be safe enough to leave the library preloaded into your
shell, to make using debugging tools like gdb easier.
