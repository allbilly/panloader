project('panloader', 'c',
        default_options: ['c_std=gnu11'])

if get_option('c_std') != 'gnu11'
    error('This project requires c_std be in gnu11 mode')
endif

cc = meson.get_compiler('c')
is_android = cc.get_define('__ANDROID__') == '1'

test_cc_flags = [
    '-O3',
    '-Wall',
    '-Wno-unused-parameter',
    '-Wno-sign-compare',
    '-Wextra',
    '-Werror-implicit-function-declaration',
    '-Werror-incompatible-pointer-types-discards-qualifiers',
    '-Werror-int-conversion',
    '-mfp16-format=ieee',
    '-U_FILE_OFFSET_BITS'
]
foreach flag: test_cc_flags
    if cc.has_argument(flag)
        add_global_arguments(flag, language: 'c')
    endif
endforeach

# Android only runs pie binaries
common_exec_largs = []
if is_android
    common_exec_largs += ['-pie']
endif
common_exec_largs += ['-pg']

m_dep = cc.find_library('m', required: true)
dl_dep = cc.find_library('dl', required: false)
pthread_dep = dependency('threads')

libpanfrost_decode_per_arch = []
foreach ver : ['4', '5', '6', '7', '9', '10']
  libpanfrost_decode_per_arch += cc.find_library('libpandecode-arch-v' + ver, dirs : meson.current_source_dir() + '/../../../../build/src/panfrost/lib/genxml')
endforeach

libpanfrost_decode_dep = cc.find_library('libpanfrost_decode', dirs : meson.current_source_dir() + '/../../../../build/src/panfrost/lib/genxml')
libpanfrost_midgard_dep = cc.find_library('libpanfrost_midgard_disasm', dirs : meson.current_source_dir() + '/../../../../build/src/panfrost/midgard')
libpanfrost_bifrost_dep = cc.find_library('libpanfrost_bifrost_disasm', dirs : meson.current_source_dir() + '/../../../../build/src/panfrost/bifrost')
libpanfrost_valhall_dep = cc.find_library('libpanfrost_valhall_disasm', dirs : meson.current_source_dir() + '/../../../../build/src/panfrost/bifrost/valhall')
libpanfrost_lib_dep = cc.find_library('libpanfrost_lib', dirs : meson.current_source_dir() + '/../../../../build/src/panfrost/lib')
libpanfrost_util_dep = cc.find_library('libpanfrost_util', dirs : meson.current_source_dir() + '/../../../../build/src/panfrost/util')
util_dep = cc.find_library('libmesa_util', dirs : meson.current_source_dir() + '/../../../../build/src/util')

common_dep = [
    m_dep,
    dl_dep,
    pthread_dep,
    libpanfrost_decode_dep,
    libpanfrost_decode_per_arch,
    libpanfrost_midgard_dep,
    libpanfrost_bifrost_dep,
    libpanfrost_valhall_dep,
    libpanfrost_lib_dep,
    libpanfrost_util_dep,
    util_dep,
    cc.find_library('stdc++', required: true),
]

if not cc.has_argument('-Werror=attributes')
    error('Compiler does not support -Werror=attributes')
endif

test_c_srcs = [
    ['__attribute__((packed))',
     'struct s { int a; } __attribute__((packed));'],
    ['__attribute__((constructor))',
     'void __attribute__((constructor)) f(){}'],
    ['__attribute__((format))',
     'void __attribute__((format (printf, 1, 2))) f(const char *, ...);'],
    ['__attribute__((nonnull))',
     'void __attribute__((nonnull(1))) f(void *);'],
    ['__attribute__((noreturn))',
     'void __attribute__((noreturn)) f(void);'],
    ['__builtin_offsetof()',
     'struct s { int a; }; int o = __builtin_offsetof(struct s, a);'],
]
foreach t: test_c_srcs
    _feat = t[0]
    _src = t[1]
    if not cc.compiles(_src, name: _feat + ' test', args: '-Werror=attributes')
        error('Compiler does not support ' + _feat)
    endif
endforeach

inc = [
        include_directories('include'),
        include_directories('..'),
]

subdir('include')
subdir('panwrap')
subdir('trace')
