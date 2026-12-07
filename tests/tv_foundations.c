#include "psomenu.h"
#include <assert.h>
#include <string.h>
int main(void){
 assert(SDL_Init(SDL_INIT_VIDEO)==0);
 SDL_Surface *s=SDL_CreateRGBSurfaceWithFormat(0,640,480,32,SDL_PIXELFORMAT_RGBA32);assert(s);
 SDL_Renderer *r=SDL_CreateSoftwareRenderer(s);assert(r);
 Pso *p=pso_create(r,"/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",18);assert(p);
 SDL_Rect clip={10,10,200,100},after;SDL_RenderSetClipRect(r,&clip);
 pso_begin(p,0);pso_text_marquee(p,(SDL_Rect){20,20,90,30},"Long UTF-8 description — test",1.25,60);SDL_RenderGetClipRect(r,&after);assert(SDL_RenderIsClipEnabled(r)&&SDL_RectEquals(&clip,&after));pso_end(p);SDL_RenderSetClipRect(r,NULL);
 const char *const labels[]={"A","B","C","D","E"};PsoList grid={0};SDL_Rect area={20,20,200,100};
 pso_focus_set(p,0);pso_begin(p,1);pso_icon_grid(p,area,labels,NULL,5,2,&grid);pso_end(p);
 pso_action(p,PSO_DOWN);pso_begin(p,2);pso_icon_grid(p,area,labels,NULL,5,2,&grid);pso_end(p);assert(grid.selected==2&&grid.first==2);
 pso_action(p,PSO_DOWN);pso_begin(p,3);pso_icon_grid(p,area,labels,NULL,5,2,&grid);pso_end(p);assert(grid.selected==4&&grid.first==4);
 pso_action(p,PSO_UP);pso_begin(p,4);pso_icon_grid(p,area,labels,NULL,5,2,&grid);pso_end(p);assert(grid.selected==2&&grid.first==2);
 pso_action(p,PSO_OK);pso_begin(p,5);assert(pso_icon_grid(p,area,labels,NULL,5,2,&grid));pso_end(p);
 pso_destroy(p);SDL_DestroyRenderer(r);SDL_FreeSurface(s);SDL_Quit();return 0;
}
