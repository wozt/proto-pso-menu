#include "pso_window.h"
#include <assert.h>

int main(void){
 assert(SDL_Init(SDL_INIT_VIDEO)==0);SDL_Surface *s=SDL_CreateRGBSurfaceWithFormat(0,640,480,32,SDL_PIXELFORMAT_RGBA32);SDL_Renderer *r=s?SDL_CreateSoftwareRenderer(s):NULL;Pso *ui=r?pso_create(r,"/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",16):NULL;assert(ui);
 PsoWindow w;pso_window_init(&w,(SDL_Rect){100,100,300,220},(SDL_Point){200,160});SDL_Rect content;
 pso_pointer_button(ui,160,120,true);pso_begin(ui,0);assert(pso_window_begin(ui,&w,(SDL_Rect){0,0,640,480},"Test",&content));pso_end(ui);
 pso_pointer_button(ui,300,220,true);pso_begin(ui,1);assert(pso_window_begin(ui,&w,(SDL_Rect){0,0,640,480},"Test",&content));pso_end(ui);assert(w.bounds.x==240&&w.bounds.y==200);
 pso_pointer_button(ui,300,220,false);pso_begin(ui,2);assert(!pso_window_begin(ui,&w,(SDL_Rect){0,0,640,480},"Test",&content));pso_end(ui);
 pso_pointer_button(ui,w.bounds.x+w.bounds.w-2,w.bounds.y+w.bounds.h-2,true);pso_begin(ui,3);pso_window_begin(ui,&w,(SDL_Rect){0,0,640,480},"Test",&content);pso_end(ui);
 pso_pointer_button(ui,639,479,true);pso_begin(ui,4);pso_window_begin(ui,&w,(SDL_Rect){0,0,640,480},"Test",&content);pso_end(ui);assert(w.bounds.x>=0&&w.bounds.y>=0&&w.bounds.x+w.bounds.w<=640&&w.bounds.y+w.bounds.h<=480&&w.bounds.w>=200&&w.bounds.h>=160);
 SDL_SetRenderDrawColor(r,0,0,0,0);SDL_RenderClear(r);pso_begin(ui,5);pso_cursor_draw(ui,(SDL_Point){540,380},PSO_CURSOR_ARROW);pso_end(ui);
 Uint32 pixel=((Uint32 *)((Uint8 *)s->pixels+(380+8)*s->pitch))[540+5];Uint8 red,green,blue,alpha;SDL_GetRGBA(pixel,s->format,&red,&green,&blue,&alpha);assert(alpha>0&&(red||green||blue));
 pso_destroy(ui);SDL_DestroyRenderer(r);SDL_FreeSurface(s);SDL_Quit();return 0;
}
