#include <assert.h>
#include "pso_native_window.h"
#define HIT(x,y,max) pso_native_window_hit(1920,1080,1920,1080,44,72,6,max,(SDL_Point){x,y})
int main(void){
 assert(HIT(0,0,false)==SDL_HITTEST_RESIZE_TOPLEFT);
 assert(HIT(1919,0,false)==SDL_HITTEST_RESIZE_TOPRIGHT);
 assert(HIT(0,1079,false)==SDL_HITTEST_RESIZE_BOTTOMLEFT);
 assert(HIT(1919,1079,false)==SDL_HITTEST_RESIZE_BOTTOMRIGHT);
 assert(HIT(0,500,false)==SDL_HITTEST_RESIZE_LEFT);
 assert(HIT(1919,500,false)==SDL_HITTEST_RESIZE_RIGHT);
 assert(HIT(500,0,false)==SDL_HITTEST_RESIZE_TOP);
 assert(HIT(500,1079,false)==SDL_HITTEST_RESIZE_BOTTOM);
 assert(HIT(500,20,false)==SDL_HITTEST_DRAGGABLE);
 assert(HIT(1880,20,false)==SDL_HITTEST_NORMAL);
 assert(HIT(500,100,false)==SDL_HITTEST_NORMAL);
 assert(HIT(0,500,true)==SDL_HITTEST_NORMAL);
 assert(pso_native_window_hit(960,540,1920,1080,44,72,6,false,(SDL_Point){250,12})==SDL_HITTEST_DRAGGABLE);
 PsoNativeWindow n={.canvas_w=1920,.canvas_h=1080,.title_height=44,.button_width=72,.frame_width=16,.resize_border=10};
 pso_native_window_contour(&n,true,.08f,.10f,.0001f,true);
 assert(pso_native_window_hit_contour(&n,1920,1080,false,(SDL_Point){25,540})==SDL_HITTEST_RESIZE_LEFT);
 assert(pso_native_window_hit_contour(&n,1920,1080,false,(SDL_Point){1894,540})==SDL_HITTEST_RESIZE_RIGHT);
 assert(pso_native_window_hit_contour(&n,1920,1080,false,(SDL_Point){960,10})==SDL_HITTEST_RESIZE_TOP);
 assert(pso_native_window_hit_contour(&n,1920,1080,false,(SDL_Point){960,1069})==SDL_HITTEST_RESIZE_BOTTOM);
 assert(pso_native_window_hit_contour(&n,1920,1080,false,(SDL_Point){960,540})==SDL_HITTEST_NORMAL);
 assert(pso_native_window_hit_contour(&n,1920,1080,true,(SDL_Point){30,100})==SDL_HITTEST_NORMAL);
 assert(pso_native_window_hit_contour(&n,1920,1080,false,(SDL_Point){960,35})==SDL_HITTEST_DRAGGABLE);
 assert(pso_native_window_hit_contour(&n,1920,1080,false,(SDL_Point){960,100})==SDL_HITTEST_NORMAL);
 pso_native_window_contour(&n,false,0,0,0,false);
 assert(pso_native_window_hit_contour(&n,1920,1080,false,(SDL_Point){10,500})==SDL_HITTEST_RESIZE_LEFT);
 assert(pso_native_window_hit_contour(&n,1920,1080,false,(SDL_Point){1870,25})==SDL_HITTEST_NORMAL);
 assert(pso_native_window_hit_contour(&n,1920,1080,false,(SDL_Point){500,25})==SDL_HITTEST_DRAGGABLE);
 SDL_Rect fitted=pso_window_memory_fit((SDL_Rect){9000,-500,3000,2000},(SDL_Rect){-1920,0,1920,1040});
 assert(fitted.x==-1920&&fitted.y==0&&fitted.w==1920&&fitted.h==1040);
 fitted=pso_window_memory_fit((SDL_Rect){100,100,800,600},(SDL_Rect){0,0,1920,1080});
 assert(fitted.x==100&&fitted.y==100&&fitted.w==800&&fitted.h==600);
 return 0;
}
