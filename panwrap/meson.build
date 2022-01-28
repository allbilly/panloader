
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

panwrap_tmp = shared_library(
    'panwrapx',
    srcs,
    include_directories: inc,
    dependencies: [
        common_dep, idep_pack_h,
    ],
)

custom_target(
    'panwrap',
    input : [ panwrap_tmp ],
    output : 'libpanwrap.so',
    command : [ 'cp', '--remove-destination', '@INPUT@', '@OUTPUT@' ],
    build_by_default : true,
)
