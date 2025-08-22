#pragma once

#include <glib.h>
#include <gio/gio.h>

G_BEGIN_DECLS

/* Tipos de compressão suportados */
typedef enum {
  AEGIS_COMPRESSION_ZIP,
  AEGIS_COMPRESSION_TAR_GZ,
  AEGIS_COMPRESSION_TAR_XZ,
  AEGIS_COMPRESSION_ZSTD
} AegisCompressionType;

/* Estrutura para resultados de benchmark */
typedef struct {
  AegisCompressionType type;
  char *format_name;
  gint64 compression_time_ms;
  gint64 original_size;
  gint64 compressed_size;
  double compression_ratio;
  char *output_file;
} AegisBenchmarkResult;

/* Utilitários gerais */
char *aegis_utils_get_temp_dir (void);
void aegis_utils_cleanup_temp_files (const char *temp_dir, gint days_old);
gboolean aegis_utils_is_archive_file (GFile *file);
AegisCompressionType aegis_utils_detect_compression_type (GFile *file);
char *aegis_utils_format_file_size (gint64 size);
char *aegis_utils_format_time (gint64 milliseconds);

/* Gerenciamento de resultados */
AegisBenchmarkResult *aegis_benchmark_result_new (void);
void aegis_benchmark_result_free (AegisBenchmarkResult *result);

G_DEFINE_AUTOPTR_CLEANUP_FUNC (AegisBenchmarkResult, aegis_benchmark_result_free)

G_END_DECLS
