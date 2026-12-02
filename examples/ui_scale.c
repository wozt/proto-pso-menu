#include <psomenu.h>
#include <SDL_ttf.h>

/* A host may change the scale between frames; no renderer/window recreation is
 * needed. Pointer events remain in the host's ordinary logical coordinates. */
int main(void)
{
    if(SDL_Init(SDL_INIT_VIDEO)!=0||TTF_Init()!=0)return 1;
    SDL_Window *window=SDL_CreateWindow("PSO UI scale",0,0,640,360,SDL_WINDOW_HIDDEN);
    SDL_Renderer *renderer=window?SDL_CreateRenderer(window,-1,SDL_RENDERER_SOFTWARE):NULL;
    const char *font=SDL_getenv("PSO_FONT");
    Pso *ui=renderer&&font?pso_create(renderer,font,18):NULL;
    if(!ui){SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);TTF_Quit();SDL_Quit();return 1;}
    SDL_SetRenderDrawColor(renderer,5,14,23,255);SDL_RenderClear(renderer);
    pso_set_ui_scale(ui,1.5f);
    pso_begin(ui,0.0);
    pso_panel(ui,(SDL_Rect){160,90,320,180},"SCALED HOST UI");
    pso_button(ui,(SDL_Rect){190,160,260,44},"Apply");
    pso_end(ui);
    pso_destroy(ui);SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);
    TTF_Quit();SDL_Quit();return 0;
}
