#ifndef PSO_IMAGE_H
#define PSO_IMAGE_H
#include "psomenu.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Textures belong to their renderer. All calls on its owning thread. */
typedef struct PsoImageCache PsoImageCache;
bool pso_png_available(void);
/* Caller owns returned texture; destroy with SDL_DestroyTexture. BMP works
 * without SDL2_image. Other formats depend on the optional decoder. */
SDL_Texture *pso_image_load(SDL_Renderer *renderer,const char *path);
/* Fixed capacity, no eviction: borrowed textures remain valid until clear/destroy. */
PsoImageCache *pso_image_cache_create(SDL_Renderer *renderer,int capacity);
SDL_Texture *pso_image_cache_get(PsoImageCache *cache,const char *path);
void pso_image_cache_clear(PsoImageCache *cache);
void pso_image_cache_destroy(PsoImageCache *cache);
bool pso_image_fit_rect(SDL_Rect bounds,int width,int height,SDL_Rect *out);
void pso_image_fit(Pso *p,SDL_Rect bounds,SDL_Texture *texture);
void pso_icon(Pso *p,SDL_Rect bounds,SDL_Texture *texture);
bool pso_button_image(Pso *p,SDL_Rect bounds,SDL_Texture *texture,const char *label);
#ifdef __cplusplus
}
#endif
#endif
