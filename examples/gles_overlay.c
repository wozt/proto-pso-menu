#include <SDL.h>
#include <GLES2/gl2.h>
#include <pso_gles.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "../demo/benchmark_stats.h"

/* The example remains a host-owned scene. Benchmark timing includes upload,
 * compositing and swap, not an isolated GPU timer query. */
int main(int argc,char **argv){
    int smoke=0,frames=180,w=640,h=360,bench=0,vsync=0,status=1;
    for(int i=1;i<argc;++i){
        if(!strcmp(argv[i],"--smoke"))smoke=1;
        else if(!strcmp(argv[i],"--benchmark-frames")&&i+1<argc){bench=atoi(argv[++i]);if(bench<1||bench>100000)return 2;}
        else if(!strcmp(argv[i],"--benchmark-vsync")&&i+1<argc){const char *v=argv[++i];if(!strcmp(v,"on"))vsync=1;else if(strcmp(v,"off"))return 2;}
        else if(!strcmp(argv[i],"--resolution")&&i+1<argc){const char *v=argv[++i];if(!strcmp(v,"480p")){w=854;h=480;}else if(!strcmp(v,"720p")){w=1280;h=720;}else if(!strcmp(v,"1080p")){w=1920;h=1080;}else if(!strcmp(v,"1440p")){w=2560;h=1440;}else return 2;}
        else return 2;
    }
    if(smoke&&bench)return 2;
    if(SDL_Init(SDL_INIT_VIDEO)!=0)return 1;
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,0);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER,1);
    SDL_Window *window=SDL_CreateWindow("PSO GLES overlay",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,w,h,SDL_WINDOW_OPENGL|(bench?SDL_WINDOW_SHOWN:SDL_WINDOW_HIDDEN));
    PsoGles *gles=window?pso_gles_create(window,"shaders/zfast_crt_geo.glsl",w,h):NULL;
    SDL_Surface *ui=gles?SDL_CreateRGBSurfaceWithFormat(0,w,h,32,SDL_PIXELFORMAT_RGBA32):NULL;
    DemoBenchSample *samples=bench?calloc((size_t)bench,sizeof *samples):NULL;
    if(!ui||(bench&&!samples))goto cleanup;
    SDL_FillRect(ui,NULL,SDL_MapRGBA(ui->format,0,0,0,0));
    SDL_Rect panel={w*72/640,h*64/360,w*496/640,h*232/360},accent={w*92/640,h*92/360,w*456/640,h*4/360};
    SDL_FillRect(ui,&panel,SDL_MapRGBA(ui->format,8,38,60,180));
    SDL_FillRect(ui,&accent,SDL_MapRGBA(ui->format,64,210,255,230));
    bool sync_ok=!bench||SDL_GL_SetSwapInterval(vsync)==0;
    const char *sync=sync_ok?(vsync?"on":"off"):(vsync?"requested-on-unavailable":"requested-off-unavailable");
    PsoGlesDiagnostics diagnostics={0};
    bool known=pso_gles_diagnostics(gles,&diagnostics);
    frames=smoke?1:bench?bench+30:frames;
    Uint64 frequency=SDL_GetPerformanceFrequency();int count=0;
    for(int frame=0;frame<frames;frame++){
        Uint64 start=SDL_GetPerformanceCounter();
        int dw,dh;SDL_GL_GetDrawableSize(window,&dw,&dh);
        glViewport(0,0,dw,dh);glClearColor(.025f,.055f,.09f,1);glClear(GL_COLOR_BUFFER_BIT);
        Uint64 submit=SDL_GetPerformanceCounter();
        if(!pso_gles_composite_overlay(gles,ui,true,7,0))goto cleanup;
        SDL_GL_SwapWindow(window);
        Uint64 end=SDL_GetPerformanceCounter();
        if(bench&&frame>=30)samples[count++]=(DemoBenchSample){1000.0*(submit-start)/frequency,1000.0*(end-submit)/frequency,1000.0*(end-start)/frequency};
        SDL_Event event;while(SDL_PollEvent(&event))if(event.type==SDL_QUIT)goto cleanup;
    }
    if(bench)demo_bench_report(samples,count,"gles-overlay","static-host+rgba-ui","overlay",w,h,sync,known?diagnostics.renderer:"unknown");
    status=0;
cleanup:
    free(samples);SDL_FreeSurface(ui);pso_gles_destroy(gles);if(window)SDL_DestroyWindow(window);SDL_Quit();return status;
}
