project('aegiscompress', 'c',
  version: '1.0.0',
  meson_version: '>= 0.58.0',
  default_options: ['warning_level=3',
                    'c_std=gnu11'],
)

i18n = import('i18n')
gnome = import('gnome')

# Dependências principais
gtk4_dep = dependency('gtk4', version: '>= 4.6.0')
adwaita_dep = dependency('libadwaita-1', version: '>= 1.1.0')
gio_dep = dependency('gio-2.0', version: '>= 2.66.0')
glib_dep = dependency('glib-2.0', version: '>= 2.66.0')
gobject_dep = dependency('gobject-2.0')
json_dep = dependency('json-glib-1.0')

# Configuração do aplicativo
config_h = configuration_data()
config_h.set_quoted('VERSION', meson.project_version())
config_h.set_quoted('PACKAGE_NAME', meson.project_name())
config_h.set_quoted('GETTEXT_PACKAGE', meson.project_name())
config_h.set_quoted('LOCALEDIR', get_option('prefix') / get_option('localedir'))

configure_file(
  output: 'config.h',
  configuration: config_h,
)

# Incluir diretório de configuração
add_project_arguments(
  '-I' + meson.current_build_dir(),
  language: 'c'
)

# Subdiretórios
subdir('src')
subdir('data')
subdir('po')

gnome.post_install(
  glib_compile_schemas: true,
  gtk_update_icon_cache: true,
  update_desktop_database: true,
)
