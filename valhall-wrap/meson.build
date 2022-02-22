if host_machine.cpu_family() == 'aarch64'
  xml_file = 'v10.xml'
  add_global_arguments('-DPAN_ARCH=10', language: 'c')
else
  xml_file = 'valhall.xml'
  add_global_arguments('-DPAN_ARCH=9', language: 'c')
endif

valhall_disassemble_c = custom_target(
  'valhall_disassemble.c',
  input : ['disasm.py', 'ISA.xml'],
  output : 'valhall_disassemble.c',
  command : [ prog_python, '@INPUT@' ],
  capture : true,
  depend_files : files('valhall.py'),
)

dis_lib = static_library(
  'valhall_disassemble',
  valhall_disassemble_c,
  include_directories : inc,
)

pack_h = custom_target(
  'pack.h',
  input : ['gen_pack.py', xml_file],
  output : 'pack.h',
  command : [ prog_python, '@INPUT@' ],
  capture : true,
)

idep_pack_h = declare_dependency(
  sources : [pack_h],
  include_directories : include_directories('.'),
)

executable(
  'disassembler',
  'disassembler.c',
  include_directories : inc,
  link_with : dis_lib,
)
