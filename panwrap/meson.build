
srcs = [
    'panwrap-syscall.c',
    'panwrap-util.c',
    'panwrap-mmap.c',
    'egl_wrap.c',
    'panfrost.c',
    '../valhall-wrap/decode.c',
    '../valhall-wrap/miniwrap.c',
    '../valhall-wrap/pan_core.c',
    valhall_disassemble_c,
]

shared_library(
    'panwrap',
    srcs,
    include_directories: inc,
    dependencies: [
        common_dep, idep_pack_h,
    ],
    install: true,
)
