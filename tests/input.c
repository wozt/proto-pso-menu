#include "pso_input.h"
#include <assert.h>
#include <string.h>
int main(void){
    PsoInput input;pso_input_init(&input,NULL);
    SDL_Event e;memset(&e,0,sizeof e);e.type=SDL_KEYDOWN;e.key.keysym.sym=SDLK_UP;
    assert(pso_input_event(&input,&e,0,0));assert(input.held&(1u<<PSO_UP));
    e.type=SDL_KEYUP;assert(pso_input_event(&input,&e,0,0));assert(!(input.held&(1u<<PSO_UP)));
    e.type=SDL_MOUSEWHEEL;e.wheel.y=2;assert(pso_input_event(&input,&e,10,20));assert(input.wheel==2);
    e.type=SDL_MOUSEBUTTONDOWN;e.button.button=SDL_BUTTON_LEFT;assert(pso_input_event(&input,&e,10,20));assert(input.pointer_click&&input.pointer_valid);
    return 0;
}
