#ifndef PSO_CONTROL_ICONS_H
#define PSO_CONTROL_ICONS_H
#include "pso_input.h"
#include "pso_image.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Renderer-owned assets; destroy the bank before the renderer. Missing images
 * fall back to the real binding name, including when PNG support is disabled. */
typedef struct PsoControlIcons PsoControlIcons;
PsoControlIcons *pso_control_icons_create(SDL_Renderer *renderer,const char *directory);
void pso_control_icons_destroy(PsoControlIcons *bank);
PsoControlHint pso_control_key(PsoControlIcons *bank,SDL_Keycode key,const char *description);
PsoControlHint pso_control_button(PsoControlIcons *bank,SDL_GameControllerButton button,const char *description);
PsoControlHint pso_control_action(PsoControlIcons *bank,const PsoInputBindings *bindings,PsoAction action,bool controller,const char *description);
/* Named icons for mouse and future remote controls. Names are simple stems. */
PsoControlHint pso_control_named(PsoControlIcons *bank,const char *stem,const char *fallback,const char *description);
#ifdef __cplusplus
}
#endif
#endif
