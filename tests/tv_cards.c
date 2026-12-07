#include "psomenu.h"
#include <assert.h>
int main(void){
 assert(SDL_Init(SDL_INIT_VIDEO)==0);SDL_Surface *s=SDL_CreateRGBSurfaceWithFormat(0,800,600,32,SDL_PIXELFORMAT_RGBA32);assert(s);
 SDL_Renderer *r=SDL_CreateSoftwareRenderer(s);assert(r);Pso *p=pso_create(r,"/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",18);assert(p);
 const char *labels[]={"A","B","C","D","E"};int selected=0;SDL_Rect bounds={20,20,760,540};
 pso_begin(p,0);assert(!pso_icon_cards(p,bounds,labels,NULL,5,4,3,16,&selected));pso_end(p);
 pso_action(p,PSO_DOWN);pso_begin(p,1);pso_icon_cards(p,bounds,labels,NULL,5,4,3,16,&selected);pso_end(p);assert(selected==4);
 pso_action(p,PSO_OK);pso_begin(p,2);assert(pso_icon_cards(p,bounds,labels,NULL,5,4,3,16,&selected));pso_end(p);
 pso_destroy(p);SDL_DestroyRenderer(r);SDL_FreeSurface(s);SDL_Quit();return 0;
}
