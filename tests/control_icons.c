#include "pso_control_icons.h"
#include <assert.h>
int main(void){
 assert(SDL_Init(SDL_INIT_VIDEO)==0);SDL_Surface *s=SDL_CreateRGBSurfaceWithFormat(0,64,64,32,SDL_PIXELFORMAT_RGBA32);assert(s);
 SDL_Renderer *r=SDL_CreateSoftwareRenderer(s);assert(r);PsoControlIcons *b=pso_control_icons_create(r,"/nonexistent/pso-control-icons");assert(b);
 PsoInputBindings bindings;pso_input_defaults(&bindings);bindings.accept=SDLK_F7;
 PsoControlHint h=pso_control_action(b,&bindings,PSO_OK,false,"Select");assert(h.key&&SDL_strcmp(h.key,SDL_GetKeyName(SDLK_F7))==0&&!h.icon);
 h=pso_control_named(b,"../bad","fallback","Action");assert(!h.icon&&SDL_strcmp(h.key,"fallback")==0);
 pso_control_icons_destroy(b);SDL_DestroyRenderer(r);SDL_FreeSurface(s);SDL_Quit();return 0;
}
