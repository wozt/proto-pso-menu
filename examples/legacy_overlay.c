#include <psomenu.h>
#include <SDL_ttf.h>

/* Keep the host scene untouched: CRT processing happens only on the UI layer.
 * If render targets are unavailable, drawing falls back directly to the host. */
int main(void){
    if(SDL_Init(SDL_INIT_VIDEO)!=0||TTF_Init()!=0)return 1;
    SDL_Window *window=SDL_CreateWindow("PSO Menu overlay",0,0,320,180,SDL_WINDOW_HIDDEN);
    SDL_Renderer *renderer=window?SDL_CreateRenderer(window,-1,SDL_RENDERER_SOFTWARE):NULL;
    const char *font=SDL_getenv("PSO_FONT");
    Pso *ui=renderer&&font?pso_create(renderer,font,16):NULL;
    PsoPostFx *post=renderer?pso_post_create(renderer,320,180):NULL;
    if(!ui){pso_post_destroy(post);SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);TTF_Quit();SDL_Quit();return 1;}
    SDL_SetRenderDrawColor(renderer,40,20,10,255);SDL_RenderClear(renderer); /* host scene */
    bool layered=pso_post_begin_ui(post);
    pso_begin(ui,0.0);
    pso_panel(ui,(SDL_Rect){16,16,288,148},"UI OVERLAY");
    pso_button(ui,(SDL_Rect){32,80,160,32},"Close");
    pso_end(ui);
    if(layered)pso_post_end_ui(post,(PsoPostSettings){.scan=.15f,.mask=.08f,.pitch=3},0.0);
    pso_destroy(ui);pso_post_destroy(post);SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);
    TTF_Quit();SDL_Quit();return 0;
}
