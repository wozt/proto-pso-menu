#include "pso_input.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void){
    PsoInput input;pso_input_init(&input,NULL);
    SDL_Event e;memset(&e,0,sizeof e);e.type=SDL_KEYDOWN;e.key.keysym.sym=SDLK_UP;
    assert(pso_input_event(&input,&e,0,0));assert(input.held&(1u<<PSO_UP));
    e.type=SDL_KEYUP;assert(pso_input_event(&input,&e,0,0));assert(!(input.held&(1u<<PSO_UP)));
    e.type=SDL_CONTROLLERAXISMOTION;e.caxis.axis=SDL_CONTROLLER_AXIS_LEFTX;e.caxis.value=-16000;
    assert(pso_input_handle_event(&input,&e,0,0)==PSO_INPUT_HANDLED);assert(input.held&(1u<<PSO_LEFT));
    e.caxis.value=0;pso_input_event(&input,&e,0,0);assert(!(input.held&(1u<<PSO_LEFT)));
    e.type=SDL_CONTROLLERDEVICEADDED;assert(pso_input_handle_event(&input,&e,0,0)==PSO_INPUT_CONTROLLER_ADDED);
    e.type=SDL_MOUSEWHEEL;e.wheel.y=2;assert(pso_input_event(&input,&e,10,20));assert(input.wheel==2);
    e.type=SDL_MOUSEBUTTONDOWN;e.button.button=SDL_BUTTON_LEFT;assert(pso_input_event(&input,&e,10,20));assert(input.pointer_click&&input.pointer_valid);
    assert(!pso_input_rebind(&input,PSO_UP,SDLK_DOWN));assert(pso_input_rebind(&input,PSO_UP,SDLK_w));
    assert(pso_input_binding(&input.bindings,PSO_UP)==SDLK_w);assert(!input.held);
    assert(pso_input_bindings_save("input-bindings-test.conf",&input.bindings));
    PsoInputBindings restored={0};assert(pso_input_bindings_load("input-bindings-test.conf",&restored));
    assert(!memcmp(&input.bindings,&restored,sizeof restored));assert(remove("input-bindings-test.conf")==0);
    FILE *legacy=fopen("input-bindings-test.conf","w");assert(legacy);
    assert(fprintf(legacy,"PSO_INPUT_BINDINGS_V1\n%d %d %d %d %d %d %u %u %hd\n",input.bindings.up,input.bindings.down,input.bindings.left,input.bindings.right,input.bindings.accept,input.bindings.back,input.bindings.repeat_delay_ms,input.bindings.repeat_interval_ms,input.bindings.axis_threshold)>0);assert(fclose(legacy)==0);
    assert(pso_input_bindings_load("input-bindings-test.conf",&restored));assert(restored.controller[PSO_OK]==SDL_CONTROLLER_BUTTON_A);assert(remove("input-bindings-test.conf")==0);
    assert(pso_input_rebind_controller(&input,PSO_OK,SDL_CONTROLLER_BUTTON_X));
    assert(pso_input_controller_binding(&input.bindings,PSO_OK)==SDL_CONTROLLER_BUTTON_X);
    SDL_Event controller={0};controller.type=SDL_CONTROLLERBUTTONDOWN;controller.cbutton.button=SDL_CONTROLLER_BUTTON_X;
    assert(pso_input_handle_event(&input,&controller,0,0)==PSO_INPUT_HANDLED);assert(input.controller_button_held&(1u<<PSO_OK));
    e.type=SDL_MOUSEBUTTONDOWN;e.button.button=SDL_BUTTON_RIGHT;assert(!pso_input_event(&input,&e,10,20));assert(!input.pointer_click);
    return 0;
}
