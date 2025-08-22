#include "config.h"
#include <glib/gi18n.h>
#include "aegis-utils.h"

char *
aegis_utils_get_temp_dir (void)
{
  const char *temp_base = g_get_tmp_dir ();
  char *temp_dir = g_build_filename (temp_base, "aegiscompress", NULL);
  
  /* Criar diretório se não existir */
  g_mkdir_with_parents (temp_dir, 0755);
  
  return temp_dir;
}

void
aegis_utils_cleanup_temp_files (const char *temp_dir, gint days_old)
{
  g_autoptr(GDir) dir = NULL;
  g_autoptr(GError) error = NULL;
  const char *filename;
  gint64 cutoff_time;
  
  if (!temp_dir || !g_file_test (temp_dir, G_FILE_TEST_IS_DIR))
    return;
  
  dir = g_dir_open (temp_dir, 0, &error);
  if (!dir)
    {
      g_warning ("Não foi possível abrir diretório temporário: %s", error->message);
      return;
    }
  
  cutoff_time = g_get_real_time () - (days_old * G_TIME_SPAN_DAY);
  
  while ((filename = g_dir_read_name (dir)))
    {
      g_autofree char *filepath = g_build_filename (temp_dir, filename, NULL);
      g_autoptr(GFile) file = g_file_new_for_path (filepath);
      g_autoptr(GFileInfo) info = NULL;
      
      info = g_file_query_info (file, 
                               G_FILE_ATTRIBUTE_TIME_MODIFIED,
                               G_FILE_QUERY_INFO_NONE,
                               NULL, NULL);
      
      if (info)
        {
          gint64 mtime = g_file_info_get_attribute_uint64 (info, G_FILE_ATTRIBUTE_TIME_MODIFIED);
          
          if (mtime < cutoff_time)
            {
              g_file_delete (file, NULL, NULL);
            }
        }
    }
}

gboolean
aegis_utils_is_archive_file (GFile *file)
{
  g_autoptr(GFileInfo) info = NULL;
  const char *content_type;
  
  g_return_val_if_fail (G_IS_FILE (file), FALSE);
  
  info = g_file_query_info (file,
                           G_FILE_ATTRIBUTE_STANDARD_CONTENT_TYPE,
                           G_FILE_QUERY_INFO_NONE,
                           NULL, NULL);
  
  if (!info)
    return FALSE;
  
  content_type = g_file_info_get_content_type (info);
  if (!content_type)
    return FALSE;
  
  return (g_content_type_is_a (content_type, "application/zip") ||
          g_content_type_is_a (content_type, "application/x-tar") ||
          g_content_type_is_a (content_type, "application/x-compressed-tar") ||
          g_content_type_is_a (content_type, "application/x-xz-compressed-tar") ||
          g_content_type_is_a (content_type, "application/zstd") ||
          g_content_type_is_a (content_type, "application/x-7z-compressed") ||
          g_content_type_is_a (content_type, "application/x-rar-compressed"));
}

AegisCompressionType
aegis_utils_detect_compression_type (GFile *file)
{
  g_autoptr(GFileInfo) info = NULL;
  const char *content_type;
  g_autofree char *basename = NULL;
  
  g_return_val_if_fail (G_IS_FILE (file), AEGIS_COMPRESSION_ZIP);
  
  /* Tentar pelo tipo MIME primeiro */
  info = g_file_query_info (file,
                           G_FILE_ATTRIBUTE_STANDARD_CONTENT_TYPE,
                           G_FILE_QUERY_INFO_NONE,
                           NULL, NULL);
  
  if (info)
    {
      content_type = g_file_info_get_content_type (info);
      
      if (content_type)
        {
          if (g_content_type_is_a (content_type, "application/zip"))
            return AEGIS_COMPRESSION_ZIP;
          else if (g_content_type_is_a (content_type, "application/x-compressed-tar"))
            return AEGIS_COMPRESSION_TAR_GZ;
          else if (g_content_type_is_a (content_type, "application/x-xz-compressed-tar"))
            return AEGIS_COMPRESSION_TAR_XZ;
          else if (g_content_type_is_a (content_type, "application/zstd"))
            return AEGIS_COMPRESSION_ZSTD;
        }
    }
  
  /* Fallback para extensão do arquivo */
  basename = g_file_get_basename (file);
  
  if (g_str_has_suffix (basename, ".zip"))
    return AEGIS_COMPRESSION_ZIP;
  else if (g_str_has_suffix (basename, ".tar.gz") || g_str_has_suffix (basename, ".tgz"))
    return AEGIS_COMPRESSION_TAR_GZ;
  else if (g_str_has_suffix (basename, ".tar.xz") || g_str_has_suffix (basename, ".txz"))
    return AEGIS_COMPRESSION_TAR_XZ;
  else if (g_str_has_suffix (basename, ".zst") || g_str_has_suffix (basename, ".zstd"))
    return AEGIS_COMPRESSION_ZSTD;
  
  /* Padrão */
  return AEGIS_COMPRESSION_ZIP;
}

char *
aegis_utils_format_file_size (gint64 size)
{
  if (size < 1024)
    return g_strdup_printf ("%ld bytes", size);
  else if (size < 1024 * 1024)
    return g_strdup_printf ("%.1f KB", size / 1024.0);
  else if (size < 1024 * 1024 * 1024)
    return g_strdup_printf ("%.1f MB", size / (1024.0 * 1024.0));
  else
    return g_strdup_printf ("%.1f GB", size / (1024.0 * 1024.0 * 1024.0));
}

char *
aegis_utils_format_time (gint64 milliseconds)
{
  if (milliseconds < 1000)
    return g_strdup_printf ("%ld ms", milliseconds);
  else if (milliseconds < 60000)
    return g_strdup_printf ("%.1f s", milliseconds / 1000.0);
  else
    return g_strdup_printf ("%ld min %.1f s", 
                           milliseconds / 60000,
                           (milliseconds % 60000) / 1000.0);
}

AegisBenchmarkResult *
aegis_benchmark_result_new (void)
{
  return g_new0 (AegisBenchmarkResult, 1);
}

void
aegis_benchmark_result_free (AegisBenchmarkResult *result)
{
  if (!result)
    return;
  
  g_free (result->format_name);
  g_free (result->output_file);
  g_free (result);
}
