#ifndef PSO_THEME_FILE_H
#define PSO_THEME_FILE_H
#include "psomenu.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Text theme format: six `name=r,g,b,a` rows. Unknown rows are ignored so
 * future files remain readable by older SDKs. Loading is atomic on success. */
bool pso_theme_load_file(const char *path,PsoTheme *out);
bool pso_theme_save_file(const char *path,const PsoTheme *theme);
#ifdef __cplusplus
}
#endif
#endif
