#include "psomenu.h"
#include <assert.h>
int main(int argc,char **argv){
    assert(argc==2);SDL_Rect r;
    assert(pso_image_fit_rect((SDL_Rect){10,20,200,100},100,100,&r));assert(r.x==60&&r.y==20&&r.w==100&&r.h==100);
    assert(pso_image_fit_rect((SDL_Rect){0,0,100,100},200,100,&r));assert(r.y==25&&r.w==100&&r.h==50);
    assert(!pso_image_fit_rect((SDL_Rect){0,0,0,100},1,1,&r));
    assert(SDL_Init(SDL_INIT_VIDEO)==0);SDL_Surface *surface=SDL_CreateRGBSurfaceWithFormat(0,320,240,32,SDL_PIXELFORMAT_RGBA32);assert(surface);
    SDL_Renderer *renderer=SDL_CreateSoftwareRenderer(surface);assert(renderer);
    PsoImageCache *cache=pso_image_cache_create(renderer,1);assert(cache);
    assert(!pso_image_cache_get(cache,"/nonexistent-pso-image.png"));
    SDL_Texture *t=pso_image_cache_get(cache,argv[1]);
    if(pso_png_available()){if(!t)SDL_Log("PNG test failed for %s: %s",argv[1],SDL_GetError());assert(t);assert(t==pso_image_cache_get(cache,argv[1]));int w,h;assert(SDL_QueryTexture(t,NULL,NULL,&w,&h)==0&&w==96&&h==64);}else assert(!t);
    Pso *p=pso_create(renderer,"/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",14);assert(p);pso_crt(p,(PsoCrt){0,0,0});
    pso_action(p,PSO_OK);pso_begin(p,0);assert(pso_button_image(p,(SDL_Rect){0,0,240,40},t,"Image"));pso_image_fit(p,(SDL_Rect){0,50,100,100},t);pso_end(p);
    pso_destroy(p);pso_image_cache_clear(cache);pso_image_cache_destroy(cache);SDL_DestroyRenderer(renderer);SDL_FreeSurface(surface);SDL_Quit();return 0;
}
