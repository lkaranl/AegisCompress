#pragma once

#include <adwaita.h>

G_BEGIN_DECLS

#define AEGIS_TYPE_APPLICATION (aegis_application_get_type())

G_DECLARE_FINAL_TYPE (AegisApplication, aegis_application, AEGIS, APPLICATION, AdwApplication)

AegisApplication *aegis_application_new (void);

G_END_DECLS
