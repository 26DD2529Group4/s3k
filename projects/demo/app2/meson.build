tutorial_app_name = 'app2'
tutorial_app_index = 2
tutorial_app_sources = files(
  'head.S',
  'main.c',
  'secdec.h',
  'secdec.c',
  'trap_handler.h',
  'trap_handler.c',
)

# Keep faulting App2 memory operations in the 32-bit instruction set decoded by its handler.
base_app_c_args = tutorial_app_c_args
tutorial_app_c_args = base_app_c_args + ['-march=rv64ima_zicsr']

subdir('tutorial_app')
tutorial_app_c_args = base_app_c_args

app2_elf = tutorial_app_elf
