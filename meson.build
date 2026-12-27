project('persian-calendar', 'c',
  version: '1.0.0',
  license: 'GPL-3.0-or-later',
  meson_version: '>= 1.0.0',
  default_options: [
    'c_std=gnu17',
    'warning_level=3',
    'optimization=3',
    'b_lto=true',
    'b_pie=true',
  ],
)

cc = meson.get_compiler('c')
libm = cc.find_library('m', required: false)

add_project_arguments(
  cc.get_supported_arguments([
    '-D_FORTIFY_SOURCE=3',
    '-fstack-protector-strong',
    '-Wshadow',
    '-Wformat=2',
    '-Wnull-dereference',
    '-Wvla',
    '-Wstrict-prototypes',
    '-Wmissing-prototypes',
    '-Wold-style-definition',
    '-Wpointer-arith',
    '-Wwrite-strings',
    '-Wundef',
    '-Wno-variadic-macros',
  ]),
  '-DPC_VERSION="@0@"'.format(meson.project_version()),
  '-DPC_LOCALEDIR="@0@"'.format(
    join_paths(get_option('prefix'), get_option('localedir'))),
  language: 'c',
)

subdir('core')

run_target('release-tarball',
  command: [
    find_program('tools/release.sh'),
    meson.project_version(),
    meson.project_source_root() / 'dist',
  ],
)
subdir('po')

if get_option('tests')
  subdir('tests')
endif

subdir('xfce')
