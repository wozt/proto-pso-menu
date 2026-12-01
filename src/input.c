#include "pso_input.h"
#include <string.h>

static int action_for_key(const PsoInputBindings *b, SDL_Keycode key) {
    if (key==b->up) return PSO_UP;
    if(key==b->down) return PSO_DOWN;
    if (key==b->left) return PSO_LEFT;
    if(key==b->right) return PSO_RIGHT;
    if (key==b->accept) return PSO_OK;
    if(key==b->back) return PSO_BACK;
    return -1;
}
void pso_input_defaults(PsoInputBindings *out) {
    if (out) *out=(PsoInputBindings){SDLK_UP,SDLK_DOWN,SDLK_LEFT,SDLK_RIGHT,SDLK_RETURN,SDLK_ESCAPE,350,80};
}
void pso_input_init(PsoInput *input, const PsoInputBindings *bindings) {
    if (!input) return;
    memset(input,0,sizeof *input);
    if (bindings) input->bindings=*bindings; else pso_input_defaults(&input->bindings);
}
static int controller_action(Uint8 button) {
    switch(button) { case SDL_CONTROLLER_BUTTON_DPAD_UP:return PSO_UP; case SDL_CONTROLLER_BUTTON_DPAD_DOWN:return PSO_DOWN; case SDL_CONTROLLER_BUTTON_DPAD_LEFT:return PSO_LEFT; case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:return PSO_RIGHT; case SDL_CONTROLLER_BUTTON_A:return PSO_OK; case SDL_CONTROLLER_BUTTON_B:return PSO_BACK; default:return -1; }
}
bool pso_input_event(PsoInput *input, const SDL_Event *e, int x, int y) {
    if(!input||!e) return false;
    int action=-1; bool down=false, handled=true;
    if(e->type==SDL_KEYDOWN||e->type==SDL_KEYUP) { action=action_for_key(&input->bindings,e->key.keysym.sym); down=e->type==SDL_KEYDOWN; }
    else if(e->type==SDL_CONTROLLERBUTTONDOWN||e->type==SDL_CONTROLLERBUTTONUP) { action=controller_action(e->cbutton.button); down=e->type==SDL_CONTROLLERBUTTONDOWN; }
    else if(e->type==SDL_MOUSEMOTION||e->type==SDL_FINGERMOTION) { input->pointer_x=x;input->pointer_y=y;input->pointer_valid=true; }
    else if(e->type==SDL_MOUSEBUTTONDOWN||e->type==SDL_FINGERDOWN) { input->pointer_x=x;input->pointer_y=y;input->pointer_valid=true;input->pointer_click=true; }
    else if(e->type==SDL_MOUSEWHEEL) { int d=e->wheel.y; input->wheel += e->wheel.direction==SDL_MOUSEWHEEL_FLIPPED?-d:d; }
    else handled=false;
    if(action>=0) { Uint32 bit=1u<<action; if(down) input->held|=bit; else input->held&=~bit; }
    return handled && (action>=0 || e->type==SDL_MOUSEMOTION || e->type==SDL_MOUSEBUTTONDOWN || e->type==SDL_MOUSEWHEEL || e->type==SDL_FINGERMOTION || e->type==SDL_FINGERDOWN);
}
void pso_input_apply(PsoInput *input, Pso *ui, Uint32 now) {
    if(!input||!ui)return;
    for(int a=0;a<6;++a) if(input->held&(1u<<a)) { if(!input->next_repeat[a] || (Sint32)(now-input->next_repeat[a])>=0) { pso_action(ui,(PsoAction)a); input->next_repeat[a]=now+(input->next_repeat[a]?input->bindings.repeat_interval_ms:input->bindings.repeat_delay_ms); } }
    if(input->pointer_valid) pso_pointer(ui,input->pointer_x,input->pointer_y,input->pointer_click);
    if(input->wheel) pso_wheel(ui,input->pointer_x,input->pointer_y,input->wheel);
    input->pointer_click=false; input->wheel=0;
}
