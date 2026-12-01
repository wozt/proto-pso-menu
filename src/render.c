#include "internal.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>
void pso_color(Pso *p,SDL_Color c){SDL_SetRenderDrawColor(p->r,c.r,c.g,c.b,c.a);}
void pso_fill(Pso *p,SDL_Rect r,SDL_Color c){r.x+=p->dx;pso_color(p,c);SDL_RenderFillRect(p->r,&r);}
static void outline(Pso *p,SDL_Rect r,int k,SDL_Color c){int x=r.x+p->dx,y=r.y,w=r.w-1,h=r.h-1;SDL_Point v[]={{x+k,y},{x+w-k,y},{x+w,y+k},{x+w,y+h-k},{x+w-k,y+h},{x+k,y+h},{x,y+h-k},{x,y+k},{x+k,y}};pso_color(p,c);SDL_RenderDrawLines(p->r,v,9);}
void pso_panel(Pso *p,SDL_Rect r,const char *title){if(r.w<20||r.h<20)return;int k=9; for(int y=0;y<r.h;y++){int cut=y<k?k-y-1:y>=r.h-k?y-(r.h-k):0;pso_fill(p,(SDL_Rect){r.x+cut,r.y+y,r.w-2*cut,1},p->theme.fill);if(y%3==0&&p->crt.scanlines>0)pso_fill(p,(SDL_Rect){r.x+cut,r.y+y,r.w-2*cut,1},(SDL_Color){0,0,0,(Uint8)(100*p->crt.scanlines)});}
 if(p->crt.flicker>0)pso_fill(p,(SDL_Rect){r.x+9,r.y+9,r.w-18,r.h-18},(SDL_Color){0,0,0,(Uint8)(35*p->crt.flicker*(1+sin(p->time*13)))});
 outline(p,r,k,p->theme.edge);outline(p,(SDL_Rect){r.x+3,r.y+3,r.w-6,r.h-6},7,p->theme.inner);if(title&&*title)pso_label(p,r.x+13,r.y+9,title,p->theme.edge);}
void pso_label(Pso *p,int x,int y,const char *s,SDL_Color c){if(!s||!*s)return;unsigned i;for(i=0;i<128;i++)if(p->cache[i].key&&!strcmp(p->cache[i].key,s))break;
 if(i==128){i=p->next++%128;free(p->cache[i].key);SDL_DestroyTexture(p->cache[i].texture);p->cache[i].key=NULL;p->cache[i].texture=NULL;SDL_Surface *surface=TTF_RenderUTF8_Blended(p->font,s,(SDL_Color){255,255,255,255});if(!surface)return;p->cache[i].texture=SDL_CreateTextureFromSurface(p->r,surface);p->cache[i].w=surface->w;p->cache[i].h=surface->h;SDL_FreeSurface(surface);if(!p->cache[i].texture)return;p->cache[i].key=malloc(strlen(s)+1);if(p->cache[i].key)strcpy(p->cache[i].key,s);SDL_SetTextureBlendMode(p->cache[i].texture,SDL_BLENDMODE_BLEND);}
 SDL_Texture *t=p->cache[i].texture;SDL_Rect r={x+p->dx+1,y+1,p->cache[i].w,p->cache[i].h};SDL_SetTextureColorMod(t,0,0,0);SDL_SetTextureAlphaMod(t,190);SDL_RenderCopy(p->r,t,NULL,&r);r.x--;r.y--;SDL_SetTextureColorMod(t,c.r,c.g,c.b);SDL_SetTextureAlphaMod(t,c.a);SDL_RenderCopy(p->r,t,NULL,&r);}
void pso_text(Pso *p,int x,int y,const char *s){pso_label(p,x,y,s,p->theme.text);}
void pso_bar(Pso *p,SDL_Rect r,float f,SDL_Color c){if(r.w<4||r.h<4)return;if(!isfinite(f)||f<0)f=0;if(f>1)f=1;pso_fill(p,r,p->theme.track);pso_fill(p,(SDL_Rect){r.x+2,r.y+2,(int)((r.w-4)*f),r.h-4},c);outline(p,r,1,p->theme.inner);}
void pso_tooltip(Pso *p,SDL_Rect r,const char *s){pso_panel(p,r,NULL);pso_text(p,r.x+12,r.y+12,s);}
