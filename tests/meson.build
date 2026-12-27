test_core = executable('test-core',
  'test-core.c',
  dependencies: [pc_core_dep],
  install: false,
)

test('core', test_core,
  env: {
    'PC_TEST_LOCALEDIR': meson.project_build_root() / 'po',
  },
  depends: i18n_targets,
)

test_fuzz = executable('test-fuzz',
  'test-fuzz.c',
  dependencies: [pc_core_dep],
  install: false,
)

test('fuzz-boundaries', test_fuzz,
  timeout: 120,
  depends: i18n_targets,
)

test_user_events = executable('test-user-events',
  ['test-user-events.c', '../xfce/pc-user-events.c'],
  include_directories: include_directories('../xfce'),
  dependencies: [pc_core_dep, dependency('glib-2.0')],
  install: false,
)

test('user-events', test_user_events)

test_dateparse = executable('test-dateparse',
  ['test-dateparse.c', '../xfce/pc-dateparse.c'],
  include_directories: include_directories('../xfce'),
  dependencies: [pc_core_dep, dependency('glib-2.0')],
  install: false,
)

test('dateparse', test_dateparse,
  env: {
    'PC_TEST_LOCALEDIR': meson.project_build_root() / 'po',
  },
  depends: i18n_targets,
)

test_ui_smoke = executable('test-ui-smoke',
  ['test-ui-smoke.c',
   '../xfce/pc-theme.c',
   '../xfce/pc-dateparse.c'],
  include_directories: include_directories('../xfce'),
  dependencies: [pc_core_dep, dependency('gtk+-3.0')],
  install: false,
)

test('ui-smoke', test_ui_smoke,
  env: {
    'PC_TEST_LOCALEDIR': meson.project_build_root() / 'po',
    'ASAN_OPTIONS': 'detect_leaks=0:halt_on_error=1:abort_on_error=1',
  },
  depends: i18n_targets,
  timeout: 60,
)
