#ifndef PSOMENU_H
#define PSOMENU_H
#include <SDL.h>
#include <stdbool.h>
#include <stdint.h>
#include "pso_layout.h"
#include "pso_text.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct Pso Pso;
/* ABI/API version of this library, independent from the demo executable. */
const char *pso_version(void);
typedef struct { SDL_Color fill, edge, inner, text, selected, track; } PsoTheme;
typedef struct { float scanlines, flicker, jitter; } PsoCrt;
typedef enum { PSO_UP, PSO_DOWN, PSO_LEFT, PSO_RIGHT, PSO_OK, PSO_BACK } PsoAction;
typedef enum { PSO_SOURCE_KEYBOARD, PSO_SOURCE_CONTROLLER, PSO_SOURCE_REMOTE, PSO_SOURCE_POINTER } PsoInputSource;
typedef enum { PSO_TEXT_LEFT, PSO_TEXT_CENTER, PSO_TEXT_RIGHT } PsoTextAlign;
typedef uint64_t PsoWidgetId;
typedef struct { PsoWidgetId focused_id; } PsoFocusScope;
typedef struct { int active_handle; } PsoRangeSlider;
typedef enum { PSO_KEYBOARD_QWERTY, PSO_KEYBOARD_AZERTY, PSO_KEYBOARD_NUMERIC } PsoKeyboardLayout;
typedef struct { bool active, password, virtual_requested; PsoTextComposition composition; } PsoTextEntry;
typedef struct { PsoKeyboardLayout layout; int selected; bool uppercase, symbols, open; } PsoVirtualKeyboard;
/* A virtual-keyboard draft owns a private copy until confirmation. Keep the
 * target buffer alive until the session closes, then call dispose if aborted. */
typedef struct {
    PsoVirtualKeyboard keyboard;
    PsoTextBuffer draft;
    PsoTextBuffer *target;
    PsoTextValidator validator;
    void *userdata;
    char *storage;
    int return_focus;
    PsoWidgetId return_id;
    /* Password sessions deliberately keep the draft out of any text preview. */
    bool active, password;
} PsoVirtualKeyboardSession;
/* Renderer and font path are supplied by host. Renderer remains host-owned. */
Pso *pso_create(SDL_Renderer *renderer, const char *font_path, int font_size);
/* Replace the UI font at current scale, preserving state; failure leaves the old font active. */
bool pso_set_font_path(Pso *p,const char *path);
void pso_destroy(Pso *p);
/* Scales only the UI drawn through this context.  Geometry, hit testing and
 * text caches are updated together; host-owned scene pixels are untouched.
 * Invalid values are normalized and the supported range is 50–200 percent. */
void pso_set_ui_scale(Pso *p, float scale);
float pso_get_ui_scale(const Pso *p);
void pso_theme(Pso *p, PsoTheme theme);
/* Reduce remaining transparency by 20 percent per level, leaving RGB and text unchanged. */
PsoTheme pso_theme_depth(PsoTheme theme,unsigned depth);
/* Set absolute panel opacity (0..100), scaling the original track/inner alpha.
 * Always pass the unscaled theme; RGB, text and borders are unchanged. */
PsoTheme pso_theme_opacity(PsoTheme theme,int percent);
/* Constant increment from base, not compounded: clamp(base + depth*base*ratio/100). */
int pso_opacity_level(int base,int ratio,unsigned depth);
/* Find a keyboard rectangle inside canvas, disjoint from the complete active field.
 * Returns false if even the minimum supported size cannot fit. */
bool pso_keyboard_place(SDL_Rect canvas,SDL_Rect field,int width,int height,int gap,PsoKeyboardLayout layout,SDL_Rect *out);
/* 0 automatic, 1 always virtual, 2 physical (manual virtual is still permitted). */
bool pso_keyboard_should_open(int mode,bool controller_request,bool editing,bool manual);
void pso_crt(Pso *p, PsoCrt crt);
/* Coordinates use host renderer logical space. No clear/present/event polling. */
void pso_begin(Pso *p, double seconds);
void pso_end(Pso *p);
void pso_action(Pso *p, PsoAction action);
void pso_action_from(Pso *p,PsoAction action,PsoInputSource source);
PsoInputSource pso_action_source(const Pso *p,PsoAction action);
/* Applies to subsequently declared widgets in the current frame. Disabled
 * widgets draw normally but do not receive focus or consume input. */
void pso_widget_enabled(Pso *p, bool enabled);
void pso_focus_reset(Pso *p);
/* Foreground modal. Begin before background widgets, foreground after them,
 * end after modal widgets. Calls may be nested; the topmost modal alone
 * receives input and closing it restores focus to its parent. */
typedef struct PsoModal {
    bool active;
    int saved_focus;
    PsoWidgetId saved_id;
    struct PsoModal *parent;
} PsoModal;
void pso_modal_begin(Pso *p,PsoModal *modal);
void pso_modal_foreground(Pso *p);
void pso_modal_end(Pso *p,PsoModal *modal,bool close);
/* Explicit IDs preserve focus when optional controls are inserted, removed or
 * reordered. The ID applies to the next focusable widget declaration. */
PsoWidgetId pso_widget_id_from_string(const char *name);
void pso_next_widget_id(Pso *p, PsoWidgetId id);
void pso_focus_scope_init(PsoFocusScope *scope);
void pso_focus_scope_begin(Pso *p, PsoFocusScope *scope);
void pso_focus_scope_end(Pso *p, PsoFocusScope *scope);
/* Explicit material settings are optional; legacy pso_crt scanlines still work. */
typedef struct { int thickness, gap_percent, contrast_percent, gradient_percent, radius; } PsoPanelMaterial;
void pso_panel_material(Pso *p, PsoPanelMaterial material);
void pso_panel_material_reset(Pso *p);
int pso_material_gap(PsoPanelMaterial material);
int pso_material_pitch(PsoPanelMaterial material);
/* Vertical layout in the host's logical coordinate system. */
typedef struct { SDL_Rect bounds; int row_height, gap, cursor; } PsoLayout;
void pso_layout_init(PsoLayout *layout, SDL_Rect bounds, int row_height, int gap);
bool pso_layout_next(PsoLayout *layout, SDL_Rect *row);
void pso_panel(Pso *p, SDL_Rect r, const char *title);
/* Optional neutral light bevel, e.g. dialogs; ordinary panels stay cyan. */
void pso_panel_light(Pso *p, SDL_Rect r, const char *title);
/* Independent of the existing material/config ABI. Zero shadow preserves 0933. */
typedef enum { PSO_FRAME_DOUBLE_CYAN, PSO_FRAME_SILVER, PSO_FRAME_DARK, PSO_FRAME_NONE } PsoFrameStyle;
typedef struct {
    PsoFrameStyle style;
    int thickness, shadow_depth, shadow_percent, highlight_percent;
} PsoFrameMaterial;
PsoFrameMaterial pso_frame_material_default(void);
void pso_frame_material(Pso *p, PsoFrameMaterial material);
void pso_frame_material_reset(Pso *p);
void pso_get_frame_material(Pso *p, PsoFrameMaterial *out);
/* Explicit per-panel variant, without changing the context's material. */
void pso_panel_styled(Pso *p, SDL_Rect r, const char *title, PsoFrameMaterial material);
void pso_text(Pso *p, int x, int y, const char *text);
void pso_bar(Pso *p, SDL_Rect r, float fraction, SDL_Color color);
void pso_separator(Pso *p, SDL_Rect r);
void pso_key_value(Pso *p, SDL_Rect r, const char *key, const char *value);
bool pso_stepper(Pso *p, SDL_Rect r, const char *label, int *value, int min, int max, int step);
/* A compact vertical-arrow numeric spinner. */
bool pso_spinner(Pso *p, SDL_Rect r, const char *label, int *value, int min, int max, int step);
void pso_get_theme(Pso *p, PsoTheme *out);
void pso_tooltip(Pso *p, SDL_Rect r, const char *text);
bool pso_button(Pso *p, SDL_Rect r, const char *label);
bool pso_toggle(Pso *p, SDL_Rect r, const char *label, bool *value);
bool pso_slider(Pso *p, SDL_Rect r, const char *label, int *value, int min, int max);
/* A single focus slot controlling an ordered low/high pair. Left/right and
 * wheel adjust the selected handle; OK switches handles. */
void pso_range_slider_init(PsoRangeSlider *slider);
bool pso_range_slider(Pso *p, SDL_Rect r, const char *label, PsoRangeSlider *slider,
                      int *low, int *high, int min, int max);
bool pso_choice(Pso *p, SDL_Rect r, const char *label, const char *const *items, int count, int *selected);
bool pso_checkbox(Pso *p, SDL_Rect r, const char *label, bool *value);
bool pso_radio(Pso *p, SDL_Rect r, const char *label, int value, int *selected);
bool pso_radio_group(Pso *p, SDL_Rect r, const char *const *items, int count, int *selected);
bool pso_icon_button(Pso *p, SDL_Rect r, const char *icon, const char *tooltip);
/* Header control for caller-owned collapsible content. */
bool pso_collapsible(Pso *p, SDL_Rect r, const char *label, bool *expanded);
/* Texture lifetime remains host-owned; no image decoder is required. */
void pso_image(Pso *p, SDL_Rect r, SDL_Texture *texture);
void pso_text_aligned(Pso *p, SDL_Rect r, const char *text, PsoTextAlign alignment);
void pso_text_ellipsis(Pso *p, SDL_Rect r, const char *text, PsoTextAlign alignment);
/* Continuous single-line scroll when text overflows; seconds is elapsed time. */
void pso_text_marquee(Pso *p, SDL_Rect r, const char *text, double seconds, float speed);
/* Optional borrowed texture; keycap label used when texture is NULL. */
typedef struct { const char *key, *description; SDL_Texture *icon; } PsoControlHint;
void pso_controls_marquee(Pso *p, SDL_Rect r, const PsoControlHint *items, int count, double seconds, float speed);
void pso_text_wrapped(Pso *p, SDL_Rect r, const char *text, int line_height, int max_lines);
void pso_readonly(Pso *p, SDL_Rect r, const char *text);
void pso_progress_indeterminate(Pso *p, SDL_Rect r, double seconds, SDL_Color color);
void pso_status(Pso *p, SDL_Rect r, const char *text, SDL_Color color);
void pso_scroll_view_init(PsoScrollView *view);
/* Begins a clipped vertical content region. Draw children using the returned
 * content rectangle; call pso_scroll_view_end after the children. */
bool pso_scroll_view_begin(Pso *p, PsoScrollView *view, SDL_Rect viewport,
                           int content_height, SDL_Rect *content);
void pso_scroll_view_end(Pso *p, PsoScrollView *view);
void pso_text_entry_init(PsoTextEntry *entry, bool password);
/* The host routes SDL text/key events to the active entry before translating
 * them to navigation actions. Returns true when the event belongs to entry. */
bool pso_text_entry_event(PsoTextEntry *entry, PsoTextBuffer *buffer,
                          const SDL_Event *event, PsoTextValidator validator, void *userdata);
/* Consumes a controller/remote activation request raised by a focused field. */
bool pso_text_entry_take_virtual_request(PsoTextEntry *entry);
/* Selects the compact keypad for the built-in numeric validator, otherwise
 * the regular keyboard.  Hosts may still explicitly choose another layout. */
PsoKeyboardLayout pso_text_entry_keyboard_layout(const PsoTextEntry *entry,
                                                 PsoTextValidator validator);
bool pso_text_entry(Pso *p, SDL_Rect r, const char *label, PsoTextEntry *entry,
                    PsoTextBuffer *buffer);
/* Numeric entry uses pso_text_validate_number in the event/keyboard adapter. */
bool pso_search_entry(Pso *p,SDL_Rect r,PsoTextEntry *entry,PsoTextBuffer *buffer);
bool pso_numeric_entry(Pso *p,SDL_Rect r,const char *label,PsoTextEntry *entry,PsoTextBuffer *buffer);
typedef struct { PsoTextEntry entry; int first_line,horizontal; } PsoTextArea;
void pso_text_area_init(PsoTextArea *area);
bool pso_text_area_event(PsoTextArea *area,PsoTextBuffer *buffer,const SDL_Event *event);
bool pso_text_area(Pso *p,SDL_Rect r,PsoTextArea *area,PsoTextBuffer *buffer);
void pso_virtual_keyboard_init(PsoVirtualKeyboard *keyboard, PsoKeyboardLayout layout);
/* Returns -1 on cancel, 0 while open, and 1 on confirm. */
int pso_virtual_keyboard(Pso *p, SDL_Rect r, PsoVirtualKeyboard *keyboard,
                         PsoTextBuffer *buffer, PsoTextValidator validator, void *userdata);
void pso_virtual_keyboard_session_init(PsoVirtualKeyboardSession *session);
bool pso_virtual_keyboard_session_begin(Pso *p,PsoVirtualKeyboardSession *session,
                                        PsoTextBuffer *target,PsoKeyboardLayout layout,
                                        PsoTextValidator validator,void *userdata);
/* Starts a transactional session for an editable field. It carries password
 * state and never adds a draft text preview to the keyboard surface. */
bool pso_virtual_keyboard_session_begin_entry(Pso *p,PsoVirtualKeyboardSession *session,
                                              const PsoTextEntry *entry,PsoTextBuffer *target,
                                              PsoKeyboardLayout layout,PsoTextValidator validator,
                                              void *userdata);
/* Returns 1 after a validated commit, -1 after cancellation, 0 while open. */
int pso_virtual_keyboard_session(Pso *p,SDL_Rect r,PsoVirtualKeyboardSession *session);
void pso_virtual_keyboard_session_dispose(PsoVirtualKeyboardSession *session);
/* Optional input helpers: coordinates are in host logical space. */
void pso_pointer(Pso *p, int x, int y, bool click);
/* Stateful primary-button adapter for dragging controls. Call on down, motion
 * while held, and up; pso_pointer remains available for edge-click adapters. */
void pso_pointer_button(Pso *p, int x, int y, bool primary_down);
/* Positive steps = wheel up; coordinates are host logical pixels. */
void pso_wheel(Pso *p, int x, int y, int steps);
bool pso_back(Pso *p);
int pso_focus_index(const Pso *p);
void pso_focus_set(Pso *p, int index);
typedef struct { int page[16], focus[16], depth; } PsoNav;
void pso_nav_init(PsoNav *n, int root);
int pso_nav_page(const PsoNav *n);
bool pso_nav_push(Pso *p, PsoNav *n, int page);
bool pso_nav_pop(Pso *p, PsoNav *n);
typedef struct { int selected, first; } PsoList;
bool pso_list(Pso *p, SDL_Rect r, const char *const *items, int count, int visible, PsoList *state);
bool pso_tabs(Pso *p, SDL_Rect r, const char *const *items, int count, int *selected);
void pso_scrollbar(Pso *p, SDL_Rect r, int first, int visible, int total);
void pso_badge(Pso *p, SDL_Rect r, const char *text, SDL_Color color);
void pso_panel_variant(Pso *p, SDL_Rect r, const char *title, bool accent);
/* Modal is drawn instead of underlying interactive widgets. Returns -1/0/1. */
int pso_confirm(Pso *p, SDL_Rect r, const char *title, const char *message);
#ifdef __cplusplus
}
#endif
#include "pso_config.h"
#include "pso_input.h"
#include "pso_layout.h"
#include "pso_crt.h"
#include "pso_gles.h"
#include "pso_extra.h"
#include "pso_image.h"
#include "pso_terminal.h"
#include "pso_cyber.h"
#include "pso_settings.h"
#include "pso_window.h"
#include "pso_theme_file.h"
#endif
