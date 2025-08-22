#pragma once

#include <glib-object.h>
#include <gio/gio.h>
#include "aegis-utils.h"

G_BEGIN_DECLS

#define AEGIS_TYPE_BENCHMARK (aegis_benchmark_get_type())

G_DECLARE_FINAL_TYPE (AegisBenchmark, aegis_benchmark, AEGIS, BENCHMARK, GObject)

AegisBenchmark *aegis_benchmark_new (void);

void aegis_benchmark_run_async (AegisBenchmark *self,
                               GListModel *files,
                               GFile *output_directory,
                               GCancellable *cancellable,
                               GAsyncReadyCallback callback,
                               gpointer user_data);

GListModel *aegis_benchmark_run_finish (AegisBenchmark *self,
                                       GAsyncResult *result,
                                       GError **error);

G_END_DECLS
