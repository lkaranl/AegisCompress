#include "config.h"
#include <glib/gi18n.h>
#include "aegis-window.h"
#include "aegis-utils.h"

typedef enum {
  OPERATION_COMPRESS,
  OPERATION_DECOMPRESS,
  OPERATION_BENCHMARK
} OperationMode;

struct _AegisWindow
{
  AdwApplicationWindow parent_instance;
  
  /* Template widgets */
  AdwToastOverlay *toast_overlay;
  GtkFrame *drop_zone;
  GtkScrolledWindow *files_scroll;
  GtkListView *files_list;
  AdwPreferencesGroup *settings_group;
  AdwComboRow *operation_mode;
  AdwComboRow *compression_format;
  AdwActionRow *compression_level;
  AdwActionRow *output_directory;
  GtkLabel *output_path_label;
  GtkBox *action_buttons;
  GtkButton *start_button;
  GtkBox *progress_page;
  GtkProgressBar *progress_bar;
  GtkLabel *progress_description;
  GtkBox *results_box;
  GtkListView *results_list;
  
  /* Estado */
  GListStore *files_model;
  GListStore *results_model;
  GFile *output_dir;
  GCancellable *cancellable;
  gboolean operation_running;
};

G_DEFINE_FINAL_TYPE (AegisWindow, aegis_window, ADW_TYPE_APPLICATION_WINDOW)

static void update_ui_state (AegisWindow *self);

static void
show_toast (AegisWindow *self, const char *message)
{
  AdwToast *toast = adw_toast_new (message);
  adw_toast_overlay_add_toast (self->toast_overlay, toast);
}

static void
on_file_chooser_response (GtkFileChooserNative *chooser,
                          int response,
                          AegisWindow *self)
{
  if (response == GTK_RESPONSE_ACCEPT)
    {
      g_autoptr(GListModel) files = gtk_file_chooser_get_files (GTK_FILE_CHOOSER (chooser));
      
      for (guint i = 0; i < g_list_model_get_n_items (files); i++)
        {
          GFile *file = g_list_model_get_item (files, i);
          aegis_window_add_file (self, file);
          g_object_unref (file);
        }
    }
}

static void
on_output_chooser_response (GtkFileChooserNative *chooser,
                            int response,
                            AegisWindow *self)
{
  if (response == GTK_RESPONSE_ACCEPT)
    {
      g_set_object (&self->output_dir, 
                   gtk_file_chooser_get_file (GTK_FILE_CHOOSER (chooser)));
      
      g_autofree char *path = g_file_get_path (self->output_dir);
      gtk_label_set_text (self->output_path_label, path);
      
      update_ui_state (self);
    }
}

static gboolean
progress_timeout_func (AegisWindow *self)
{
  static double progress = 0.0;
  progress += 0.01;
  
  if (progress >= 1.0 || g_cancellable_is_cancelled (self->cancellable))
    {
      /* Operação concluída */
      gtk_widget_set_visible (GTK_WIDGET (self->progress_page), FALSE);
      gtk_widget_set_visible (GTK_WIDGET (self->results_box), TRUE);
      
      self->operation_running = FALSE;
      g_clear_object (&self->cancellable);
      
      update_ui_state (self);
      
      if (progress >= 1.0)
        show_toast (self, _("Operação concluída com sucesso!"));
      else
        show_toast (self, _("Operação cancelada"));
      
      return G_SOURCE_REMOVE;
    }
  
  gtk_progress_bar_set_fraction (self->progress_bar, progress);
  return G_SOURCE_CONTINUE;
}

static gboolean
drop_target_drop (AegisWindow *self,
                  const GValue *value,
                  double x,
                  double y)
{
  GSList *files = g_value_get_boxed (value);
  
  for (GSList *l = files; l; l = l->next)
    {
      GFile *file = l->data;
      aegis_window_add_file (self, file);
    }
  
  return TRUE;
}

static void
update_ui_state (AegisWindow *self)
{
  gboolean has_files = g_list_model_get_n_items (G_LIST_MODEL (self->files_model)) > 0;
  gboolean has_output = self->output_dir != NULL;
  
  gtk_widget_set_visible (GTK_WIDGET (self->files_scroll), has_files);
  gtk_widget_set_visible (GTK_WIDGET (self->settings_group), has_files);
  gtk_widget_set_visible (GTK_WIDGET (self->action_buttons), has_files);
  
  gtk_widget_set_sensitive (GTK_WIDGET (self->start_button), 
                           has_files && has_output && !self->operation_running);
}

static void
on_select_files_clicked (GtkButton *button, AegisWindow *self)
{
  GtkFileChooserNative *chooser;
  GtkFileFilter *filter;
  
  chooser = gtk_file_chooser_native_new (_("Selecionar arquivos"),
                                        GTK_WINDOW (self),
                                        GTK_FILE_CHOOSER_ACTION_OPEN,
                                        _("Abrir"),
                                        _("Cancelar"));
  
  gtk_file_chooser_set_select_multiple (GTK_FILE_CHOOSER (chooser), TRUE);
  
  /* Filtro para todos os arquivos */
  filter = gtk_file_filter_new ();
  gtk_file_filter_set_name (filter, _("Todos os arquivos"));
  gtk_file_filter_add_pattern (filter, "*");
  gtk_file_chooser_add_filter (GTK_FILE_CHOOSER (chooser), filter);
  
  /* Filtro para arquivos comprimidos */
  filter = gtk_file_filter_new ();
  gtk_file_filter_set_name (filter, _("Arquivos comprimidos"));
  gtk_file_filter_add_mime_type (filter, "application/zip");
  gtk_file_filter_add_mime_type (filter, "application/x-tar");
  gtk_file_filter_add_mime_type (filter, "application/x-compressed-tar");
  gtk_file_filter_add_mime_type (filter, "application/x-xz-compressed-tar");
  gtk_file_filter_add_mime_type (filter, "application/zstd");
  gtk_file_chooser_add_filter (GTK_FILE_CHOOSER (chooser), filter);
  
  g_signal_connect (chooser, "response", G_CALLBACK (gtk_window_destroy), NULL);
  
  /* Conectar resposta do diálogo */
  g_signal_connect_swapped (chooser, "response", 
                           G_CALLBACK (on_file_chooser_response), self);
  
  gtk_window_present (GTK_WINDOW (chooser));
}

static void
on_select_output_directory (AdwActionRow *row, AegisWindow *self)
{
  GtkFileChooserNative *chooser;
  
  chooser = gtk_file_chooser_native_new (_("Selecionar diretório de saída"),
                                        GTK_WINDOW (self),
                                        GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER,
                                        _("Selecionar"),
                                        _("Cancelar"));
  
  if (self->output_dir)
    gtk_file_chooser_set_current_folder (GTK_FILE_CHOOSER (chooser), 
                                        self->output_dir, NULL);
  
  g_signal_connect (chooser, "response", G_CALLBACK (gtk_window_destroy), NULL);
  g_signal_connect_swapped (chooser, "response", 
                           G_CALLBACK (on_output_chooser_response), self);
  
  gtk_window_present (GTK_WINDOW (chooser));
}

static void
on_clear_clicked (GtkButton *button, AegisWindow *self)
{
  g_list_store_remove_all (self->files_model);
  g_list_store_remove_all (self->results_model);
  
  gtk_widget_set_visible (GTK_WIDGET (self->results_box), FALSE);
  
  update_ui_state (self);
}

static void
on_start_clicked (GtkButton *button, AegisWindow *self)
{
  OperationMode mode = adw_combo_row_get_selected (self->operation_mode);
  
  /* Mostrar página de progresso */
  gtk_widget_set_visible (GTK_WIDGET (self->progress_page), TRUE);
  gtk_widget_set_visible (GTK_WIDGET (self->results_box), FALSE);
  
  self->operation_running = TRUE;
  self->cancellable = g_cancellable_new ();
  
  /* Simular progresso por enquanto */
  gtk_progress_bar_set_fraction (self->progress_bar, 0.0);
  
  switch (mode)
    {
    case OPERATION_COMPRESS:
      gtk_label_set_text (self->progress_description, _("Comprimindo arquivos..."));
      break;
    case OPERATION_DECOMPRESS:
      gtk_label_set_text (self->progress_description, _("Descomprimindo arquivos..."));
      break;
    case OPERATION_BENCHMARK:
      gtk_label_set_text (self->progress_description, _("Executando benchmark..."));
      break;
    }
  
  update_ui_state (self);
  
  /* TODO: Implementar operações reais */
  g_timeout_add (100, G_SOURCE_FUNC (progress_timeout_func), self);
}

static void
on_cancel_clicked (GtkButton *button, AegisWindow *self)
{
  if (self->cancellable)
    g_cancellable_cancel (self->cancellable);
}

static void
on_new_operation_clicked (GtkButton *button, AegisWindow *self)
{
  gtk_widget_set_visible (GTK_WIDGET (self->results_box), FALSE);
}

static void
on_export_csv_clicked (GtkButton *button, AegisWindow *self)
{
  show_toast (self, _("Exportação CSV não implementada ainda"));
}

static void
on_export_json_clicked (GtkButton *button, AegisWindow *self)
{
  show_toast (self, _("Exportação JSON não implementada ainda"));
}

static void
setup_drop_target (AegisWindow *self)
{
  GtkDropTarget *target;
  
  target = gtk_drop_target_new (GDK_TYPE_FILE_LIST, GDK_ACTION_COPY);
  
  g_signal_connect_swapped (target, "drop", 
                           G_CALLBACK (drop_target_drop), self);
  
  gtk_widget_add_controller (GTK_WIDGET (self->drop_zone), 
                             GTK_EVENT_CONTROLLER (target));
}

static void
aegis_window_dispose (GObject *object)
{
  AegisWindow *self = AEGIS_WINDOW (object);
  
  g_clear_object (&self->output_dir);
  g_clear_object (&self->cancellable);
  
  G_OBJECT_CLASS (aegis_window_parent_class)->dispose (object);
}

static void
aegis_window_class_init (AegisWindowClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);
  
  object_class->dispose = aegis_window_dispose;
  
  gtk_widget_class_set_template_from_resource (widget_class, 
                                              "/com/github/aegiscompress/ui/window.ui");
  
  gtk_widget_class_bind_template_child (widget_class, AegisWindow, toast_overlay);
  gtk_widget_class_bind_template_child (widget_class, AegisWindow, drop_zone);
  gtk_widget_class_bind_template_child (widget_class, AegisWindow, files_scroll);
  gtk_widget_class_bind_template_child (widget_class, AegisWindow, files_list);
  gtk_widget_class_bind_template_child (widget_class, AegisWindow, settings_group);
  gtk_widget_class_bind_template_child (widget_class, AegisWindow, operation_mode);
  gtk_widget_class_bind_template_child (widget_class, AegisWindow, compression_format);
  gtk_widget_class_bind_template_child (widget_class, AegisWindow, compression_level);
  gtk_widget_class_bind_template_child (widget_class, AegisWindow, output_directory);
  gtk_widget_class_bind_template_child (widget_class, AegisWindow, output_path_label);
  gtk_widget_class_bind_template_child (widget_class, AegisWindow, action_buttons);
  gtk_widget_class_bind_template_child (widget_class, AegisWindow, start_button);
  gtk_widget_class_bind_template_child (widget_class, AegisWindow, progress_page);
  gtk_widget_class_bind_template_child (widget_class, AegisWindow, progress_bar);
  gtk_widget_class_bind_template_child (widget_class, AegisWindow, progress_description);
  gtk_widget_class_bind_template_child (widget_class, AegisWindow, results_box);
  gtk_widget_class_bind_template_child (widget_class, AegisWindow, results_list);
  
  gtk_widget_class_bind_template_callback (widget_class, on_select_files_clicked);
  gtk_widget_class_bind_template_callback (widget_class, on_select_output_directory);
  gtk_widget_class_bind_template_callback (widget_class, on_clear_clicked);
  gtk_widget_class_bind_template_callback (widget_class, on_start_clicked);
  gtk_widget_class_bind_template_callback (widget_class, on_cancel_clicked);
  gtk_widget_class_bind_template_callback (widget_class, on_new_operation_clicked);
  gtk_widget_class_bind_template_callback (widget_class, on_export_csv_clicked);
  gtk_widget_class_bind_template_callback (widget_class, on_export_json_clicked);
}

static void
aegis_window_init (AegisWindow *self)
{
  gtk_widget_init_template (GTK_WIDGET (self));
  
  /* Configurar modelos */
  self->files_model = g_list_store_new (G_TYPE_FILE);
  self->results_model = g_list_store_new (G_TYPE_OBJECT); /* TODO: Tipo específico para resultados */
  
  /* Configurar listas - Usar seleção simples */
  GtkSingleSelection *files_selection = gtk_single_selection_new (G_LIST_MODEL (self->files_model));
  GtkSingleSelection *results_selection = gtk_single_selection_new (G_LIST_MODEL (self->results_model));
  
  gtk_list_view_set_model (self->files_list, GTK_SELECTION_MODEL (files_selection));
  gtk_list_view_set_model (self->results_list, GTK_SELECTION_MODEL (results_selection));
  
  /* Configurar drag and drop */
  setup_drop_target (self);
  
  /* Estado inicial */
  update_ui_state (self);
}

void
aegis_window_add_file (AegisWindow *self, GFile *file)
{
  g_return_if_fail (AEGIS_IS_WINDOW (self));
  g_return_if_fail (G_IS_FILE (file));
  
  /* Verificar se arquivo já foi adicionado */
  for (guint i = 0; i < g_list_model_get_n_items (G_LIST_MODEL (self->files_model)); i++)
    {
      g_autoptr(GFile) existing = g_list_model_get_item (G_LIST_MODEL (self->files_model), i);
      if (g_file_equal (file, existing))
        return; /* Arquivo já existe */
    }
  
  g_list_store_append (self->files_model, file);
  update_ui_state (self);
}
