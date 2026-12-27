dep_xfce4panel = dependency('libxfce4panel-2.0', required: true)
dep_xfce4ui = dependency('libxfce4ui-2', required: true)
dep_gtk3 = dependency('gtk+-3.0', required: true)
dep_glib = dependency('glib-2.0', required: true)
dep_xfconf = dependency('libxfconf-0', required: true)
dep_gio = dependency('gio-2.0', required: true)
dep_x11 = dependency('x11', required: false)

plugin_deps = [
  dep_xfce4panel,
  dep_xfce4ui,
  dep_gtk3,
  dep_glib,
  dep_xfconf,
  dep_gio,
  pc_core_dep,
]
if dep_x11.found()
  plugin_deps += dep_x11
endif

plugin_dir = dep_xfce4panel.get_variable(pkgconfig: 'libdir') \
             / 'xfce4' / 'panel' / 'plugins'

shared_module('persian-calendar',
  'persian-calendar.c',
  'pc-theme.c',
  'pc-user-events.c',
  'pc-dateparse.c',
  dependencies: plugin_deps,
  name_prefix: 'lib',
  install: true,
  install_dir: plugin_dir,
)

configure_file(
  input: 'persian-calendar.desktop.in',
  output: 'persian-calendar.desktop',
  copy: true,
  install: true,
  install_dir: get_option('datadir') / 'xfce4' / 'panel' / 'plugins',
)

install_data('../data/persian-calendar.desktop',
  install_dir: get_option('datadir') / 'applications',
)

install_data('../data/persian-calendar.svg',
  install_dir: get_option('datadir') / 'icons' / 'hicolor' / 'scalable' / 'apps',
)
