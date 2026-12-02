#include "psomenu.h"
#include <assert.h>
#include <math.h>

int main(void)
{
    assert(SDL_Init(SDL_INIT_VIDEO)==0);
    SDL_Window *window=SDL_CreateWindow("scale",0,0,1920,1080,SDL_WINDOW_HIDDEN);
    assert(window);
    SDL_Renderer *renderer=SDL_CreateRenderer(window,-1,SDL_RENDERER_SOFTWARE);
    assert(renderer);
    assert(SDL_RenderSetLogicalSize(renderer,1920,1080)==0);
    Pso *ui=pso_create(renderer,"/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",24);
    assert(ui&&pso_get_ui_scale(ui)==1.f);
    pso_set_ui_scale(ui,.1f);assert(pso_get_ui_scale(ui)==.5f);
    pso_set_ui_scale(ui,3.f);assert(pso_get_ui_scale(ui)==2.f);
    pso_set_ui_scale(ui,NAN);assert(pso_get_ui_scale(ui)==1.f);
    pso_set_ui_scale(ui,INFINITY);assert(pso_get_ui_scale(ui)==1.f);

    /* A physical pointer on the 200% centered control maps back to the
     * caller's original logical bounds before hit testing. */
    pso_set_ui_scale(ui,2.f);
    pso_pointer(ui,900,500,true);
    pso_begin(ui,0);
    assert(pso_button(ui,(SDL_Rect){900,500,100,50},"Scale hit target"));
    pso_end(ui);

    /* Navigation remains in caller coordinates across a live scale change. */
    pso_set_ui_scale(ui,.5f);
    pso_action(ui,PSO_OK);pso_begin(ui,1);
    assert(pso_button(ui,(SDL_Rect){900,500,100,50},"Scale hit target"));
    pso_end(ui);
    pso_destroy(ui);SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);SDL_Quit();
    return 0;
}
