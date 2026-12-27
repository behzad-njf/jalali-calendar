po_fs = import('fs')
python3 = find_program('python3', required: true)
mo_compiler = meson.project_source_root() / 'tools' / 'compile-mo.py'

i18n_targets = []
foreach lang : po_fs.read('LINGUAS').split('\n')
  lang = lang.strip()
  if lang == '' or lang.startswith('#')
    continue
  endif
  i18n_targets += custom_target(
    'catalog-' + lang,
    input: lang + '.po',
    output: lang + '.mo',
    command: [python3, mo_compiler, '@INPUT@', '@OUTPUT@'],
    build_by_default: true,
    install: true,
    install_dir: get_option('localedir') / lang / 'LC_MESSAGES',
  )
endforeach
