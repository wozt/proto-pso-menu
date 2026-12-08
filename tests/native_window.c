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
 return 0;
}
