#include "psomenu.h"
#include "pso_terminal.h"
#include <assert.h>
#include <string.h>
static Uint32 pixel(SDL_Surface *s,int x,int y){Uint32 v;memcpy(&v,(Uint8 *)s->pixels+y*s->pitch+x*4,4);return v;}
int main(void){
    assert(SDL_Init(SDL_INIT_VIDEO)==0);
    SDL_Surface *s=SDL_CreateRGBSurfaceWithFormat(0,320,240,32,SDL_PIXELFORMAT_RGBA32);assert(s);
    SDL_Renderer *r=SDL_CreateSoftwareRenderer(s);assert(r);
    Pso *ui=pso_create(r,"/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",24);assert(ui);
    PsoTerminal *t=pso_terminal_create(4,8);assert(t);
    Uint32 sentinel=SDL_MapRGBA(s->format,200,30,50,255);
    SDL_FillRect(s,NULL,sentinel);
    SDL_Rect outer={70,60,100,100},restored;
    assert(SDL_RenderSetClipRect(r,&outer)==0);
    pso_begin(ui,0.8);pso_terminal_draw(ui,(SDL_Rect){20,20,240,180},t);pso_end(ui);
    assert(SDL_RenderIsClipEnabled(r));SDL_RenderGetClipRect(r,&restored);
    assert(memcmp(&restored,&outer,sizeof outer)==0);
    SDL_RenderPresent(r);
    assert(pixel(s,30,30)==sentinel);assert(pixel(s,180,80)==sentinel);
    assert(pixel(s,90,90)!=sentinel);
    pso_terminal_destroy(t);pso_destroy(ui);SDL_DestroyRenderer(r);SDL_FreeSurface(s);SDL_Quit();return 0;
}
