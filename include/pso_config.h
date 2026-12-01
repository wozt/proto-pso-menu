#ifndef PSO_CONFIG_H
#define PSO_CONFIG_H

#include <stdbool.h>
#include "pso_retro_fx.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Persistent visual settings. Runtime navigation and input state are excluded. */
typedef struct {
    int opacity, red, green, blue;
    int thickness, gap, contrast, gradient, radius;
    int scan, mask, jitter;
    int cross, frequency, softness, lines, sharpness;
    int warp_x, warp_y, vignette, corner, gamma, phosphor, compensation, flicker;
    PsoRetroFx fx;
    int pattern, brightness;
    bool crt, tuned, grid;
} PsoConfig;

/* Reads the documented V2 format, or a compatible V1 file. The output is not
 * modified on failure.  Factory settings must be read from the installed
 * sweetspot.conf; this prevents a second, drifting copy of its values. */
bool pso_config_load_path(const char *path, PsoConfig *out);
bool pso_config_load_factory(const char *asset_directory, PsoConfig *out);
/* Writes V2 through path.tmp and renames it only after close succeeds. */
bool pso_config_save_path(const char *path, const PsoConfig *config);

#ifdef __cplusplus
}
#endif
#endif
