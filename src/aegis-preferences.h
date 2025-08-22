#pragma once

#include <adwaita.h>

G_BEGIN_DECLS

#define AEGIS_TYPE_PREFERENCES (aegis_preferences_get_type())

G_DECLARE_FINAL_TYPE (AegisPreferences, aegis_preferences, AEGIS, PREFERENCES, AdwPreferencesWindow)

AegisPreferences *aegis_preferences_new (void);

G_END_DECLS
