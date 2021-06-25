srcs = [
    'panwrap-syscall.c',
    'panwrap-util.c',
    'panwrap-mmap.c',
    'egl_wrap.c',
    'panfrost.c',
]

shared_library(
    'panwrap',
    srcs,
    include_directories: inc,
    dependencies: [
        common_dep,
    ],
    install: true,
)
