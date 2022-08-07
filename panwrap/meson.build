srcs = [
    'panwrap-syscall.c',
    'panwrap-util.c',
    'panwrap-mmap.c',
    'panwrap-user-page.c',
    'egl_wrap.c',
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
