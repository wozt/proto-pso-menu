#include <SDL.h>
#include <pso_gles.h>
#include <stdio.h>
int main(int argc,char **argv){
 if(argc!=3)return 1;
 SDL_SetHint("SDL_VIDEO_EGL_ALLOW_TRANSPARENCY","1");
 if(SDL_Init(SDL_INIT_VIDEO)!=0)return 1;
 SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_ES);
 SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,2);SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,0);
 SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE,8);SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER,1);
 SDL_Window *w=SDL_CreateWindow("alpha test",0,0,96,96,SDL_WINDOW_HIDDEN|SDL_WINDOW_OPENGL);
 PsoGles *g=w?pso_gles_create(w,argv[1],96,96):NULL;
 SDL_Surface *s=SDL_CreateRGBSurfaceWithFormat(0,96,96,32,SDL_PIXELFORMAT_RGBA32);
 int rc=1,bits=0;
 if(!g||!s)goto done;
 if(SDL_GL_GetAttribute(SDL_GL_ALPHA_SIZE,&bits)!=0||bits<8){rc=77;goto done;}
 if(!pso_gles_load_tuned(g,argv[2]))goto done;
 SDL_FillRect(s,NULL,SDL_MapRGBA(s->format,0,0,0,0));
 SDL_Rect center={30,30,36,36};SDL_FillRect(s,&center,SDL_MapRGBA(s->format,20,90,110,128));
 PsoGlesTuning t={.warp_x=.0276f,.warp_y=.0414f,.gamma=1.3f,.sharpness=.4f,.compensation=.6f,.virtual_lines=120,.cross_strength=.8f,.cross_frequency=.95f,.cross_softness=.25f};
 PsoRetroFx fx={.bloom=45,.bloom_radius=8,.bloom_threshold=15,.halation=20,.noise=12,.grain=3,.noise_rate=60,.quality=2,.breathing=5,.sync=10,.sync_rate=50,.sync_px=4,.rgb=15,.rgb_x=9,.rgb_y=9,.interlace=100};
 pso_gles_retro_settings(g,&fx);
 PsoGlesAlphaStats stats;
 if(!pso_gles_present_alpha_fx(g,s,true,2,.1f,&t)||!pso_gles_retro_ready(g)||!pso_gles_alpha_stats(g,&stats))goto done;
 if(stats.min_alpha!=0||!stats.transparent||!stats.partial||stats.invalid_rgb)goto done;
 if(!pso_gles_present(g,s,true,2,.1f))goto done;
 if(!pso_gles_present_alpha_fx(g,s,true,2,.1f,NULL)||!pso_gles_alpha_stats(g,&stats)||!stats.transparent||!stats.partial||stats.invalid_rgb)goto done;
 if(!pso_gles_present(g,s,false,0,0))goto done;
 if(!pso_gles_present_alpha_fx(g,s,false,0,0,NULL)||!pso_gles_alpha_stats(g,&stats)||!stats.transparent||!stats.partial||stats.invalid_rgb)goto done;
 /* GPU Cyber background: a premultiplied tint and a translucent UI. */
 if(!pso_gles_present(g,s,false,0,0))goto done;
 SDL_FillRect(s,NULL,SDL_MapRGBA(s->format,0,0,0,0));
 SDL_FillRect(s,&center,SDL_MapRGBA(s->format,20,60,80,128));
 if(!pso_gles_cyber_begin_layers(g,NULL,(SDL_Color){20,90,110,64},false))goto done;
 if(!pso_gles_cyber_present_alpha(g,s,false,0,0,NULL)||!pso_gles_alpha_stats(g,&stats))goto done;
 if(stats.min_alpha!=64||stats.max_alpha<159||stats.max_alpha>161||stats.partial!=96u*96u||stats.invalid_rgb)goto done;
 rc=0;
 done: SDL_FreeSurface(s);pso_gles_destroy(g);if(w)SDL_DestroyWindow(w);SDL_Quit();if(rc==1)fprintf(stderr,"Desktop alpha regression failed\n");return rc;
}
