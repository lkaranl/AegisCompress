#include "config.h"
#include <glib/gi18n.h>
#include "aegis-decompression.h"
#include "aegis-utils.h"

struct _AegisDecompression
{
  GObject parent_instance;
};

G_DEFINE_FINAL_TYPE (AegisDecompression, aegis_decompression, G_TYPE_OBJECT)

static gboolean
is_safe_path (const char *path)
{
  /* Verificar path traversal */
  if (strstr (path, "..") || 
      g_str_has_prefix (path, "/") ||
      strstr (path, "//"))
    return FALSE;
  
  return TRUE;
}

static GListModel *
parse_archive_listing (const char *output, AegisCompressionType type)
{
  g_autoptr(GListStore) store = g_list_store_new (G_TYPE_POINTER);
  g_auto(GStrv) lines = g_strsplit (output, "\n", -1);
  
  for (gint i = 0; lines[i]; i++)
    {
      const char *line = g_strstrip (lines[i]);
      if (!line || !*line)
        continue;
      
      /* Parsing simplificado - cada formato tem seu próprio formato de saída */
      AegisArchiveEntry *entry = aegis_archive_entry_new (line, line, 0, FALSE);
      
      /* Verificar segurança do caminho */
      if (!is_safe_path (entry->path))
        {
          aegis_archive_entry_free (entry);
          continue;
        }
      
      g_list_store_append (store, entry);
    }
  
  return G_LIST_MODEL (g_steal_pointer (&store));
}

static void
list_thread_func (GTask *task,
                 gpointer source_object,
                 gpointer task_data,
                 GCancellable *cancellable)
{
  GFile *archive_file = task_data;
  g_autoptr(GError) error = NULL;
  g_autofree char *archive_path = NULL;
  g_autofree char *output = NULL;
  g_auto(GStrv) command = NULL;
  AegisCompressionType type;
  gint exit_status;
  
  archive_path = g_file_get_path (archive_file);
  type = aegis_utils_detect_compression_type (archive_file);
  
  /* Construir comando de listagem */
  switch (type)
    {
    case AEGIS_COMPRESSION_ZIP:
      command = g_new0 (char *, 4);
      command[0] = g_strdup ("unzip");
      command[1] = g_strdup ("-l");
      command[2] = g_strdup (archive_path);
      command[3] = NULL;
      break;
      
    case AEGIS_COMPRESSION_TAR_GZ:
    case AEGIS_COMPRESSION_TAR_XZ:
      command = g_new0 (char *, 4);
      command[0] = g_strdup ("tar");
      command[1] = g_strdup ("-tf");
      command[2] = g_strdup (archive_path);
      command[3] = NULL;
      break;
      
    case AEGIS_COMPRESSION_ZSTD:
      command = g_new0 (char *, 4);
      command[0] = g_strdup ("zstd");
      command[1] = g_strdup ("-l");
      command[2] = g_strdup (archive_path);
      command[3] = NULL;
      break;
    }
  
  if (!g_spawn_sync (NULL,
                    command,
                    NULL,
                    G_SPAWN_SEARCH_PATH,
                    NULL, NULL,
                    &output, NULL,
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
                              _("Falha ao listar arquivo (código %d)"),
                              exit_status);
      return;
    }
  
  GListModel *entries = parse_archive_listing (output, type);
  g_task_return_pointer (task, entries, g_object_unref);
}

static void
extract_thread_func (GTask *task,
                     gpointer source_object,
                     gpointer task_data,
                     GCancellable *cancellable)
{
  GFile **files = task_data;
  GFile *archive_file = files[0];
  GFile *output_dir = files[1];
  g_autoptr(GError) error = NULL;
  g_autofree char *archive_path = NULL;
  g_autofree char *output_path = NULL;
  g_auto(GStrv) command = NULL;
  AegisCompressionType type;
  gint exit_status;
  
  archive_path = g_file_get_path (archive_file);
  output_path = g_file_get_path (output_dir);
  type = aegis_utils_detect_compression_type (archive_file);
  
  /* Construir comando de extração */
  switch (type)
    {
    case AEGIS_COMPRESSION_ZIP:
      command = g_new0 (char *, 5);
      command[0] = g_strdup ("unzip");
      command[1] = g_strdup ("-o");
      command[2] = g_strdup (archive_path);
      command[3] = g_strdup_printf ("-d%s", output_path);
      command[4] = NULL;
      break;
      
    case AEGIS_COMPRESSION_TAR_GZ:
    case AEGIS_COMPRESSION_TAR_XZ:
      command = g_new0 (char *, 5);
      command[0] = g_strdup ("tar");
      command[1] = g_strdup ("-xf");
      command[2] = g_strdup (archive_path);
      command[3] = g_strdup_printf ("-C%s", output_path);
      command[4] = NULL;
      break;
      
    case AEGIS_COMPRESSION_ZSTD:
      command = g_new0 (char *, 5);
      command[0] = g_strdup ("zstd");
      command[1] = g_strdup ("-d");
      command[2] = g_strdup (archive_path);
      command[3] = g_strdup_printf ("-o%s", output_path);
      command[4] = NULL;
      break;
    }
  
  if (!g_spawn_sync (NULL,
                    command,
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
                              _("Falha na extração (código %d)"),
                              exit_status);
      return;
    }
  
  g_task_return_boolean (task, TRUE);
}

static void
aegis_decompression_class_init (AegisDecompressionClass *klass)
{
}

static void
aegis_decompression_init (AegisDecompression *self)
{
}

AegisDecompression *
aegis_decompression_new (void)
{
  return g_object_new (AEGIS_TYPE_DECOMPRESSION, NULL);
}

void
aegis_decompression_list_async (AegisDecompression *self,
                               GFile *archive_file,
                               GCancellable *cancellable,
                               GAsyncReadyCallback callback,
                               gpointer user_data)
{
  g_autoptr(GTask) task = NULL;
  
  g_return_if_fail (AEGIS_IS_DECOMPRESSION (self));
  g_return_if_fail (G_IS_FILE (archive_file));
  
  task = g_task_new (self, cancellable, callback, user_data);
  g_task_set_task_data (task, g_object_ref (archive_file), g_object_unref);
  g_task_run_in_thread (task, list_thread_func);
}

GListModel *
aegis_decompression_list_finish (AegisDecompression *self,
                                GAsyncResult *result,
                                GError **error)
{
  g_return_val_if_fail (AEGIS_IS_DECOMPRESSION (self), NULL);
  g_return_val_if_fail (g_task_is_valid (result, self), NULL);
  
  return g_task_propagate_pointer (G_TASK (result), error);
}

void
aegis_decompression_extract_async (AegisDecompression *self,
                                  GFile *archive_file,
                                  GFile *output_directory,
                                  GCancellable *cancellable,
                                  GAsyncReadyCallback callback,
                                  gpointer user_data)
{
  g_autoptr(GTask) task = NULL;
  GFile **files;
  
  g_return_if_fail (AEGIS_IS_DECOMPRESSION (self));
  g_return_if_fail (G_IS_FILE (archive_file));
  g_return_if_fail (G_IS_FILE (output_directory));
  
  task = g_task_new (self, cancellable, callback, user_data);
  
  files = g_new (GFile *, 2);
  files[0] = g_object_ref (archive_file);
  files[1] = g_object_ref (output_directory);
  
  g_task_set_task_data (task, files, 
                       (GDestroyNotify) g_free);
  
  g_task_run_in_thread (task, extract_thread_func);
}

gboolean
aegis_decompression_extract_finish (AegisDecompression *self,
                                   GAsyncResult *result,
                                   GError **error)
{
  g_return_val_if_fail (AEGIS_IS_DECOMPRESSION (self), FALSE);
  g_return_val_if_fail (g_task_is_valid (result, self), FALSE);
  
  return g_task_propagate_boolean (G_TASK (result), error);
}

AegisArchiveEntry *
aegis_archive_entry_new (const char *name,
                        const char *path,
                        gint64 size,
                        gboolean is_directory)
{
  AegisArchiveEntry *entry = g_new0 (AegisArchiveEntry, 1);
  
  entry->name = g_strdup (name);
  entry->path = g_strdup (path);
  entry->size = size;
  entry->is_directory = is_directory;
  
  return entry;
}

void
aegis_archive_entry_free (AegisArchiveEntry *entry)
{
  if (!entry)
    return;
  
  g_free (entry->name);
  g_free (entry->path);
  g_free (entry);
}
