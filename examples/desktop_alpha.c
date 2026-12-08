#include <SDL.h>
#include "pso_gles.h"
#include <stdio.h>
#include <string.h>
int main(int argc,char **argv){
 const char *shader=argc>1?argv[1]:"shaders/zfast_crt_geo_alpha.glsl";
 pso_desktop_alpha_init_hints();if(SDL_Init(SDL_INIT_VIDEO))return 1;
 int rc=1;SDL_Window *w=NULL;PsoGles *g=NULL;SDL_Surface *s=NULL;
 if(!pso_desktop_alpha_prepare()){fprintf(stderr,"Desktop alpha unavailable (requires composited X11)\n");rc=77;goto done;}
 SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_ES);
 SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,2);SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,0);
 SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE,8);SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER,1);
 w=SDL_CreateWindow("PSO Desktop Alpha - Esc to quit",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,640,360,SDL_WINDOW_OPENGL);
 if(!w)goto done;
 g=pso_gles_create(w,shader,640,360);if(!g||!pso_desktop_alpha_check(w))goto done;
 s=SDL_CreateRGBSurfaceWithFormat(0,640,360,32,SDL_PIXELFORMAT_RGBA32);if(!s)goto done;
 SDL_FillRect(s,NULL,SDL_MapRGBA(s->format,0,0,0,0));SDL_Rect panel={80,70,480,220},line={100,100,440,4};
 SDL_FillRect(s,&panel,SDL_MapRGBA(s->format,10,60,75,150));SDL_FillRect(s,&line,SDL_MapRGBA(s->format,80,170,170,200));
 bool run=true;while(run){SDL_Event e;while(SDL_PollEvent(&e))if(e.type==SDL_QUIT||(e.type==SDL_KEYDOWN&&e.key.keysym.sym==SDLK_ESCAPE))run=false;
 if(!pso_gles_present_alpha_fx(g,s,true,4,0,NULL))goto done;
 SDL_Delay(16);}rc=0;
 done:SDL_FreeSurface(s);pso_gles_destroy(g);if(w)SDL_DestroyWindow(w);pso_desktop_alpha_reset();SDL_Quit();return rc;
}
