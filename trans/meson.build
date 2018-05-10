srcs = [
    'trans-test.c',
    'pandev.c',
    'allocate.c',
    'assemble.c',
    'slow-framebuffer.c',
    'trans-builder.c',
    'limare-swizzle.c'
]

if is_android
    X_dep = []
else
    X_dep = cc.find_library('X11', required: true)
endif

executable(
    'panloader',
    srcs,
    include_directories: inc,
    dependencies: [common_dep, X_dep],
    link_args: common_exec_largs,
    install: true
)
