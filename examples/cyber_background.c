#include <psomenu.h>

/* A host can render the reusable background without creating a menu. */
int main(void){
    if(SDL_Init(SDL_INIT_VIDEO)!=0)return 1;
    SDL_Window *window=SDL_CreateWindow("PSO Cyber",0,0,320,180,SDL_WINDOW_HIDDEN);
    SDL_Renderer *renderer=window?SDL_CreateRenderer(window,-1,SDL_RENDERER_SOFTWARE):NULL;
    if(!renderer){SDL_DestroyWindow(window);SDL_Quit();return 1;}
    SDL_RenderSetLogicalSize(renderer,1920,1080);
    PsoCyber *cyber=pso_cyber_create(renderer,"/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf");
    if(!cyber){SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);SDL_Quit();return 1;}
    PsoCyberSettings settings=pso_cyber_defaults();
    pso_cyber_configure(cyber,&settings);
    int ok=pso_cyber_render(cyber,0.0)?0:1;
    pso_cyber_destroy(cyber);SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);SDL_Quit();return ok;
}
