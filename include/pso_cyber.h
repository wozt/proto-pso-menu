#ifndef PSO_CYBER_H
#define PSO_CYBER_H

#include <SDL.h>
#include <stdbool.h>
#include <stddef.h>
#include "pso_config.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct PsoCyber PsoCyber;
typedef struct { SDL_Color background, grid, glyph; } PsoCyberPalette;

/* Script collections used by pso_cyber_load_glyph_set().  They contain
 * representative Unicode characters rather than translated UI text, so the
 * Cyber Background remains decorative and language-neutral. */
typedef enum {
    PSO_CYBER_GLYPH_SET_LATIN,
    PSO_CYBER_GLYPH_SET_CYRILLIC,
    PSO_CYBER_GLYPH_SET_GREEK,
    PSO_CYBER_GLYPH_SET_JAPANESE,
    PSO_CYBER_GLYPH_SET_CHINESE,
    PSO_CYBER_GLYPH_SET_KOREAN,
    PSO_CYBER_GLYPH_SET_THAI,
    PSO_CYBER_GLYPH_SET_ARABIC,
    PSO_CYBER_GLYPH_SET_HEBREW,
    PSO_CYBER_GLYPH_SET_DEVANAGARI,
    PSO_CYBER_GLYPH_SET_ARMENIAN,
    PSO_CYBER_GLYPH_SET_GEORGIAN,
    PSO_CYBER_GLYPH_SET_ETHIOPIC,
    PSO_CYBER_GLYPH_SET_RUNIC,
    PSO_CYBER_GLYPH_SET_COUNT
} PsoCyberGlyphSet;

/* Read-only cached lattice used by an optional hardware compositor.  The
 * points remain owned by PsoCyber and stay valid until the next configure,
 * palette or render call.  `revision` changes whenever the line geometry or
 * its colour/intensity must be uploaded again. */
typedef struct {
    const SDL_Point *horizontal, *vertical;
    int horizontal_rows, horizontal_points, vertical_columns, vertical_points;
    int logical_width, logical_height;
    SDL_Color color;
    int intensity;
    unsigned revision;
} PsoCyberGrid;

/* A local reference atlas and its projected, time-varying glyph quads. This
 * view is optional: it is unavailable for the font fallback, whose larger
 * character set remains rendered by SDL. */
typedef struct {
    const SDL_Surface *atlas;
    const SDL_Vertex *vertices;
    const int *indices;
    int vertex_count, index_count;
    int logical_width, logical_height;
    unsigned atlas_revision;
} PsoCyberGlyphBatch;

typedef enum {
    PSO_CYBER_LAYER_CLEAR  = 1u << 0,
    PSO_CYBER_LAYER_GRID   = 1u << 1,
    PSO_CYBER_LAYER_GLYPHS = 1u << 2,
    PSO_CYBER_LAYER_ALL = PSO_CYBER_LAYER_CLEAR | PSO_CYBER_LAYER_GRID |
                          PSO_CYBER_LAYER_GLYPHS
} PsoCyberLayers;

/* Geometry is authored in the SDK's 1920x1080 logical coordinate space. The
 * host may use SDL logical-size scaling; changing that size invalidates the
 * projection cache before the next render. */
typedef struct {
    unsigned geometry_rebuilds;
    unsigned glyphs;
    unsigned grid_points;
    unsigned last_draw_calls;
    unsigned last_glyph_draws;
    size_t cache_bytes;
} PsoCyberStats;

/* The renderer remains host-owned. `fallback_font` is used only when neither
 * PSO_GLYPH_FONT nor a valid PSO_GLYPH_ATLAS is available. The component
 * initializes SDL_ttf only when the host has not done so already. */
PsoCyber *pso_cyber_create(SDL_Renderer *renderer, const char *fallback_font);
void pso_cyber_destroy(PsoCyber *cyber);
void pso_cyber_configure(PsoCyber *cyber, const PsoCyberSettings *settings);
const PsoCyberSettings *pso_cyber_settings(const PsoCyber *cyber);
/* Color-only palette: changing it never invalidates the frozen geometry cache.
 * CLEAR honors background.a and writes premultiplied RGBA. */
void pso_cyber_palette(PsoCyber *cyber,const PsoCyberPalette *palette);
void pso_cyber_get_palette(const PsoCyber *cyber,PsoCyberPalette *out);

/* A reference atlas is a non-redistributed 192x192 BMP arranged as 36 32px
 * cells. A font may provide a larger fallback character set. Both calls
 * replace the current glyph resources only after successful loading. */
bool pso_cyber_load_atlas(PsoCyber *cyber, const char *path);
bool pso_cyber_load_font(PsoCyber *cyber, const char *path);
/* Loads the selected representative Unicode script from `font_path`. Missing
 * code points are skipped; the call fails if fewer than 16 glyphs are present.
 * GNU Unifont is bundled by the demo for its broad Unicode coverage. */
bool pso_cyber_load_glyph_set(PsoCyber *cyber, PsoCyberGlyphSet set,
                              const char *font_path);
/* Advanced form for font-backed glyph sets. `stroke_weight` is 0..100 and
 * changes only the rasterized stroke; `unicode_gain` is 100..300 percent and
 * changes only the font-source opacity calibration. Atlas sources are fixed. */
bool pso_cyber_load_glyph_set_tuned(PsoCyber *cyber, PsoCyberGlyphSet set,
                                    const char *font_path, int stroke_weight,
                                    int unicode_gain);

/* Copies up to eight UTF-8 messages (95 bytes each). Passing NULL or zero
 * restores the built-in hidden messages. */
bool pso_cyber_set_messages(PsoCyber *cyber, const char *const *messages, size_t count);

/* Clears and renders only the Cyber Background. Geometry is cached; on normal
 * frames the glyph cycle changes only selection and alpha. */
bool pso_cyber_render(PsoCyber *cyber, double seconds);
/* Renders selected layers.  This permits a GLES host to draw the immutable
 * lattice itself while retaining the exact local PSO glyph resources. */
bool pso_cyber_render_layers(PsoCyber *cyber, double seconds, unsigned layers);
/* Ensures and exposes the cached grid without drawing it. */
bool pso_cyber_grid(PsoCyber *cyber, PsoCyberGrid *out);
bool pso_cyber_glyph_batch(PsoCyber *cyber,double seconds,PsoCyberGlyphBatch *out);
void pso_cyber_stats(const PsoCyber *cyber, PsoCyberStats *out);

#ifdef __cplusplus
}
#endif
#endif
