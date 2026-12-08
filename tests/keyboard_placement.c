#include "psomenu.h"
#include <assert.h>
int main(void){
 SDL_Rect c={48,24,1824,1032},r;
 for(int i=0;i<5;i++){SDL_Rect f={100,192+i*100,1440,74};assert(pso_keyboard_place(c,f,1500,480,12,PSO_KEYBOARD_QWERTY,&r));assert(!SDL_HasIntersection(&f,&r));assert(r.x>=c.x&&r.y>=c.y&&r.x+r.w<=c.x+c.w&&r.y+r.h<=c.y+c.h);}
 assert(!pso_keyboard_place(c,c,1500,480,12,PSO_KEYBOARD_QWERTY,&r));
 assert(pso_opacity_level(50,30,0)==50);
 assert(pso_opacity_level(50,30,1)==65);
 assert(pso_opacity_level(50,30,2)==80);
 assert(pso_opacity_level(50,30,3)==95);
 assert(pso_opacity_level(50,30,4)==100);
 assert(pso_opacity_level(0,50,999999)==0);
 assert(pso_opacity_level(1,20,999999)==100);
 for(int b=0;b<=100;b++)for(int r=20;r<=50;r++)for(unsigned d=0;d<32;d++){
  int expected=b+(int)((d*(unsigned)b*(unsigned)r+50)/100);if(expected>100)expected=100;
  assert(pso_opacity_level(b,r,d)==expected);
 }
 PsoTheme original={0};original.fill.a=200;original.track.a=150;original.inner.a=100;original.text.a=255;
 PsoTheme scaled=pso_theme_opacity(original,50);assert(scaled.fill.a==127&&scaled.track.a==75&&scaled.inner.a==50&&scaled.text.a==255);
 assert(pso_theme_opacity(original,-1).fill.a==0);assert(pso_theme_opacity(original,101).fill.a==255);
 PsoTheme t={0};t.fill.a=153;t.track.a=255;t.inner.a=0;PsoTheme n=pso_theme_depth(t,1);assert(n.fill.a==174&&n.track.a==255&&n.inner.a==51);assert(pso_theme_depth(t,100).fill.a==255);
 assert(pso_keyboard_should_open(0,true,false,false));assert(!pso_keyboard_should_open(0,false,true,false));assert(pso_keyboard_should_open(1,false,true,false));assert(!pso_keyboard_should_open(2,true,true,false));assert(pso_keyboard_should_open(2,false,false,true));return 0;
}
