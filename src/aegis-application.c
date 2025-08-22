#include "config.h"
#include <glib/gi18n.h>
#include "aegis-application.h"
#include "aegis-window.h"
#include "aegis-preferences.h"

struct _AegisApplication
{
  AdwApplication parent_instance;
};

G_DEFINE_FINAL_TYPE (AegisApplication, aegis_application, ADW_TYPE_APPLICATION)

static void
aegis_application_activate (GApplication *app)
{
  GtkWindow *window;
  
  g_assert (AEGIS_IS_APPLICATION (app));
  
  window = gtk_application_get_active_window (GTK_APPLICATION (app));
  if (window == NULL)
    window = g_object_new (AEGIS_TYPE_WINDOW,
                          "application", app,
                          NULL);
  
  gtk_window_present (window);
}

static void
aegis_application_open (GApplication  *app,
                       GFile        **files,
                       gint           n_files,
                       const gchar   *hint)
{
  GtkWindow *window;
  AegisWindow *aegis_window;
  
  g_assert (AEGIS_IS_APPLICATION (app));
  
  /* Ativar aplicação primeiro */
  aegis_application_activate (app);
  
  /* Obter janela ativa */
  window = gtk_application_get_active_window (GTK_APPLICATION (app));
  aegis_window = AEGIS_WINDOW (window);
  
  /* Processar arquivos abertos */
  for (gint i = 0; i < n_files; i++)
    {
      aegis_window_add_file (aegis_window, files[i]);
    }
}

static void
show_preferences_action (GSimpleAction *action,
                        GVariant      *parameter,
                        gpointer       user_data)
{
  AegisApplication *self = AEGIS_APPLICATION (user_data);
  GtkWindow *window;
  AegisPreferences *prefs;
  
  window = gtk_application_get_active_window (GTK_APPLICATION (self));
  prefs = aegis_preferences_new ();
  
  gtk_window_set_transient_for (GTK_WINDOW (prefs), window);
  gtk_window_present (GTK_WINDOW (prefs));
}

static void
show_about_action (GSimpleAction *action,
                  GVariant      *parameter,
                  gpointer       user_data)
{
  AegisApplication *self = AEGIS_APPLICATION (user_data);
  GtkWindow *window;
  GtkAboutDialog *about;
  
  const char *developers[] = {"AegisCompress Team", NULL};
  
  window = gtk_application_get_active_window (GTK_APPLICATION (self));
  
  about = g_object_new (GTK_TYPE_ABOUT_DIALOG,
                       "transient-for", window,
                       "program-name", _("AegisCompress"),
                       "logo-icon-name", "com.github.aegiscompress",
                       "version", VERSION,
                       "authors", developers,
                       "copyright", "© 2024 AegisCompress Team",
                       "license-type", GTK_LICENSE_GPL_3_0,
                       "website", "https://github.com/aegiscompress/aegiscompress",
                       "comments", _("Comprima, descomprima e compare métodos de compressão"),
                       NULL);
  
  gtk_window_present (GTK_WINDOW (about));
}

static void
quit_action (GSimpleAction *action,
            GVariant      *parameter,
            gpointer       user_data)
{
  AegisApplication *self = AEGIS_APPLICATION (user_data);
  
  g_application_quit (G_APPLICATION (self));
}

static void
aegis_application_startup (GApplication *app)
{
  AegisApplication *self = AEGIS_APPLICATION (app);
  GSimpleAction *action;
  
  G_APPLICATION_CLASS (aegis_application_parent_class)->startup (app);
  
  /* Configurar ações */
  action = g_simple_action_new ("preferences", NULL);
  g_signal_connect (action, "activate", G_CALLBACK (show_preferences_action), self);
  g_action_map_add_action (G_ACTION_MAP (app), G_ACTION (action));
  
  action = g_simple_action_new ("about", NULL);
  g_signal_connect (action, "activate", G_CALLBACK (show_about_action), self);
  g_action_map_add_action (G_ACTION_MAP (app), G_ACTION (action));
  
  action = g_simple_action_new ("quit", NULL);
  g_signal_connect (action, "activate", G_CALLBACK (quit_action), self);
  g_action_map_add_action (G_ACTION_MAP (app), G_ACTION (action));
  
  /* Configurar atalhos de teclado */
  gtk_application_set_accels_for_action (GTK_APPLICATION (app),
                                        "app.preferences",
                                        (const char *[]) { "<Primary>comma", NULL });
  
  gtk_application_set_accels_for_action (GTK_APPLICATION (app),
                                        "app.quit",
                                        (const char *[]) { "<Primary>q", NULL });
}

static void
aegis_application_class_init (AegisApplicationClass *klass)
{
  GApplicationClass *app_class = G_APPLICATION_CLASS (klass);
  
  app_class->startup = aegis_application_startup;
  app_class->activate = aegis_application_activate;
  app_class->open = aegis_application_open;
}

static void
aegis_application_init (AegisApplication *self)
{
}

AegisApplication *
aegis_application_new (void)
{
  return g_object_new (AEGIS_TYPE_APPLICATION,
                      "application-id", "com.github.aegiscompress",
                      "flags", G_APPLICATION_HANDLES_OPEN,
                      NULL);
}
