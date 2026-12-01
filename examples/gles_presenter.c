#include <pso_gles.h>

/* The GLES presenter is optional.  This minimal host checks availability and
 * cleanly falls back when its context or shader cannot be created. */
int main(void){
    if(SDL_Init(SDL_INIT_VIDEO)!=0)return 1;
    SDL_Window *window=SDL_CreateWindow("PSO Menu GLES",0,0,64,64,SDL_WINDOW_HIDDEN|SDL_WINDOW_OPENGL);
    PsoGles *presenter=window?pso_gles_create(window,"shaders/zfast_crt_geo.glsl",64,64):NULL;
    PsoGlesDiagnostics diagnostics;
    if(presenter)pso_gles_diagnostics(presenter,&diagnostics);
    pso_gles_destroy(presenter);SDL_DestroyWindow(window);SDL_Quit();return 0;
}
