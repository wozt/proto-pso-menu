#ifndef PSO_DEMO_MENU_H
#define PSO_DEMO_MENU_H

#include "psomenu.h"
#include "pso_gles.h"
#include "pso_control_icons.h"
#include <stddef.h>

typedef struct {
    PsoNav nav;
    PsoFocusScope gallery_focus;
    PsoRetroFx fx;
    PsoList list;
    PsoScrollView layout_scroll;
    PsoTextBuffer text_buffer;
    PsoTextEntry text_entry;
    PsoVirtualKeyboard text_keyboard;
    PsoVirtualKeyboardSession text_session;
    PsoRangeSlider gallery_range;
    PsoList data_table, data_tree, data_grid;
    PsoTreeNode tree_nodes[7];
    PsoScrollView log_scroll;
    PsoTextBuffer search_buffer, numeric_buffer, notes_buffer;
    PsoTextEntry search_entry, numeric_entry;
    PsoTextArea notes_area;
    PsoVirtualKeyboardSession extra_session;
    PsoFileBrowser browser;
    PsoToastQueue toasts;
    SDL_Color preview_color;
    char search_storage[128], numeric_storage[32], notes_storage[1024];
    int accordion, data_page, graph_mode, keyboard_layout;
    bool color_hsv, directory_mode, file_browser_ready;
    double progress_start;
    int dialog_kind;
    PsoInput *input_adapter;
    PsoControlIcons *control_icons;
    int binding_action; bool binding_capture, binding_capture_controller;
    const char *binding_status;
    PsoModal modal;
    PsoTextEntry dialog_entry;
    PsoTextBuffer dialog_buffer;
    PsoVirtualKeyboardSession dialog_session;
    char dialog_draft[128], dialog_value[128];
    SDL_Color dialog_color;

    PsoGlesDiagnostics gpu_diagnostics;
    SDL_Texture *gallery_image;
    SDL_Texture *png_image;
    const char *png_status;
    int image_clicks;
    PsoFilteredList filtered; PsoSearchCombo combo;
    int filter_selected,combo_selected;
    PsoTerminal *terminal;
    PsoModal terminal_modal;
    bool terminal_open, terminal_close_requested;
    PsoVirtualKeyboardSession terminal_session;
    PsoTextBuffer terminal_buffer;
    char terminal_input[256];
    PsoCyberSettings cyber;
    /* Glyph source is demo-only: -2 local original atlas, -1 generated atlas,
     * otherwise a PsoCyberGlyphSet value rendered through bundled Unifont. */
    int cyber_glyph_set, cyber_glyph_applied;
    int cyber_glyph_weight, cyber_glyph_weight_applied;
    int cyber_unicode_gain, cyber_unicode_gain_applied;
    bool cyber_original_available;
    char cyber_original_atlas[4096];
    const char *cyber_glyph_status;
    char text_storage[128];
    bool crt, tuned, grid, visible, run, gpu_diagnostics_valid;
    /* Demo-only preference: never written to SDK profiles or Cyber captures. */
    bool show_fps, fps_dirty;
    bool desktop_alpha, desktop_alpha_available, custom_window;
    double fps_display, frame_ms_display;
    /* 0/1/2 = 30/60/120, 3 = unlimited, 4 = VSync. Demo-only preference. */
    int frame_limit;
    int ui_scale;
    bool pso_cursor;
    SDL_Point cursor_point;
    double cursor_last_motion;
    PsoWindow gallery_window;
    bool frame_limit_dirty, ui_scale_dirty, vsync_active;
    const char *frame_pacing_status;
    bool gallery_toggle, gallery_extended_open;
    int pattern, brightness;
    int render_height; /* runtime only; selected on command line */
    int thickness, gap, contrast, gradient, radius;
    int frame_style, frame_width, frame_shadow_depth, frame_shadow, frame_highlight;
    int opacity, red, green, blue;
    PsoTheme ui_theme;
    int theme_preset, theme_color, theme_applied;
    SDL_Color cyber_background, cyber_grid, cyber_glyph;
    int scan, mask, jitter;
    int cross, frequency, softness, lines, sharpness;
    int warp_x, warp_y, vignette, corner, gamma, phosphor, compensation, flicker;
    int gallery_tab, gallery_choice, gallery_level, gallery_clicks, gallery_radio, gallery_icon_clicks, gallery_range_low, gallery_range_high, gallery_spinner, preset_slot;
    const char *profile_status;
    const char *dialog_status;
    const char *preset_status;
    const char *text_status;
} DemoMenu;

bool demo_preset(DemoMenu *s,bool save);
bool demo_preset_startup(DemoMenu *s);
bool demo_sweetspot(DemoMenu *s, bool has_gl);
bool demo_reset_appearance(DemoMenu *s);
bool demo_reset_frame(DemoMenu *s);
bool demo_reset_tuning(DemoMenu *s);
bool demo_asset_path(char *out, size_t out_size, const char *relative_path);
void demo_menu_init(DemoMenu *s, bool has_gl);
void demo_menu_shutdown(DemoMenu *s);
void demo_menu_capabilities(DemoMenu *s, PsoGles *gl);
void demo_menu_set_gallery_image(DemoMenu *s, SDL_Texture *texture);
void demo_menu_draw(DemoMenu *s, Pso *p, PsoGles *gl, double seconds);
/* State-driven pages have no time-based pixels apart from the demo diagnostics
 * and pointer, so a GLES host may reuse their rendered layer between input
 * invalidations. Pages with text editing, terminal output, toasts or animation
 * deliberately return false. */
bool demo_menu_static_frame(const DemoMenu *s);
bool demo_menu_profile(DemoMenu *s, PsoGles *gl, bool tuned);
PsoGlesTuning demo_menu_tuning(const DemoMenu *s);
/* Route raw text/IME and editing-key events before navigation translation. */
bool demo_menu_text_event(DemoMenu *s, const SDL_Event *event);
bool demo_menu_text_active(const DemoMenu *s);
/* Headless regression: visit every page without a GLES context. */
int demo_menu_smoke_count(void);
void demo_menu_smoke_page(DemoMenu *s, Pso *p, int index);
#endif
