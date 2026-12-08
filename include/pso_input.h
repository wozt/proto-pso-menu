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
    Uint8 controller[6];
    Uint32 repeat_delay_ms, repeat_interval_ms;
    Sint16 axis_threshold;
} PsoInputBindings;

typedef enum {
    PSO_INPUT_IGNORED,
    PSO_INPUT_HANDLED,
    PSO_INPUT_CONTROLLER_ADDED,
    PSO_INPUT_CONTROLLER_REMOVED
} PsoInputEvent;

typedef struct {
    PsoInputBindings bindings;
    Uint32 held, keyboard_held, controller_button_held, controller_axis_held, next_repeat[6];
    int pointer_x, pointer_y, wheel;
    bool pointer_valid, pointer_click, pointer_down;
} PsoInput;

void pso_input_defaults(PsoInputBindings *out);
/* Validated, atomic persistence for keyboard/remote-style and controller
 * bindings. V1 keyboard-only files load with standard controller defaults. */
bool pso_input_bindings_load(const char *path,PsoInputBindings *out);
bool pso_input_bindings_save(const char *path,const PsoInputBindings *bindings);
SDL_Keycode pso_input_binding(const PsoInputBindings *bindings,PsoAction action);
SDL_GameControllerButton pso_input_controller_binding(const PsoInputBindings *bindings,PsoAction action);
/* Reject duplicate/unknown keys; clears held state on successful remap. */
bool pso_input_rebind(PsoInput *input,PsoAction action,SDL_Keycode key);
bool pso_input_rebind_controller(PsoInput *input,PsoAction action,SDL_GameControllerButton button);
void pso_input_init(PsoInput *input, const PsoInputBindings *bindings);
/* Like pso_input_event, but retains controller hotplug information for hosts
 * that own SDL_GameController open/close operations. */
PsoInputEvent pso_input_handle_event(PsoInput *input, const SDL_Event *event,
                                     int logical_x, int logical_y);
/* Call once for every SDL event. Coordinates must already be in UI logical
 * space when a custom window-to-logical conversion is required. */
bool pso_input_event(PsoInput *input, const SDL_Event *event, int logical_x, int logical_y);
/* Delivers edge/repeat actions and pointer/wheel state to a UI context. */
void pso_input_apply(PsoInput *input, Pso *ui, Uint32 now_ms);

#ifdef __cplusplus
}
#endif
#endif
