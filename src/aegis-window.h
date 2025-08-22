#pragma once

#include <adwaita.h>

G_BEGIN_DECLS

#define AEGIS_TYPE_WINDOW (aegis_window_get_type())

G_DECLARE_FINAL_TYPE (AegisWindow, aegis_window, AEGIS, WINDOW, AdwApplicationWindow)

void aegis_window_add_file (AegisWindow *self, GFile *file);

G_END_DECLS
