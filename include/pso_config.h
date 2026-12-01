#ifndef PSO_CONFIG_H
#define PSO_CONFIG_H

#include <stdbool.h>
#include <stddef.h>
#include "pso_retro_fx.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Decorative cyber-grid settings, independent from CRT effects. */
typedef struct {
    int glyphs, cell, curvature, grid_intensity, glyph_intensity, center_visibility;
    int refresh_ms, hold_percent, blank_percent, messages;
    /* V10 uses vertical_fov and camera_depth for the interior ellipsoid.
       Other historical projection fields remain for profile compatibility. */
    int projection, vertical_fov, camera_depth, sphere_radius, angular_coverage;
    int glyph_scale, grid_ratio, projection_preset;
    int vertical_curvature;
    int diagonal_curvature; /* Retained for V9 compatibility; no longer rendered. */
} PsoCyberSettings;
PsoCyberSettings pso_cyber_defaults(void);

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
    int frame_style, frame_width, frame_shadow_depth, frame_shadow, frame_highlight;
    PsoCyberSettings cyber;
} PsoConfig;

/* Reads V10, or compatible V1-V9 files with default missing settings. The output is not
 * modified on failure.  Factory settings must be read from the installed
 * sweetspot.conf; this prevents a second, drifting copy of its values. */
bool pso_config_load_path(const char *path, PsoConfig *out);
bool pso_config_load_factory(const char *asset_directory, PsoConfig *out);
/* Writes V10 through path.tmp and renames it only after close succeeds. */
bool pso_config_save_path(const char *path, const PsoConfig *config);
/* A profile name is ASCII letters/digits plus '-', '_' or space. The caller
 * owns the profile directory; no directory is created by these helpers. */
bool pso_config_named_path(char *out, size_t out_size, const char *directory,
                           const char *name);
bool pso_config_load_named(const char *directory, const char *name, PsoConfig *out);
bool pso_config_save_named(const char *directory, const char *name,
                           const PsoConfig *config);

#ifdef __cplusplus
}
#endif
#endif
