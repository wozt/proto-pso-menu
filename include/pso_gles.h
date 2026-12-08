#ifndef PSO_GLES_H
#define PSO_GLES_H
#include <SDL.h>
#include <stdbool.h>
#include "pso_retro_fx.h"
#include "pso_cyber.h"
typedef struct PsoGles PsoGles;
/* Desktop window setup: hints before SDL_Init; prepare after SDL_Init and
 * before window creation; check after making the GLES context current.
 * Request SDL_GL_ALPHA_SIZE=8 when prepare succeeds. Unsupported platforms
 * return false; the host can retain its normal opaque rendering path. */
void pso_desktop_alpha_init_hints(void);
bool pso_desktop_alpha_prepare(void);
bool pso_desktop_alpha_check(SDL_Window *window);
void pso_desktop_alpha_reset(void);
typedef struct {
    float warp_x, warp_y, vignette, corner, gamma, sharpness;
    float phosphor, compensation, flicker, virtual_lines;
    float cross_strength, cross_frequency, cross_softness;
} PsoGlesTuning;
typedef struct {
    char vendor[128], renderer[128], version[128], glsl_version[128];
    int maximum_texture_size, texture_units;
    bool fragment_high_precision, framebuffer_complete;
    bool shader_compiled, shader_rendered, multipass_rendered;
} PsoGlesDiagnostics;
void pso_gles_retro_settings(PsoGles *g,const PsoRetroFx *settings);
bool pso_gles_retro_ready(const PsoGles *g);
bool pso_gles_diagnostics(PsoGles *g, PsoGlesDiagnostics *out);
/* Owns GLES resources, not the SDL window. Surface is RGBA32, tightly packed. */
PsoGles *pso_gles_create(SDL_Window *window, const char *shader_path, int w, int h);
void pso_gles_destroy(PsoGles *g);
bool pso_gles_present(PsoGles *g, SDL_Surface *surface, bool enabled, float scan, float mask);
/* Present premultiplied RGBA UI to an alpha-capable desktop window. */
bool pso_gles_present_alpha(PsoGles *g,SDL_Surface *surface);
/* Native alpha frame width as fraction of viewport height; zero disables frame. */
void pso_gles_native_frame(PsoGles *g,float relative_width);
/* Full anti-aliasing transition in physical output pixels, default 2, range 0..5. */
void pso_gles_contour_smoothing(PsoGles *g,float pixels);
/* Requires the *_alpha.glsl CRT assets. Pass NULL tuning for original CRT.
 * RGBA input and desktop output use premultiplied RGB. */
#define PSO_GLES_DESKTOP_ALPHA_FX 1
bool pso_gles_present_alpha_fx(PsoGles *g,SDL_Surface *surface,bool enabled,float scan,float mask,const PsoGlesTuning *tuning);
typedef struct { unsigned min_alpha,max_alpha; size_t transparent,partial,opaque,invalid_rgb; } PsoGlesAlphaStats;
/* Readback of the first frame after entering alpha mode, before buffer swap. */
bool pso_gles_alpha_stats(PsoGles *g,PsoGlesAlphaStats *out);
/* Hardware Cyber path: draw the cached projected grid into a private GLES
 * scene, then composite the transparent SDL glyph/UI layer and run the same
 * presenter/CRT path as pso_gles_present. */
bool pso_gles_cyber_begin(PsoGles *g,const PsoCyberGrid *grid,SDL_Color background);
/* Same Cyber compositor, with optional lattice and a premultiplied alpha
 * target. The palette color itself is supplied as straight RGBA. */
bool pso_gles_cyber_begin_layers(PsoGles *g,const PsoCyberGrid *grid,SDL_Color background,bool draw_grid);
/* Present a premultiplied SDL overlay on the Cyber scene to an ARGB window. */
bool pso_gles_cyber_present_alpha(PsoGles *g,SDL_Surface *overlay,bool enabled,float scan,float mask,const PsoGlesTuning *tuning);
bool pso_gles_cyber_glyphs(PsoGles *g,const PsoCyberGlyphBatch *glyphs);
bool pso_gles_cyber_present(PsoGles *g,SDL_Surface *overlay,bool enabled,float scan,
                            float mask,const PsoGlesTuning *tuning);
/* Composites an RGBA32 UI layer over the host's currently bound framebuffer.
 * It neither clears nor swaps; pixels with zero UI alpha are untouched. */
bool pso_gles_composite_overlay(PsoGles *g, SDL_Surface *ui, bool enabled,
                                float scan, float mask);
void pso_gles_pointer(PsoGles *g, int x, int y, bool enabled, int *lx, int *ly);
/* Optional profile; loading failure never replaces the original shader. */
bool pso_gles_load_tuned(PsoGles *g, const char *shader_path);
bool pso_gles_present_tuned(PsoGles *g, SDL_Surface *surface, float scan, float mask,
                            const PsoGlesTuning *tuning);
void pso_gles_pointer_tuned(PsoGles *g, int x, int y, const PsoGlesTuning *tuning,
                            int *lx, int *ly);
#endif
