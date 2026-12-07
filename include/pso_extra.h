#ifndef PSO_EXTRA_H
#define PSO_EXTRA_H
#include "psomenu.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Caller-owned selection. Tables accept row-major cells; only visible rows draw. */
bool pso_table(Pso *p, SDL_Rect r, const char *const *headers, int columns,
               const char *const *cells, int rows, PsoList *state);
/* Optional row icons. The original table API remains visually unchanged. */
bool pso_table_icons(Pso *p, SDL_Rect r, const char *const *headers, int columns,
                     const char *const *cells, SDL_Texture *const *images,
                     int rows, PsoList *state);
/* Expanded state is caller-owned; nodes are in preorder with depth >= 0. */
typedef struct { const char *label; int depth; bool branch; bool expanded; } PsoTreeNode;
bool pso_tree(Pso *p, SDL_Rect r, PsoTreeNode *nodes, int count, PsoList *state);
bool pso_tree_icons(Pso *p, SDL_Rect r, PsoTreeNode *nodes,
                    SDL_Texture *const *images, int count, PsoList *state);
bool pso_list_icons(Pso *p, SDL_Rect r, const char *const *items,
                    SDL_Texture *const *images, int count, int visible,
                    PsoList *state);
bool pso_icon_grid(Pso *p, SDL_Rect r, const char *const *labels,
                   SDL_Texture *const *images, int count, int columns, PsoList *state);
/* Fixed rows/columns, separate translucent frames, NULL label = empty slot. */
/* Empty slots remain visually transparent but accept focus and activation. */
bool pso_icon_cards_selectable(Pso *p, SDL_Rect r, const char *const *labels,
                    SDL_Texture *const *images, int count, int columns,
                    int rows, int gap, int *selected,bool empty_selectable);
bool pso_icon_cards(Pso *p, SDL_Rect r, const char *const *labels,
                    SDL_Texture *const *images, int count, int columns,
                    int rows, int gap, int *selected);
void pso_log_view(Pso *p, SDL_Rect r, const char *const *lines, int count, PsoScrollView *scroll);
/* Click selected header again to collapse; -1 means no open section. */
bool pso_accordion(Pso *p, SDL_Rect r, const char *const *labels, int count, int *expanded);
/* Color values are independent from global theme and CRT configuration. */
void pso_rgb_to_hsv(SDL_Color c, int *h, int *s, int *v);
SDL_Color pso_hsv_to_rgb(int h, int s, int v, Uint8 alpha);
bool pso_color_picker(Pso *p, SDL_Rect r, SDL_Color *color, bool hsv);
bool pso_color_parse_hex(const char *text, SDL_Color *out);
void pso_graph(Pso *p, SDL_Rect r, const float *samples, int count, float lo, float hi, bool bars, SDL_Color color);
/* Histogram of finite samples within the inclusive [lo,hi] range. */
int pso_histogram_bins(const float *samples,int count,float lo,float hi,int *bins,int bin_count);
void pso_histogram(Pso *p,SDL_Rect r,const float *samples,int count,float lo,float hi,int bin_count,SDL_Color color);
void pso_gauge(Pso *p, SDL_Rect r, float fraction, SDL_Color color);
void pso_vu_meter(Pso *p, SDL_Rect r, float fraction);
/* Modal helpers must be drawn instead of the host's interactive background. */
bool pso_message(Pso *p, SDL_Rect r, const char *title, const char *message);
int pso_progress_dialog(Pso *p, SDL_Rect r, const char *title, float progress, bool cancellable);
/* Foreground helpers: caller owns draft state, commits only on result 1. */
int pso_text_dialog(Pso *p,SDL_Rect r,const char *title,PsoTextEntry *entry,PsoTextBuffer *draft);
int pso_color_dialog(Pso *p,SDL_Rect r,SDL_Color *draft,PsoTextEntry *hex_entry,PsoTextBuffer *hex,bool hsv);
/* Returns selected zero-based item, -1 while open, -2 on cancel. */
int pso_context_menu(Pso *p,SDL_Rect r,const char *const *items,int count);
/* Case- and Latin-accent-insensitive UTF-8 substring matching. Returns the
 * number of indices written, in original order (up to capacity). */
int pso_filter_indices(const char *const *items,int count,const char *query,int *indices,int capacity);
#define PSO_FILTER_CAPACITY 4096
/* Initialize once at a stable address; buffer points into caller-owned storage.
 * Do not copy initialized state by value. Selection is an ORIGINAL item index. */
typedef struct {
    char query[128]; PsoTextBuffer buffer; PsoTextEntry entry;
    PsoVirtualKeyboardSession keyboard; PsoList list; int highlighted; bool initialized;
} PsoFilteredList;
void pso_filtered_list_init(PsoFilteredList *state);
bool pso_filtered_list_event(PsoFilteredList *state,const SDL_Event *event);
/* Returns true only on activation; does not change committed selection while filtering.
 * Up/down changes widget focus, left/right changes list highlight, OK commits. */
bool pso_filtered_list(Pso *p,SDL_Rect r,const char *const *items,int count,PsoFilteredList *state,int *selected);
bool pso_filtered_icon_list(Pso *p,SDL_Rect r,const char *const *items,
                            SDL_Texture *const *images,int count,
                            PsoFilteredList *state,int *selected);
typedef struct { PsoFilteredList filter; PsoModal modal; SDL_Texture *const *images; bool open; } PsoSearchCombo;
void pso_search_combo_init(PsoSearchCombo *state);
/* Draw trigger during ordinary UI. If open at frame start, call pso_modal_begin
 * before background widgets, pso_modal_foreground before popup, then
 * pso_search_combo_popup and pso_modal_end (close when result != 0). */
bool pso_search_combo_button(Pso *p,SDL_Rect r,const char *label,const char *const *items,int count,PsoSearchCombo *state,int selected);
bool pso_search_combo_icon_button(Pso *p,SDL_Rect r,const char *label,
                                  const char *const *items,SDL_Texture *const *images,
                                  int count,PsoSearchCombo *state,int selected);
/* Returns 1 on commit, -1 on cancel, 0 while open. */
int pso_search_combo_popup(Pso *p,SDL_Rect r,const char *const *items,int count,PsoSearchCombo *state,int *selected);
/* Optional image variant of pso_choice.  Images are caller-owned and may be NULL. */
bool pso_choice_icons(Pso *p,SDL_Rect r,const char *label,const char *const *items,
                      SDL_Texture *const *images,int count,int *selected);

/* Toast strings are copied; caller owns queue. */
#define PSO_TOAST_CAPACITY 4
typedef struct { char text[PSO_TOAST_CAPACITY][160]; double until[PSO_TOAST_CAPACITY]; int count; } PsoToastQueue;
void pso_toast_push(PsoToastQueue *q, const char *text, double now, double duration);
void pso_toasts(Pso *p, SDL_Rect r, PsoToastQueue *q, double now);
/* POSIX directory browser; no file mutations. Explicit refresh on navigation. */
#define PSO_FILE_CAPACITY 256
#define PSO_PATH_CAPACITY 1024
typedef struct { char name[256]; bool directory; } PsoFileItem;
typedef struct { char path[PSO_PATH_CAPACITY], result[PSO_PATH_CAPACITY]; PsoFileItem items[PSO_FILE_CAPACITY]; int count; PsoList list; bool directories_only, truncated; } PsoFileBrowser;
bool pso_file_browser_open(PsoFileBrowser *b, const char *path, bool directories_only);
/* Returns 1 on selection, -1 on cancel, 0 otherwise. */
int pso_file_browser(Pso *p, SDL_Rect r, PsoFileBrowser *b);
#ifdef __cplusplus
}
#endif
#endif
