#pragma once

#include <glib-object.h>
#include <gio/gio.h>

G_BEGIN_DECLS

#define AEGIS_TYPE_DECOMPRESSION (aegis_decompression_get_type())

G_DECLARE_FINAL_TYPE (AegisDecompression, aegis_decompression, AEGIS, DECOMPRESSION, GObject)

typedef struct {
  char *name;
  char *path;
  gint64 size;
  gboolean is_directory;
} AegisArchiveEntry;

AegisDecompression *aegis_decompression_new (void);

void aegis_decompression_list_async (AegisDecompression *self,
                                    GFile *archive_file,
                                    GCancellable *cancellable,
                                    GAsyncReadyCallback callback,
                                    gpointer user_data);

GListModel *aegis_decompression_list_finish (AegisDecompression *self,
                                            GAsyncResult *result,
                                            GError **error);

void aegis_decompression_extract_async (AegisDecompression *self,
                                       GFile *archive_file,
                                       GFile *output_directory,
                                       GCancellable *cancellable,
                                       GAsyncReadyCallback callback,
                                       gpointer user_data);

gboolean aegis_decompression_extract_finish (AegisDecompression *self,
                                            GAsyncResult *result,
                                            GError **error);

/* Utilitários para AegisArchiveEntry */
AegisArchiveEntry *aegis_archive_entry_new (const char *name, 
                                           const char *path,
                                           gint64 size,
                                           gboolean is_directory);
void aegis_archive_entry_free (AegisArchiveEntry *entry);

G_DEFINE_AUTOPTR_CLEANUP_FUNC (AegisArchiveEntry, aegis_archive_entry_free)

G_END_DECLS
