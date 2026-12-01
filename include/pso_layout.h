#ifndef PSO_LAYOUT_H
#define PSO_LAYOUT_H

#include <SDL.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum { PSO_LAYOUT_VBOX, PSO_LAYOUT_HBOX, PSO_LAYOUT_GRID, PSO_LAYOUT_OVERLAY } PsoLayoutKind;
typedef enum { PSO_ALIGN_START, PSO_ALIGN_CENTER, PSO_ALIGN_END, PSO_ALIGN_STRETCH } PsoAlign;
typedef struct { int left, top, right, bottom; } PsoInsets;
typedef struct {
    SDL_Rect bounds;
    PsoInsets padding;
    int spacing, columns;
    PsoLayoutKind kind;
    PsoAlign horizontal, vertical;
} PsoBoxLayout;
typedef struct {
    SDL_Point minimum, preferred, maximum;
    int grow;
} PsoSizeConstraint;

/* Geometry/state for a scroll view. Rendering and clipping stay host-owned so
 * this type is safe to use with SDL, GLES, or another renderer. */
typedef struct { int offset, content_extent, viewport_extent; } PsoScroll;
typedef struct {
    PsoScroll scroll;
    SDL_Rect viewport, content, bar, old_clip, old_input_clip;
    SDL_bool had_clip;
    bool had_input_clip, active, dragging;
    bool follow_focus; int first_widget, last_widget, previous_offset;
} PsoScrollView;

/* Calculates an equal-sized child rectangle from its index. */
bool pso_box_child(const PsoBoxLayout *layout, int index, int count,
                   int weight, int grow_weight, SDL_Point preferred, SDL_Rect *out);
/* Weighted V/H helper. `weights` has `count` non-negative entries. */
bool pso_box_child_weighted(const PsoBoxLayout *layout, int index, int count,
                            const int *weights, SDL_Point preferred, SDL_Rect *out);
/* V/H allocation honoring each child's minimum, preferred and maximum size.
 * Extra space first satisfies preferred dimensions, then grow weights. */
bool pso_box_child_constrained(const PsoBoxLayout *layout, int index, int count,
                               const PsoSizeConstraint *constraints, SDL_Rect *out);
SDL_Rect pso_rect_inset(SDL_Rect rect, PsoInsets insets);
void pso_scroll_init(PsoScroll *scroll, int content_extent);
void pso_scroll_viewport(PsoScroll *scroll, int viewport_extent);
int pso_scroll_maximum(const PsoScroll *scroll);
void pso_scroll_by(PsoScroll *scroll, int amount);
/* Bring a content-relative vertical interval into view. */
void pso_scroll_reveal(PsoScroll *scroll,int start,int extent);
/* Responsive column count given available width, minimum cell and gap. */
int pso_responsive_columns(int width,int minimum,int gap,int maximum);
SDL_Rect pso_scroll_content_rect(SDL_Rect viewport, const PsoScroll *scroll, bool horizontal);

#ifdef __cplusplus
}
#endif
#endif
