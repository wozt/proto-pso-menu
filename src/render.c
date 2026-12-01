#include "internal.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>
void pso_color(Pso *p,SDL_Color c){SDL_SetRenderDrawColor(p->r,c.r,c.g,c.b,c.a);}
void pso_fill(Pso *p,SDL_Rect r,SDL_Color c){r.x+=p->dx;pso_color(p,c);SDL_RenderFillRect(p->r,&r);}
static int inset(int y,int h,int radius){
 int d=y<radius?radius-y-1:y>=h-radius?y-(h-radius):0;
 return radius-(int)sqrt((double)(radius*radius-d*d));
}
static void outline(Pso *p,SDL_Rect r,int k,SDL_Color c){
 if(r.w<2*k||r.h<2*k)return;
 pso_color(p,c);int x=r.x+p->dx;
 for(int y=0;y<r.h;y++){int a=inset(y,r.h,k);if(y==0||y==r.h-1)SDL_RenderDrawLine(p->r,x+a,r.y+y,x+r.w-1-a,r.y+y);else{SDL_RenderDrawPoint(p->r,x+a,r.y+y);SDL_RenderDrawPoint(p->r,x+r.w-1-a,r.y+y);}}
}
static void panel_impl(Pso *p,SDL_Rect r,const char *title,bool light_frame){
 if(r.w<48||r.h<48)return;
 int k=p->material_set?p->material.radius:24;
 if(k>r.w/2)k=r.w/2;
 if(k>r.h/2)k=r.h/2;
 int thickness=p->material_set?p->material.thickness:1+(int)(p->crt.scanlines*3);
 int pitch=p->material_set?pso_material_pitch(p->material):6;
 float contrast=p->material_set?p->material.contrast_percent/100.f:.45f*p->crt.scanlines;
 float gradient=p->material_set?p->material.gradient_percent/100.f:1.f;
 outline(p,(SDL_Rect){r.x+2,r.y+3,r.w,r.h},k,(SDL_Color){0,0,0,110});
 for(int y=0;y<r.h;y++){
  int cut=inset(y,r.h,k);float f=1.f-(float)y/r.h;float light=.72f+.72f*f;
  light=1.f+(light-1.f)*gradient;
  if(y%pitch < thickness)light*=1.f-contrast; /* horizontal PSO material */
  SDL_Color c=p->theme.fill;c.r=(Uint8)(c.r*light>255?255:c.r*light);c.g=(Uint8)(c.g*light>255?255:c.g*light);c.b=(Uint8)(c.b*light>255?255:c.b*light);
  pso_fill(p,(SDL_Rect){r.x+cut,r.y+y,r.w-2*cut,1},c);
 }
 /* Standard PSO double cyan frame: outer lip, dark recessed channel,
  * independent inner lip. Neutral light borders are opt-in only. */
 outline(p,r,k,light_frame?(SDL_Color){196,207,208,235}:p->theme.edge);
 outline(p,(SDL_Rect){r.x+1,r.y+1,r.w-2,r.h-2},k>1?k-1:0,light_frame?(SDL_Color){115,136,140,235}:(SDL_Color){69,152,163,220});
 for(int i=2;i<=5;i++)outline(p,(SDL_Rect){r.x+i,r.y+i,r.w-2*i,r.h-2*i},k>i?k-i:0,(SDL_Color){6,24,30,225});
 outline(p,(SDL_Rect){r.x+6,r.y+6,r.w-12,r.h-12},k>6?k-6:0,light_frame?(SDL_Color){124,150,151,240}:p->theme.inner);
 outline(p,(SDL_Rect){r.x+7,r.y+7,r.w-14,r.h-14},k>7?k-7:0,light_frame?(SDL_Color){50,86,91,200}:(SDL_Color){69,152,163,205});
 if(title&&*title)pso_label(p,r.x+26,r.y+18,title,p->theme.edge);
}
void pso_panel(Pso *p,SDL_Rect r,const char *title){panel_impl(p,r,title,false);}
void pso_panel_light(Pso *p,SDL_Rect r,const char *title){panel_impl(p,r,title,true);}
static void label_impl(Pso *p,int x,int y,const char *s,SDL_Color c,const SDL_Rect *fit){if(!s||!*s)return;unsigned i;for(i=0;i<128;i++)if(p->cache[i].key&&!strcmp(p->cache[i].key,s))break;
 if(i==128){i=p->next++%128;free(p->cache[i].key);SDL_DestroyTexture(p->cache[i].texture);p->cache[i].key=NULL;p->cache[i].texture=NULL;SDL_Surface *surface=TTF_RenderUTF8_Blended(p->font,s,(SDL_Color){255,255,255,255});if(!surface)return;p->cache[i].texture=SDL_CreateTextureFromSurface(p->r,surface);p->cache[i].w=surface->w;p->cache[i].h=surface->h;SDL_FreeSurface(surface);if(!p->cache[i].texture)return;p->cache[i].key=malloc(strlen(s)+1);if(p->cache[i].key)strcpy(p->cache[i].key,s);SDL_SetTextureBlendMode(p->cache[i].texture,SDL_BLENDMODE_BLEND);}
 SDL_Texture *t=p->cache[i].texture;SDL_Rect r={x+p->dx+1,y+1,p->cache[i].w,p->cache[i].h};
 if(fit){int w=fit->w-4,h=fit->h-4;if(w<=0||h<=0||r.w<=0||r.h<=0)return;float scale=fminf(1.f,fminf((float)w/r.w,(float)h/r.h));r.w=(int)(r.w*scale);r.h=(int)(r.h*scale);r.x=fit->x+p->dx+(fit->w-r.w)/2+1;r.y=fit->y+(fit->h-r.h)/2+1;}SDL_SetTextureColorMod(t,0,0,0);SDL_SetTextureAlphaMod(t,190);SDL_RenderCopy(p->r,t,NULL,&r);r.x--;r.y--;SDL_SetTextureColorMod(t,c.r,c.g,c.b);SDL_SetTextureAlphaMod(t,c.a);SDL_RenderCopy(p->r,t,NULL,&r);}
void pso_label(Pso *p,int x,int y,const char *s,SDL_Color c){label_impl(p,x,y,s,c,NULL);}
void pso_key_label(Pso *p,SDL_Rect r,const char *s,SDL_Color c){label_impl(p,r.x,r.y,s,c,&r);}
void pso_text(Pso *p,int x,int y,const char *s){pso_label(p,x,y,s,p->theme.text);}
void pso_bar(Pso *p,SDL_Rect r,float f,SDL_Color c){if(r.w<8||r.h<8)return;if(!isfinite(f)||f<0)f=0;if(f>1)f=1;pso_fill(p,r,p->theme.track);int w=(int)((r.w-8)*f);for(int y=0;y<r.h-8;y++){float a=y<(r.h-8)/2?1.f:.65f;SDL_Color shade={(Uint8)(c.r*a),(Uint8)(c.g*a),(Uint8)(c.b*a),c.a};pso_fill(p,(SDL_Rect){r.x+4,r.y+4+y,w,1},shade);}if(w>0)pso_fill(p,(SDL_Rect){r.x+4,r.y+4,w,2},(SDL_Color){220,255,235,180});outline(p,r,1,p->theme.inner);}
void pso_tooltip(Pso *p,SDL_Rect r,const char *s){pso_panel(p,r,NULL);pso_text(p,r.x+24,r.y+24,s);}
