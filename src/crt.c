#include "pso_crt.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
struct PsoPostFx {
 SDL_Renderer *r; SDL_Texture *mask, *layer, *previous;
 int w,h; bool cached, active;
 PsoPostSettings last;
 SDL_Rect viewport, clip; SDL_bool clipped;
 int lw,lh; float sx,sy; SDL_Color color; SDL_BlendMode blend;
};
static float unit(float x){return !isfinite(x)||x<0?0:x>1?1:x;}
static PsoPostSettings clean(PsoPostSettings s){
 s.scan=unit(s.scan);s.mask=unit(s.mask);s.vignette=unit(s.vignette);s.flicker=unit(s.flicker);
 if(s.pitch<2)s.pitch=2;
 if(s.pitch>12)s.pitch=12;
 return s;
}
PsoPostFx *pso_post_create(SDL_Renderer *r,int w,int h){
 if(!r||w<=0||h<=0||w>8192||h>8192)return NULL;
 PsoPostFx *f=calloc(1,sizeof *f);if(!f)return NULL;f->r=r;f->w=w;f->h=h;
 f->mask=SDL_CreateTexture(r,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STREAMING,w,h);
 if(!f->mask||SDL_SetTextureBlendMode(f->mask,SDL_BLENDMODE_MOD)<0){pso_post_destroy(f);return NULL;}
 SDL_SetTextureScaleMode(f->mask,SDL_ScaleModeNearest);
 return f;
}
void pso_post_destroy(PsoPostFx *f){if(!f)return;if(f->active)SDL_SetRenderTarget(f->r,f->previous);SDL_DestroyTexture(f->layer);SDL_DestroyTexture(f->mask);free(f);}
static bool update(PsoPostFx *f,PsoPostSettings s){
 if(f->cached&&s.scan==f->last.scan&&s.mask==f->last.mask&&s.vignette==f->last.vignette&&s.pitch==f->last.pitch)return true;
 void *pixels;int stride;if(SDL_LockTexture(f->mask,NULL,&pixels,&stride)<0)return false;
 for(int y=0;y<f->h;y++){
  float phase=((float)(y%s.pitch)+.5f)/s.pitch;
  float beam=1.f-s.scan*(.5f+.5f*cosf(6.2831853f*phase));
  float dy=2.f*(y+.5f)/f->h-1.f;Uint8 *row=(Uint8*)pixels+y*(size_t)stride;
  for(int x=0;x<f->w;x++){
   float dx=2.f*(x+.5f)/f->w-1.f;
   float light=beam*(1.f-s.vignette*unit((dx*dx+dy*dy)*.5f));
   for(int c=0;c<3;c++)row[4*x+c]=(Uint8)(255.f*light*(c==x%3?1.f:1.f-s.mask)+.5f);
   row[4*x+3]=255;
  }
 }
 SDL_UnlockTexture(f->mask);f->cached=true;f->last=s;return true;
}
bool pso_post_apply(PsoPostFx *f,PsoPostSettings s,double t){
 if(!f)return false;
 s=clean(s);
 if(!update(f,s))return false;
 float wave=isfinite(t)?(.5f+.5f*sinf((float)fmod(t,10.)*6.2831853f)):0.f;
 Uint8 lum=(Uint8)(255.f*(1.f-s.flicker*wave)+.5f);
 if(SDL_SetTextureColorMod(f->mask,lum,lum,lum)<0)return false;
 SDL_Rect dst={0,0,f->w,f->h};return SDL_RenderCopy(f->r,f->mask,NULL,&dst)==0;
}
/* SDL draws straight-alpha sources into a transparent target as premultiplied RGB.
   Use ONE rather than SRC_ALPHA when compositing that target back over the scene. */
static SDL_BlendMode premul(void){return SDL_ComposeCustomBlendMode(SDL_BLENDFACTOR_ONE,SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,SDL_BLENDOPERATION_ADD,SDL_BLENDFACTOR_ONE,SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,SDL_BLENDOPERATION_ADD);}
static void restore(PsoPostFx *f){
 SDL_SetRenderTarget(f->r,f->previous);SDL_RenderSetLogicalSize(f->r,f->lw,f->lh);
 SDL_RenderSetScale(f->r,f->sx,f->sy);SDL_RenderSetViewport(f->r,&f->viewport);
 SDL_RenderSetClipRect(f->r,f->clipped?&f->clip:NULL);
 SDL_SetRenderDrawColor(f->r,f->color.r,f->color.g,f->color.b,f->color.a);SDL_SetRenderDrawBlendMode(f->r,f->blend);f->active=false;
}
bool pso_post_begin_ui(PsoPostFx *f){
 if(!f||f->active||!SDL_RenderTargetSupported(f->r))return false;
 if(!f->layer){
  f->layer=SDL_CreateTexture(f->r,SDL_PIXELFORMAT_RGBA8888,SDL_TEXTUREACCESS_TARGET,f->w,f->h);
  if(!f->layer)return false;
  if(SDL_SetTextureBlendMode(f->layer,premul())<0){SDL_DestroyTexture(f->layer);f->layer=NULL;return false;}
 }
 f->previous=SDL_GetRenderTarget(f->r);SDL_RenderGetLogicalSize(f->r,&f->lw,&f->lh);SDL_RenderGetScale(f->r,&f->sx,&f->sy);
 SDL_RenderGetViewport(f->r,&f->viewport);f->clipped=SDL_RenderIsClipEnabled(f->r);SDL_RenderGetClipRect(f->r,&f->clip);
 SDL_GetRenderDrawColor(f->r,&f->color.r,&f->color.g,&f->color.b,&f->color.a);SDL_GetRenderDrawBlendMode(f->r,&f->blend);
 if(SDL_SetRenderTarget(f->r,f->layer)<0)return false;
 f->active=true;
 SDL_RenderSetLogicalSize(f->r,f->w,f->h);SDL_RenderSetViewport(f->r,NULL);SDL_RenderSetClipRect(f->r,NULL);
 SDL_SetRenderDrawColor(f->r,0,0,0,0);if(SDL_RenderClear(f->r)<0){restore(f);return false;}return true;
}
bool pso_post_end_ui(PsoPostFx *f,PsoPostSettings s,double t){
 if(!f||!f->active)return false;
 bool ok=pso_post_apply(f,s,t);restore(f);SDL_Rect dst={0,0,f->w,f->h};
 return SDL_RenderCopy(f->r,f->layer,NULL,&dst)==0&&ok;
}
