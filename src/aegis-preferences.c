#include "config.h"
#include <glib/gi18n.h>
#include "aegis-preferences.h"

struct _AegisPreferences
{
  AdwPreferencesWindow parent_instance;
  
  /* Template widgets */
  AdwActionRow *default_output_row;
  AdwActionRow *cleanup_days_row;
  AdwActionRow *default_level_row;
  AdwActionRow *default_threads_row;
  AdwActionRow *enable_zip_row;
  AdwActionRow *enable_tar_gz_row;
  AdwActionRow *enable_tar_xz_row;
  AdwActionRow *enable_zstd_row;
  AdwActionRow *show_advanced_row;
  
  /* Estado */
  GSettings *settings;
};

G_DEFINE_FINAL_TYPE (AegisPreferences, aegis_preferences, ADW_TYPE_PREFERENCES_WINDOW)

static void
on_select_default_output (AdwActionRow *row, AegisPreferences *self)
{
  GtkFileChooserNative *chooser;
  
  chooser = gtk_file_chooser_native_new (_("Selecionar diretório padrão"),
                                        GTK_WINDOW (self),
                                        GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER,
                                        _("Selecionar"),
                                        _("Cancelar"));
  
  g_signal_connect (chooser, "response", G_CALLBACK (gtk_window_destroy), NULL);
  
  /* TODO: Implementar callback para escolha de diretório */
  
  gtk_window_present (GTK_WINDOW (chooser));
}

static void
bind_settings (AegisPreferences *self)
{
  /* TODO: Implementar bind das configurações com os controles
   * Aguardando correção dos widgets AdwSwitchRow e AdwSpinRow */
  
  /* Configurar diretório padrão */
  if (self->settings)
    {
      g_autofree char *default_dir = g_settings_get_string (self->settings, "default-output-directory");
      if (default_dir && *default_dir)
        {
          adw_action_row_set_subtitle (self->default_output_row, default_dir);
        }
      else
        {
          adw_action_row_set_subtitle (self->default_output_row, _("Nenhum selecionado"));
        }
    }
  else
    {
      adw_action_row_set_subtitle (self->default_output_row, _("Nenhum selecionado"));
    }
}

static void
aegis_preferences_dispose (GObject *object)
{
  AegisPreferences *self = AEGIS_PREFERENCES (object);
  
  g_clear_object (&self->settings);
  
  G_OBJECT_CLASS (aegis_preferences_parent_class)->dispose (object);
}

static void
aegis_preferences_class_init (AegisPreferencesClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);
  
  object_class->dispose = aegis_preferences_dispose;
  
  gtk_widget_class_set_template_from_resource (widget_class,
                                              "/com/github/aegiscompress/ui/preferences.ui");
  
  gtk_widget_class_bind_template_child (widget_class, AegisPreferences, default_output_row);
  gtk_widget_class_bind_template_child (widget_class, AegisPreferences, cleanup_days_row);
  gtk_widget_class_bind_template_child (widget_class, AegisPreferences, default_level_row);
  gtk_widget_class_bind_template_child (widget_class, AegisPreferences, default_threads_row);
  gtk_widget_class_bind_template_child (widget_class, AegisPreferences, enable_zip_row);
  gtk_widget_class_bind_template_child (widget_class, AegisPreferences, enable_tar_gz_row);
  gtk_widget_class_bind_template_child (widget_class, AegisPreferences, enable_tar_xz_row);
  gtk_widget_class_bind_template_child (widget_class, AegisPreferences, enable_zstd_row);
  gtk_widget_class_bind_template_child (widget_class, AegisPreferences, show_advanced_row);
  
  gtk_widget_class_bind_template_callback (widget_class, on_select_default_output);
}

static void
aegis_preferences_init (AegisPreferences *self)
{
  gtk_widget_init_template (GTK_WIDGET (self));
  
  /* Configurar GSettings - usar temporariamente sem esquema instalado */
  self->settings = NULL; /* TODO: g_settings_new ("com.github.aegiscompress"); */
  
  /* Bind das configurações */
  bind_settings (self);
}

AegisPreferences *
aegis_preferences_new (void)
{
  return g_object_new (AEGIS_TYPE_PREFERENCES, NULL);
}
