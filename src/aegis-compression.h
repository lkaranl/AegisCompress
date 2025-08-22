#pragma once

#include <glib-object.h>
#include <gio/gio.h>
#include "aegis-utils.h"

G_BEGIN_DECLS

#define AEGIS_TYPE_COMPRESSION (aegis_compression_get_type())

G_DECLARE_FINAL_TYPE (AegisCompression, aegis_compression, AEGIS, COMPRESSION, GObject)

typedef struct {
  AegisCompressionType type;
  gint level;
  gint threads;
  gboolean preserve_paths;
} AegisCompressionOptions;

AegisCompression *aegis_compression_new (void);

void aegis_compression_compress_async (AegisCompression *self,
                                      GListModel *files,
                                      GFile *output_file,
                                      AegisCompressionOptions *options,
                                      GCancellable *cancellable,
                                      GAsyncReadyCallback callback,
                                      gpointer user_data);

gboolean aegis_compression_compress_finish (AegisCompression *self,
                                           GAsyncResult *result,
                                           GError **error);

G_END_DECLS
