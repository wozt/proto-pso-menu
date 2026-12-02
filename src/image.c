#include "internal.h"
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#ifdef PSO_HAVE_IMAGE
#include <SDL_image.h>
#endif
struct PsoImageCache { SDL_Renderer *renderer; int count,capacity; struct Entry { char *path; SDL_Texture *texture; } entries[]; };
bool pso_png_available(void){
#ifdef PSO_HAVE_IMAGE
    return true; /* decoder compiled in; individual loads can still fail */
#else
    return false;
#endif
}
SDL_Texture *pso_image_load(SDL_Renderer *renderer,const char *path){
    if(!renderer||!path||!*path){SDL_SetError("Invalid image path or renderer");return NULL;}
#ifdef PSO_HAVE_IMAGE
    SDL_Surface *surface=NULL;
    if (!(IMG_Init(IMG_INIT_PNG)&IMG_INIT_PNG)) {
        char error[512];SDL_strlcpy(error,IMG_GetError(),sizeof error);
        IMG_Quit();SDL_SetError("PNG decoder initialization: %s",error);
        return NULL;
    }
    surface=IMG_Load(path);
    if(!surface){
        char error[512];SDL_strlcpy(error,IMG_GetError(),sizeof error);
        IMG_Quit();SDL_SetError("Image decode: %s",error);return NULL;
    }
    IMG_Quit();
#else
    SDL_Surface *surface=SDL_LoadBMP(path);
#endif
    if(!surface)return NULL;
    SDL_Texture *texture=SDL_CreateTextureFromSurface(renderer,surface);SDL_FreeSurface(surface);
    if(texture)SDL_SetTextureBlendMode(texture,SDL_BLENDMODE_BLEND);
    return texture;
}
PsoImageCache *pso_image_cache_create(SDL_Renderer *renderer,int capacity){
    if(!renderer||capacity<1||capacity>256)return NULL;
    PsoImageCache *cache=calloc(1,sizeof *cache+(size_t)capacity*sizeof cache->entries[0]);
    if(cache){cache->renderer=renderer;cache->capacity=capacity;}return cache;
}
SDL_Texture *pso_image_cache_get(PsoImageCache *cache,const char *path){
    if(!cache||!path||!*path)return NULL;
    for(int i=0;i<cache->count;i++)if(!strcmp(cache->entries[i].path,path))return cache->entries[i].texture;
    if(cache->count==cache->capacity){SDL_SetError("Image cache full");return NULL;}
    SDL_Texture *texture=pso_image_load(cache->renderer,path);if(!texture)return NULL;
    char *copy=malloc(strlen(path)+1);if(!copy){SDL_DestroyTexture(texture);return NULL;}strcpy(copy,path);
    cache->entries[cache->count++]=(struct Entry){copy,texture};return texture;
}
void pso_image_cache_clear(PsoImageCache *cache){if(!cache)return;for(int i=0;i<cache->count;i++){free(cache->entries[i].path);SDL_DestroyTexture(cache->entries[i].texture);}cache->count=0;}
void pso_image_cache_destroy(PsoImageCache *cache){pso_image_cache_clear(cache);free(cache);}
bool pso_image_fit_rect(SDL_Rect b,int w,int h,SDL_Rect *out){
    if(!out||b.w<=0||b.h<=0||w<=0||h<=0)return false;
    int dw=b.w,dh=b.h;
    if((int64_t)w*b.h>(int64_t)h*b.w)dh=(int)((int64_t)h*b.w/w);
    else dw=(int)((int64_t)w*b.h/h);
    if(dw<1)dw=1;
    if(dh<1)dh=1;
    *out=(SDL_Rect){b.x+(b.w-dw)/2,b.y+(b.h-dh)/2,dw,dh};return true;
}
void pso_image_fit(Pso *p,SDL_Rect b,SDL_Texture *texture){int w,h;SDL_Rect r;if(p&&texture&&SDL_QueryTexture(texture,NULL,NULL,&w,&h)==0&&pso_image_fit_rect(b,w,h,&r))pso_image(p,r,texture);}
void pso_icon(Pso *p,SDL_Rect b,SDL_Texture *texture){pso_image_fit(p,b,texture);}
bool pso_button_image(Pso *p,SDL_Rect b,SDL_Texture *texture,const char *label){
    if(!p||b.w<64||b.h<16)return false;
    int id;bool focus=pso_row(p,b,"",&id);
    int side=b.h-12;if(side>b.w/3)side=b.w/3;
    pso_icon(p,(SDL_Rect){b.x+28,b.y+6,side,side},texture);
    pso_text_ellipsis(p,(SDL_Rect){b.x+40+side,b.y,b.w-48-side,b.h},label?label:"",PSO_TEXT_LEFT);
    bool ok=focus&&p->open<0&&pso_has(p,PSO_OK);if(ok)p->actions&=~(1u<<PSO_OK);return ok;
}
