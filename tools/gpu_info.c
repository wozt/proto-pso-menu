#include "pso_gles.h"
#include <stdio.h>

static void report_renderer_drivers(void){
    printf("SDL video driver: %s\n",SDL_GetCurrentVideoDriver()?SDL_GetCurrentVideoDriver():"unavailable");
    for(int i=0;i<SDL_GetNumRenderDrivers();++i){SDL_RendererInfo info;if(SDL_GetRenderDriverInfo(i,&info)==0)printf("SDL renderer %d: %s flags=0x%x textures=%u\n",i,info.name?info.name:"unknown",info.flags,info.num_texture_formats);}
}
int main(int argc,char **argv){
    const char *shader=argc>1?argv[1]:"shaders/zfast_crt_geo.glsl";
    if(SDL_Init(SDL_INIT_VIDEO)<0){fprintf(stderr,"SDL init failed: %s\n",SDL_GetError());return 1;}report_renderer_drivers();
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_ES);SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,2);SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,0);
    SDL_Window *window=SDL_CreateWindow("PSO GPU diagnostic",SDL_WINDOWPOS_UNDEFINED,SDL_WINDOWPOS_UNDEFINED,320,240,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
    if(!window){fprintf(stderr,"GLES window unavailable: %s\n",SDL_GetError());SDL_Quit();return 2;}
    PsoGles *gles=pso_gles_create(window,shader,320,240);if(!gles){fprintf(stderr,"GLES presenter unavailable; software/Legacy backends remain usable\n");SDL_DestroyWindow(window);SDL_Quit();return 2;}
    SDL_Surface *surface=SDL_CreateRGBSurfaceWithFormat(0,320,240,32,SDL_PIXELFORMAT_RGBA32);
    if(!surface){fprintf(stderr,"Diagnostic surface unavailable: %s\n",SDL_GetError());pso_gles_destroy(gles);SDL_DestroyWindow(window);SDL_Quit();return 3;}
    SDL_FillRect(surface,NULL,SDL_MapRGBA(surface->format,32,80,96,255));Uint64 start=SDL_GetPerformanceCounter();
    for(int i=0;i<60;++i)if(!pso_gles_present(gles,surface,true,.2f,.1f)){fprintf(stderr,"Shader render failed\n");SDL_FreeSurface(surface);pso_gles_destroy(gles);SDL_DestroyWindow(window);SDL_Quit();return 3;}
    double milliseconds=1000.0*(SDL_GetPerformanceCounter()-start)/(double)SDL_GetPerformanceFrequency();
    PsoGlesDiagnostics info;if(!pso_gles_diagnostics(gles,&info)){fprintf(stderr,"GLES diagnostics query failed\n");SDL_FreeSurface(surface);pso_gles_destroy(gles);SDL_DestroyWindow(window);SDL_Quit();return 3;}
    printf("GL vendor: %s\nGL renderer: %s\nGL version: %s\nGLSL ES: %s\n",info.vendor,info.renderer,info.version,info.glsl_version);
    printf("Fragment high precision: %s\nMaximum texture size: %d\nTexture units: %d\nFramebuffer complete: %s\nShader compiled: %s\nShader rendered: %s\nMultipass rendered: %s\n",info.fragment_high_precision?"yes":"no",info.maximum_texture_size,info.texture_units,info.framebuffer_complete?"yes":"no",info.shader_compiled?"yes":"no",info.shader_rendered?"yes":"no",info.multipass_rendered?"yes":"no");
    printf("Basic shader presentation: %.2f ms for 60 frames\n",milliseconds);printf("EGL version: unavailable through SDL's GL abstraction\n");SDL_FreeSurface(surface);pso_gles_destroy(gles);SDL_DestroyWindow(window);SDL_Quit();return 0;
}
