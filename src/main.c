#include "config.h"
#include <glib/gi18n.h>
#include <gtk/gtk.h>
#include <adwaita.h>
#include "aegis-application.h"

int
main (int argc, char *argv[])
{
  g_autoptr(AegisApplication) app = NULL;
  
  /* Configurar tradução */
  bindtextdomain (GETTEXT_PACKAGE, LOCALEDIR);
  bind_textdomain_codeset (GETTEXT_PACKAGE, "UTF-8");
  textdomain (GETTEXT_PACKAGE);
  
  /* Inicializar Adwaita */
  adw_init ();
  
  /* Criar aplicação */
  app = aegis_application_new ();
  
  return g_application_run (G_APPLICATION (app), argc, argv);
}
