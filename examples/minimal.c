#include <psomenu.h>
#include <SDL_ttf.h>

/* A complete, deliberately small SDL host.  It is also built and exercised by
 * Meson so public-header and link-time integration stay covered. */
int main(void){
    if(SDL_Init(SDL_INIT_VIDEO)!=0||TTF_Init()!=0)return 1;
    SDL_Window *window=SDL_CreateWindow("PSO Menu",0,0,320,180,SDL_WINDOW_HIDDEN);
    SDL_Renderer *renderer=window?SDL_CreateRenderer(window,-1,SDL_RENDERER_SOFTWARE):NULL;
    const char *font=SDL_getenv("PSO_FONT");
    Pso *ui=renderer&&font?pso_create(renderer,font,16):NULL;
    int level=50;
    if(!ui){SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);TTF_Quit();SDL_Quit();return 1;}
    SDL_SetRenderDrawColor(renderer,5,14,23,255);SDL_RenderClear(renderer);
    pso_begin(ui,0.0);
    pso_panel(ui,(SDL_Rect){8,8,304,164},"MINIMAL HOST");
    pso_slider(ui,(SDL_Rect){20,56,280,32},"Level",&level,0,100);
    pso_button(ui,(SDL_Rect){20,108,140,32},"Apply");
    pso_end(ui);
    pso_destroy(ui);SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);
    TTF_Quit();SDL_Quit();return 0;
}
