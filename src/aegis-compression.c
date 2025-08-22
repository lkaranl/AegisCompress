#include "config.h"
#include <glib/gi18n.h>
#include "aegis-compression.h"

struct _AegisCompression
{
  GObject parent_instance;
};

G_DEFINE_FINAL_TYPE (AegisCompression, aegis_compression, G_TYPE_OBJECT)

typedef struct {
  AegisCompression *compression;
  GListModel *files;
  GFile *output_file;
  AegisCompressionOptions options;
  GCancellable *cancellable;
} CompressionTask;

static void
compression_task_free (CompressionTask *task)
{
  g_clear_object (&task->compression);
  g_clear_object (&task->files);
  g_clear_object (&task->output_file);
  g_clear_object (&task->cancellable);
  g_free (task);
}

static void
compression_thread_func (GTask *task,
                         gpointer source_object,
                         gpointer task_data,
                         GCancellable *cancellable)
{
  CompressionTask *comp_task = task_data;
  g_autoptr(GError) error = NULL;
  g_autofree char *command = NULL;
  g_autofree char *output_path = NULL;
  g_autoptr(GPtrArray) args = NULL;
  gint exit_status;
  
  output_path = g_file_get_path (comp_task->output_file);
  
  /* Construir comando baseado no tipo */
  args = g_ptr_array_new_with_free_func (g_free);
  
  switch (comp_task->options.type)
    {
    case AEGIS_COMPRESSION_ZIP:
      g_ptr_array_add (args, g_strdup ("zip"));
      g_ptr_array_add (args, g_strdup_printf ("-%d", comp_task->options.level));
      g_ptr_array_add (args, g_strdup ("-r"));
      g_ptr_array_add (args, g_strdup (output_path));
      break;
      
    case AEGIS_COMPRESSION_TAR_GZ:
      g_ptr_array_add (args, g_strdup ("tar"));
      g_ptr_array_add (args, g_strdup_printf ("-czf%d", comp_task->options.level));
      g_ptr_array_add (args, g_strdup (output_path));
      break;
      
    case AEGIS_COMPRESSION_TAR_XZ:
      g_ptr_array_add (args, g_strdup ("tar"));
      g_ptr_array_add (args, g_strdup_printf ("-cJf%d", comp_task->options.level));
      g_ptr_array_add (args, g_strdup (output_path));
      break;
      
    case AEGIS_COMPRESSION_ZSTD:
      g_ptr_array_add (args, g_strdup ("zstd"));
      g_ptr_array_add (args, g_strdup_printf ("-%d", comp_task->options.level));
      g_ptr_array_add (args, g_strdup ("-T0")); /* Usar todos os threads */
      g_ptr_array_add (args, g_strdup ("-o"));
      g_ptr_array_add (args, g_strdup (output_path));
      break;
    }
  
  /* Adicionar arquivos de entrada */
  for (guint i = 0; i < g_list_model_get_n_items (comp_task->files); i++)
    {
      g_autoptr(GFile) file = g_list_model_get_item (comp_task->files, i);
      g_autofree char *path = g_file_get_path (file);
      
      if (path)
        g_ptr_array_add (args, g_strdup (path));
    }
  
  g_ptr_array_add (args, NULL);
  
  /* Executar comando */
  if (!g_spawn_sync (NULL,
                    (char **) args->pdata,
                    NULL,
                    G_SPAWN_SEARCH_PATH,
                    NULL, NULL,
                    NULL, NULL,
                    &exit_status,
                    &error))
    {
      g_task_return_error (task, g_steal_pointer (&error));
      return;
    }
  
  if (exit_status != 0)
    {
      g_task_return_new_error (task,
                              G_IO_ERROR,
                              G_IO_ERROR_FAILED,
                              _("Falha na compressão (código %d)"),
                              exit_status);
      return;
    }
  
  g_task_return_boolean (task, TRUE);
}

static void
aegis_compression_class_init (AegisCompressionClass *klass)
{
}

static void
aegis_compression_init (AegisCompression *self)
{
}

AegisCompression *
aegis_compression_new (void)
{
  return g_object_new (AEGIS_TYPE_COMPRESSION, NULL);
}

void
aegis_compression_compress_async (AegisCompression *self,
                                 GListModel *files,
                                 GFile *output_file,
                                 AegisCompressionOptions *options,
                                 GCancellable *cancellable,
                                 GAsyncReadyCallback callback,
                                 gpointer user_data)
{
  g_autoptr(GTask) task = NULL;
  CompressionTask *comp_task;
  
  g_return_if_fail (AEGIS_IS_COMPRESSION (self));
  g_return_if_fail (G_IS_LIST_MODEL (files));
  g_return_if_fail (G_IS_FILE (output_file));
  g_return_if_fail (options != NULL);
  
  task = g_task_new (self, cancellable, callback, user_data);
  
  comp_task = g_new0 (CompressionTask, 1);
  comp_task->compression = g_object_ref (self);
  comp_task->files = g_object_ref (files);
  comp_task->output_file = g_object_ref (output_file);
  comp_task->options = *options;
  comp_task->cancellable = cancellable ? g_object_ref (cancellable) : NULL;
  
  g_task_set_task_data (task, comp_task, (GDestroyNotify) compression_task_free);
  g_task_run_in_thread (task, compression_thread_func);
}

gboolean
aegis_compression_compress_finish (AegisCompression *self,
                                  GAsyncResult *result,
                                  GError **error)
{
  g_return_val_if_fail (AEGIS_IS_COMPRESSION (self), FALSE);
  g_return_val_if_fail (g_task_is_valid (result, self), FALSE);
  
  return g_task_propagate_boolean (G_TASK (result), error);
}
