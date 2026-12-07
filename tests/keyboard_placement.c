#include "psomenu.h"
#include <assert.h>
int main(void){
 SDL_Rect c={48,24,1824,1032},r;
 for(int i=0;i<5;i++){SDL_Rect f={100,192+i*100,1440,74};assert(pso_keyboard_place(c,f,1500,480,12,PSO_KEYBOARD_QWERTY,&r));assert(!SDL_HasIntersection(&f,&r));assert(r.x>=c.x&&r.y>=c.y&&r.x+r.w<=c.x+c.w&&r.y+r.h<=c.y+c.h);}
 assert(!pso_keyboard_place(c,c,1500,480,12,PSO_KEYBOARD_QWERTY,&r));
 PsoTheme t={0};t.fill.a=153;t.track.a=255;t.inner.a=0;PsoTheme n=pso_theme_depth(t,1);assert(n.fill.a==174&&n.track.a==255&&n.inner.a==51);assert(pso_theme_depth(t,100).fill.a==255);
 assert(pso_keyboard_should_open(0,true,false,false));assert(!pso_keyboard_should_open(0,false,true,false));assert(pso_keyboard_should_open(1,false,true,false));assert(!pso_keyboard_should_open(2,true,true,false));assert(pso_keyboard_should_open(2,false,false,true));return 0;
}
