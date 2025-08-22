# Sources do aplicativo principal
sources = [
  'main.c',
  'aegis-application.c',
  'aegis-window.c',
  'aegis-compression.c',
  'aegis-decompression.c',
  'aegis-benchmark.c',
  'aegis-preferences.c',
  'aegis-utils.c',
]

# Headers
headers = [
  'aegis-application.h',
  'aegis-window.h',
  'aegis-compression.h',
  'aegis-decompression.h',
  'aegis-benchmark.h',
  'aegis-preferences.h',
  'aegis-utils.h',
]

# Recursos GResource
resources = gnome.compile_resources(
  'aegis-resources',
  '../data/aegis.gresource.xml',
  source_dir: '../data',
)

# Executável principal
executable('aegiscompress',
  sources + headers + resources,
  dependencies: [
    gtk4_dep,
    adwaita_dep,
    gio_dep,
    glib_dep,
    gobject_dep,
    json_dep,
  ],
  install: true,
)
