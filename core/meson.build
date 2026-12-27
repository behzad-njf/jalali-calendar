pc_core_inc = include_directories('.')

pc_core = static_library('pc-core',
  files(
    'pc-jalali.c',
    'pc-hijri.c',
    'pc-events.c',
    'pc-format.c',
    'pc-i18n.c',
    'pc-dateinfo.c',
  ),
  include_directories: pc_core_inc,
  dependencies: libm,
)

pc_core_dep = declare_dependency(
  link_with: pc_core,
  include_directories: pc_core_inc,
  dependencies: libm,
)
