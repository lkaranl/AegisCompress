# Desktop file
desktop_file = i18n.merge_file(
  input: 'com.github.aegiscompress.desktop.in',
  output: 'com.github.aegiscompress.desktop',
  type: 'desktop',
  po_dir: '../po',
  install: true,
  install_dir: get_option('datadir') / 'applications'
)

# Validação do desktop file
desktop_utils = find_program('desktop-file-validate', required: false)
if desktop_utils.found()
  test('Validate desktop file', desktop_utils,
    args: [desktop_file]
  )
endif

# Appdata/metainfo
appstream_file = i18n.merge_file(
  input: 'com.github.aegiscompress.appdata.xml.in',
  output: 'com.github.aegiscompress.appdata.xml',
  po_dir: '../po',
  install: true,
  install_dir: get_option('datadir') / 'metainfo'
)

# Validação do appstream
appstream_util = find_program('appstream-util', required: false)
if appstream_util.found()
  test('Validate appstream file', appstream_util,
    args: ['validate', appstream_file]
  )
endif

# Esquemas GSettings
install_data('com.github.aegiscompress.gschema.xml',
  install_dir: get_option('datadir') / 'glib-2.0/schemas'
)

# Compilar esquemas para teste (opcional)
# compiled = gnome.compile_schemas(depend_files: 'com.github.aegiscompress.gschema.xml')
