#include "../demo/menu.h"
#include <assert.h>
int main(void){
    assert(SDL_Init(SDL_INIT_VIDEO)==0);
    SDL_Surface *surface=SDL_CreateRGBSurfaceWithFormat(0,1920,1080,32,SDL_PIXELFORMAT_RGBA32);assert(surface);
    SDL_Renderer *renderer=SDL_CreateSoftwareRenderer(surface);assert(renderer);
    assert(SDL_RenderSetLogicalSize(renderer,1920,1080)==0);
    Pso *ui=pso_create(renderer,"/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",36);assert(ui);
    DemoMenu menu;demo_menu_init(&menu,false);
    assert(demo_menu_static_frame(&menu));
    demo_menu_smoke_page(&menu,ui,2); /* Appearance is state-driven. */
    assert(demo_menu_static_frame(&menu));
    demo_menu_smoke_page(&menu,ui,demo_menu_smoke_count()-1);
    assert(!demo_menu_static_frame(&menu));
    demo_menu_draw(&menu,ui,NULL,0);assert(menu.terminal_open&&menu.terminal);
    assert(!pso_terminal_running(menu.terminal));
    SDL_setenv("SHELL","/bin/sh",1);
    pso_pointer(ui,1500,250,true);demo_menu_draw(&menu,ui,NULL,0.1);
    assert(pso_terminal_running(menu.terminal));
    pso_pointer(ui,1500,310,true);demo_menu_draw(&menu,ui,NULL,0.2);
    assert(menu.terminal_session.active);
    pso_action(ui,PSO_BACK);demo_menu_draw(&menu,ui,NULL,0.3);
    assert(menu.terminal_open&&!menu.terminal_session.active);
    SDL_Event event={0};event.type=SDL_KEYDOWN;event.key.keysym.sym=SDLK_F4;
    assert(demo_menu_text_event(&menu,&event));demo_menu_draw(&menu,ui,NULL,0.4);
    assert(!menu.terminal_open&&!pso_terminal_running(menu.terminal));
    demo_menu_shutdown(&menu);pso_destroy(ui);SDL_DestroyRenderer(renderer);SDL_FreeSurface(surface);SDL_Quit();return 0;
}
