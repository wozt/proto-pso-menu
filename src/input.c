#include "pso_input.h"
#include <stdio.h>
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
    if (out) *out=(PsoInputBindings){.up=SDLK_UP,.down=SDLK_DOWN,.left=SDLK_LEFT,.right=SDLK_RIGHT,.accept=SDLK_RETURN,.back=SDLK_ESCAPE,.controller={SDL_CONTROLLER_BUTTON_DPAD_UP,SDL_CONTROLLER_BUTTON_DPAD_DOWN,SDL_CONTROLLER_BUTTON_DPAD_LEFT,SDL_CONTROLLER_BUTTON_DPAD_RIGHT,SDL_CONTROLLER_BUTTON_A,SDL_CONTROLLER_BUTTON_B},.repeat_delay_ms=350,.repeat_interval_ms=80,.axis_threshold=12000};
}
static bool controller_bindings_valid(const PsoInputBindings *b){
 if(!b)return false;
 for(int i=0;i<6;i++){if(b->controller[i]>=SDL_CONTROLLER_BUTTON_MAX)return false;for(int j=i+1;j<6;j++)if(b->controller[i]==b->controller[j])return false;}
 return true;
}
static bool bindings_valid(const PsoInputBindings *b){
    if(!b||b->up==SDLK_UNKNOWN||b->down==SDLK_UNKNOWN||b->left==SDLK_UNKNOWN||b->right==SDLK_UNKNOWN||b->accept==SDLK_UNKNOWN||b->back==SDLK_UNKNOWN)return false;
    SDL_Keycode keys[]={b->up,b->down,b->left,b->right,b->accept,b->back};
    for(size_t i=0;i<sizeof keys/sizeof keys[0];i++)for(size_t j=i+1;j<sizeof keys/sizeof keys[0];j++)if(keys[i]==keys[j])return false;
    return controller_bindings_valid(b)&&b->repeat_delay_ms>0&&b->repeat_interval_ms>0&&b->axis_threshold>0;
}
bool pso_input_bindings_load(const char *path,PsoInputBindings *out){
    if(!path||!out)return false;
    FILE *f=fopen(path,"r");
    if(!f)return false;
    char header[32]={0};PsoInputBindings b={0};
    bool v1=fgets(header,sizeof header,f)&&!strcmp(header,"PSO_INPUT_BINDINGS_V1\n");
    bool v2=!v1&&!strcmp(header,"PSO_INPUT_BINDINGS_V2\n");
    bool ok=(v1||v2)&&fscanf(f,"%d %d %d %d %d %d %u %u %hd",&b.up,&b.down,&b.left,&b.right,&b.accept,&b.back,&b.repeat_delay_ms,&b.repeat_interval_ms,&b.axis_threshold)==9;
    if(ok&&v1){PsoInputBindings defaults; pso_input_defaults(&defaults);memcpy(b.controller,defaults.controller,sizeof b.controller);}
    if(ok&&v2)ok=fscanf(f," %hhu %hhu %hhu %hhu %hhu %hhu",&b.controller[0],&b.controller[1],&b.controller[2],&b.controller[3],&b.controller[4],&b.controller[5])==6;
    ok=ok&&fgetc(f)=='\n'&&fgetc(f)==EOF&&bindings_valid(&b);
    if(fclose(f)!=0)ok=false;
    if(ok)*out=b;
    return ok;
}
bool pso_input_bindings_save(const char *path,const PsoInputBindings *b){
    if(!path||!bindings_valid(b)||strlen(path)>4088)return false;
    char tmp[4096];snprintf(tmp,sizeof tmp,"%s.tmp",path);FILE *f=fopen(tmp,"w");
    if(!f)return false;
    bool ok=fprintf(f,"PSO_INPUT_BINDINGS_V2\n%d %d %d %d %d %d %u %u %hd %u %u %u %u %u %u\n",b->up,b->down,b->left,b->right,b->accept,b->back,b->repeat_delay_ms,b->repeat_interval_ms,b->axis_threshold,b->controller[0],b->controller[1],b->controller[2],b->controller[3],b->controller[4],b->controller[5])>0;
    if(fclose(f)!=0)ok=false;
    if(ok&&rename(tmp,path)==0)return true;
    remove(tmp);
    return false;
}
void pso_input_init(PsoInput *input, const PsoInputBindings *bindings) {
    if (!input) return;
    memset(input,0,sizeof *input);
    if (bindings) {input->bindings=*bindings;if(!controller_bindings_valid(&input->bindings)){PsoInputBindings defaults;pso_input_defaults(&defaults);memcpy(input->bindings.controller,defaults.controller,sizeof defaults.controller);}} else pso_input_defaults(&input->bindings);
}
static int controller_action(const PsoInputBindings *bindings,Uint8 button) {
    if(!bindings)return -1;
    for(int action=0;action<6;action++)if(bindings->controller[action]==button)return action;
    return -1;
}
static void set_held(PsoInput *input,Uint32 *source,int action,bool down)
{
    if(action<0)return;
    Uint32 bit=1u<<action;
    if(down)*source|=bit;else *source&=~bit;
    input->held=input->keyboard_held|input->controller_button_held|input->controller_axis_held;
    if(!down)input->next_repeat[action]=0;
}
static void controller_axis(PsoInput *input,const SDL_ControllerAxisEvent *axis)
{
    int negative=-1,positive=-1;
    if(axis->axis==SDL_CONTROLLER_AXIS_LEFTX){negative=PSO_LEFT;positive=PSO_RIGHT;}
    if(axis->axis==SDL_CONTROLLER_AXIS_LEFTY){negative=PSO_UP;positive=PSO_DOWN;}
    if(negative<0)return;
    Sint16 threshold=input->bindings.axis_threshold;
    if(threshold<1)threshold=12000;
    set_held(input,&input->controller_axis_held,negative,axis->value<=-threshold);
    set_held(input,&input->controller_axis_held,positive,axis->value>=threshold);
}
PsoInputEvent pso_input_handle_event(PsoInput *input, const SDL_Event *e, int x, int y) {
    if(!input||!e) return false;
    int action=-1; bool down=false;
    if(e->type==SDL_KEYDOWN||e->type==SDL_KEYUP) { action=action_for_key(&input->bindings,e->key.keysym.sym); down=e->type==SDL_KEYDOWN;if(action>=0)set_held(input,&input->keyboard_held,action,down); }
    else if(e->type==SDL_CONTROLLERBUTTONDOWN||e->type==SDL_CONTROLLERBUTTONUP) { action=controller_action(&input->bindings,e->cbutton.button); down=e->type==SDL_CONTROLLERBUTTONDOWN;if(action>=0)set_held(input,&input->controller_button_held,action,down); }
    else if(e->type==SDL_CONTROLLERAXISMOTION){controller_axis(input,&e->caxis);return PSO_INPUT_HANDLED;}
    else if(e->type==SDL_CONTROLLERDEVICEADDED)return PSO_INPUT_CONTROLLER_ADDED;
    else if(e->type==SDL_CONTROLLERDEVICEREMOVED){input->controller_button_held=0;input->controller_axis_held=0;input->held=input->keyboard_held;return PSO_INPUT_CONTROLLER_REMOVED;}
    else if(e->type==SDL_MOUSEMOTION||e->type==SDL_FINGERMOTION) { input->pointer_x=x;input->pointer_y=y;input->pointer_valid=true; }
    else if((e->type==SDL_MOUSEBUTTONDOWN||e->type==SDL_MOUSEBUTTONUP)&&e->button.button!=SDL_BUTTON_LEFT)return PSO_INPUT_IGNORED;
    else if(e->type==SDL_MOUSEBUTTONDOWN||e->type==SDL_FINGERDOWN) {
        input->pointer_x=x;input->pointer_y=y;input->pointer_valid=true;
        input->pointer_click=true;input->pointer_down=true;
    }
    else if(e->type==SDL_MOUSEBUTTONUP||e->type==SDL_FINGERUP) {
        input->pointer_x=x;input->pointer_y=y;input->pointer_valid=true;
        input->pointer_down=false;return PSO_INPUT_HANDLED;
    }
    else if(e->type==SDL_WINDOWEVENT&&e->window.event==SDL_WINDOWEVENT_FOCUS_LOST) {
        input->pointer_down=false;input->pointer_click=false;
        input->pointer_x=input->pointer_y=-1;input->pointer_valid=true;
        return PSO_INPUT_HANDLED;
    }
    else if(e->type==SDL_MOUSEWHEEL) { int d=e->wheel.y; input->wheel += e->wheel.direction==SDL_MOUSEWHEEL_FLIPPED?-d:d; }
    else return PSO_INPUT_IGNORED;
    return action>=0||e->type==SDL_MOUSEMOTION||e->type==SDL_MOUSEBUTTONDOWN||e->type==SDL_MOUSEWHEEL||e->type==SDL_FINGERMOTION||e->type==SDL_FINGERDOWN?PSO_INPUT_HANDLED:PSO_INPUT_IGNORED;
}
bool pso_input_event(PsoInput *input,const SDL_Event *event,int x,int y)
{
    return pso_input_handle_event(input,event,x,y)!=PSO_INPUT_IGNORED;
}
void pso_input_apply(PsoInput *input, Pso *ui, Uint32 now) {
    if(!input||!ui)return;
    for(int a=0;a<6;++a) if(input->held&(1u<<a)) { if(!input->next_repeat[a] || (Sint32)(now-input->next_repeat[a])>=0) { PsoInputSource source=(input->controller_button_held|input->controller_axis_held)&(1u<<a)?PSO_SOURCE_CONTROLLER:PSO_SOURCE_KEYBOARD;pso_action_from(ui,(PsoAction)a,source); input->next_repeat[a]=now+(input->next_repeat[a]?input->bindings.repeat_interval_ms:input->bindings.repeat_delay_ms); } }
    if(input->pointer_valid) {
        pso_pointer_button(ui,input->pointer_x,input->pointer_y,input->pointer_down);
        /* Preserve a press and release delivered within the same frame. */
        if(input->pointer_click)pso_pointer(ui,input->pointer_x,input->pointer_y,true);
    }
    if(input->wheel) pso_wheel(ui,input->pointer_x,input->pointer_y,input->wheel);
    input->pointer_click=false; input->wheel=0;
}

static SDL_Keycode *binding_slot(PsoInputBindings *b,PsoAction a){
 switch(a){case PSO_UP:return &b->up;case PSO_DOWN:return &b->down;case PSO_LEFT:return &b->left;case PSO_RIGHT:return &b->right;case PSO_OK:return &b->accept;case PSO_BACK:return &b->back;default:return NULL;}
}
SDL_Keycode pso_input_binding(const PsoInputBindings *b,PsoAction a){if(!b)return SDLK_UNKNOWN;PsoInputBindings copy=*b;SDL_Keycode *slot=binding_slot(&copy,a);return slot?*slot:SDLK_UNKNOWN;}
SDL_GameControllerButton pso_input_controller_binding(const PsoInputBindings *b,PsoAction a){return !b||a<PSO_UP||a>PSO_BACK?SDL_CONTROLLER_BUTTON_INVALID:(SDL_GameControllerButton)b->controller[a];}
bool pso_input_rebind(PsoInput *input,PsoAction action,SDL_Keycode key){
 if(!input||key==SDLK_UNKNOWN)return false;
 PsoInputBindings b=input->bindings;SDL_Keycode *slot=binding_slot(&b,action);if(!slot)return false;
 int old=action_for_key(&b,key);if(old>=0&&old!=(int)action)return false;*slot=key;pso_input_init(input,&b);return true;
}
bool pso_input_rebind_controller(PsoInput *input,PsoAction action,SDL_GameControllerButton button){
 if(!input||action<PSO_UP||action>PSO_BACK||button<0||button>=SDL_CONTROLLER_BUTTON_MAX)return false;
 PsoInputBindings b=input->bindings;for(int i=0;i<6;i++)if(i!=(int)action&&b.controller[i]==button)return false;b.controller[action]=(Uint8)button;pso_input_init(input,&b);return true;
}
