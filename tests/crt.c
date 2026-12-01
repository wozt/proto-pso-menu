#include "pso_crt.h"
#include <stdio.h>
int main(void){
 if(SDL_Init(SDL_INIT_VIDEO)<0)return 1;
 SDL_Surface *s=SDL_CreateRGBSurfaceWithFormat(0,12,12,32,SDL_PIXELFORMAT_RGBA32);
 SDL_Renderer *r=s?SDL_CreateSoftwareRenderer(s):NULL;
 PsoPostFx *fx=r?pso_post_create(r,12,12):NULL;int rc=1;
 if(!fx)goto done;
 SDL_SetRenderDrawColor(r,200,200,200,255);SDL_RenderClear(r);
 if(!pso_post_apply(fx,(PsoPostSettings){0,0,0,0,3},0))goto done;
 Uint8 pixel[4];SDL_Rect one={0,0,1,1};
 if(SDL_RenderReadPixels(r,&one,SDL_PIXELFORMAT_RGBA32,pixel,4)<0||pixel[0]!=200||pixel[1]!=200||pixel[2]!=200)goto done;
 if(!pso_post_apply(fx,(PsoPostSettings){0,.5f,0,0,3},0))goto done;
 if(SDL_RenderReadPixels(r,&one,SDL_PIXELFORMAT_RGBA32,pixel,4)<0||pixel[0]<190||pixel[1]>110||pixel[2]>110)goto done;
 rc=0;
 done: if(rc)fprintf(stderr,"CRT test failed: %s\n",SDL_GetError());pso_post_destroy(fx);if(r)SDL_DestroyRenderer(r);if(s)SDL_FreeSurface(s);SDL_Quit();return rc;
}
