srcs = [
    'trans-test.c',
    'pandev.c',
    'allocate.c',
    'assemble.c',
    'slow-framebuffer.c',
    'trans-builder.c'
]

X_dep = cc.find_library('X11', required: true)

executable(
    'panloader',
    srcs,
    include_directories: inc,
    dependencies: [common_dep, X_dep],
    link_args: common_exec_largs,
    install: true
)
