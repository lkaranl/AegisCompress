#include "config.h"
#include <glib/gi18n.h>
#include "aegis-benchmark.h"
#include "aegis-compression.h"

struct _AegisBenchmark
{
  GObject parent_instance;
};

G_DEFINE_FINAL_TYPE (AegisBenchmark, aegis_benchmark, G_TYPE_OBJECT)

typedef struct {
  AegisBenchmark *benchmark;
  GListModel *files;
  GFile *output_directory;
  GCancellable *cancellable;
  GListStore *results;
  gint current_format;
  AegisCompressionType formats[4];
} BenchmarkTask;

static void
benchmark_task_free (BenchmarkTask *task)
{
  g_clear_object (&task->benchmark);
  g_clear_object (&task->files);
  g_clear_object (&task->output_directory);
  g_clear_object (&task->cancellable);
  g_clear_object (&task->results);
  g_free (task);
}

static void benchmark_next_format (GTask *task);

static void
on_compression_done (GObject *source,
                    GAsyncResult *result,
                    gpointer user_data)
{
  GTask *task = user_data;
  BenchmarkTask *bench_task = g_task_get_task_data (task);
  AegisCompression *compression = AEGIS_COMPRESSION (source);
  g_autoptr(GError) error = NULL;
  gint64 end_time = g_get_monotonic_time ();
  
  if (!aegis_compression_compress_finish (compression, result, &error))
    {
      g_task_return_error (task, g_steal_pointer (&error));
      return;
    }
  
  /* Criar resultado para este formato */
  AegisBenchmarkResult *bench_result = aegis_benchmark_result_new ();
  bench_result->type = bench_task->formats[bench_task->current_format];
  
  switch (bench_result->type)
    {
    case AEGIS_COMPRESSION_ZIP:
      bench_result->format_name = g_strdup ("ZIP");
      break;
    case AEGIS_COMPRESSION_TAR_GZ:
      bench_result->format_name = g_strdup ("TAR.GZ");
      break;
    case AEGIS_COMPRESSION_TAR_XZ:
      bench_result->format_name = g_strdup ("TAR.XZ");
      break;
    case AEGIS_COMPRESSION_ZSTD:
      bench_result->format_name = g_strdup ("ZSTD");
      break;
    }
  
  /* TODO: Calcular tempo real, tamanhos e ratio */
  bench_result->compression_time_ms = 1000; /* Placeholder */
  bench_result->original_size = 1000000;    /* Placeholder */
  bench_result->compressed_size = 500000;   /* Placeholder */
  bench_result->compression_ratio = (double) bench_result->compressed_size / bench_result->original_size;
  
  g_list_store_append (bench_task->results, bench_result);
  aegis_benchmark_result_free (bench_result);
  
  /* Próximo formato */
  bench_task->current_format++;
  benchmark_next_format (task);
}

static void
benchmark_next_format (GTask *task)
{
  BenchmarkTask *bench_task = g_task_get_task_data (task);
  
  if (bench_task->current_format >= 4)
    {
      /* Benchmark concluído */
      g_task_return_pointer (task, 
                            g_object_ref (bench_task->results), 
                            g_object_unref);
      return;
    }
  
  /* Comprimir com o próximo formato */
  AegisCompressionOptions options = {
    .type = bench_task->formats[bench_task->current_format],
    .level = 6,
    .threads = 0,
    .preserve_paths = TRUE
  };
  
  g_autoptr(AegisCompression) compression = aegis_compression_new ();
  g_autofree char *filename = g_strdup_printf ("benchmark_%d.tmp", bench_task->current_format);
  g_autoptr(GFile) output_file = g_file_get_child (bench_task->output_directory, filename);
  
  aegis_compression_compress_async (compression,
                                   bench_task->files,
                                   output_file,
                                   &options,
                                   bench_task->cancellable,
                                   on_compression_done,
                                   task);
}

static void
benchmark_thread_func (GTask *task,
                      gpointer source_object,
                      gpointer task_data,
                      GCancellable *cancellable)
{
  BenchmarkTask *bench_task = task_data;
  
  /* Inicializar formatos a testar */
  bench_task->formats[0] = AEGIS_COMPRESSION_ZIP;
  bench_task->formats[1] = AEGIS_COMPRESSION_TAR_GZ;
  bench_task->formats[2] = AEGIS_COMPRESSION_TAR_XZ;
  bench_task->formats[3] = AEGIS_COMPRESSION_ZSTD;
  
  bench_task->current_format = 0;
  bench_task->results = g_list_store_new (G_TYPE_POINTER);
  
  /* Iniciar benchmark */
  benchmark_next_format (task);
}

static void
aegis_benchmark_class_init (AegisBenchmarkClass *klass)
{
}

static void
aegis_benchmark_init (AegisBenchmark *self)
{
}

AegisBenchmark *
aegis_benchmark_new (void)
{
  return g_object_new (AEGIS_TYPE_BENCHMARK, NULL);
}

void
aegis_benchmark_run_async (AegisBenchmark *self,
                          GListModel *files,
                          GFile *output_directory,
                          GCancellable *cancellable,
                          GAsyncReadyCallback callback,
                          gpointer user_data)
{
  g_autoptr(GTask) task = NULL;
  BenchmarkTask *bench_task;
  
  g_return_if_fail (AEGIS_IS_BENCHMARK (self));
  g_return_if_fail (G_IS_LIST_MODEL (files));
  g_return_if_fail (G_IS_FILE (output_directory));
  
  task = g_task_new (self, cancellable, callback, user_data);
  
  bench_task = g_new0 (BenchmarkTask, 1);
  bench_task->benchmark = g_object_ref (self);
  bench_task->files = g_object_ref (files);
  bench_task->output_directory = g_object_ref (output_directory);
  bench_task->cancellable = cancellable ? g_object_ref (cancellable) : NULL;
  
  g_task_set_task_data (task, bench_task, (GDestroyNotify) benchmark_task_free);
  
  /* Executar em thread separada */
  benchmark_thread_func (task, self, bench_task, cancellable);
}

GListModel *
aegis_benchmark_run_finish (AegisBenchmark *self,
                           GAsyncResult *result,
                           GError **error)
{
  g_return_val_if_fail (AEGIS_IS_BENCHMARK (self), NULL);
  g_return_val_if_fail (g_task_is_valid (result, self), NULL);
  
  return g_task_propagate_pointer (G_TASK (result), error);
}
