#ifndef PSO_INPUT_H
#define PSO_INPUT_H

#include <SDL.h>
#include <stdbool.h>
#include "psomenu.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    SDL_Keycode up, down, left, right, accept, back;
    Uint32 repeat_delay_ms, repeat_interval_ms;
} PsoInputBindings;

typedef struct {
    PsoInputBindings bindings;
    Uint32 held, next_repeat[6];
    int pointer_x, pointer_y, wheel;
    bool pointer_valid, pointer_click;
} PsoInput;

void pso_input_defaults(PsoInputBindings *out);
void pso_input_init(PsoInput *input, const PsoInputBindings *bindings);
/* Call once for every SDL event. Coordinates must already be in UI logical
 * space when a custom window-to-logical conversion is required. */
bool pso_input_event(PsoInput *input, const SDL_Event *event, int logical_x, int logical_y);
/* Delivers edge/repeat actions and pointer/wheel state to a UI context. */
void pso_input_apply(PsoInput *input, Pso *ui, Uint32 now_ms);

#ifdef __cplusplus
}
#endif
#endif
