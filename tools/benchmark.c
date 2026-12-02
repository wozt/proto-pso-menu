#include "pso_cyber.h"
#include <SDL_ttf.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct { const char *name; int width,height; } Resolution;
static const Resolution resolutions[]={
    {"480p",854,480},{"720p",1280,720},{"1080p",1920,1080},{"1440p",2560,1440}
};
static int run_one(const Resolution *resolution,int frames){
    SDL_Surface *surface=SDL_CreateRGBSurfaceWithFormat(0,resolution->width,resolution->height,32,SDL_PIXELFORMAT_RGBA32);
    if(!surface)return 1;
    SDL_Renderer *renderer=SDL_CreateSoftwareRenderer(surface);
    if(!renderer){SDL_FreeSurface(surface);return 1;}
    SDL_RenderSetLogicalSize(renderer,1920,1080);
    PsoCyber *cyber=pso_cyber_create(renderer,"/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf");
    if(!cyber){SDL_DestroyRenderer(renderer);SDL_FreeSurface(surface);return 1;}
    PsoCyberSettings settings=pso_cyber_defaults();
    pso_cyber_configure(cyber,&settings);
    pso_cyber_render(cyber,0.0); /* Geometry build is deliberately excluded. */
    Uint64 begin=SDL_GetPerformanceCounter();
    for(int frame=0;frame<frames;frame++)pso_cyber_render(cyber,(double)frame/60.0);
    Uint64 end=SDL_GetPerformanceCounter();
    PsoCyberStats stats={0};pso_cyber_stats(cyber,&stats);
    double milliseconds=1000.0*(double)(end-begin)/(double)SDL_GetPerformanceFrequency();
    printf("software,%s,%d,%.3f,%.3f,%u,%u,%zu,%u\n",resolution->name,frames,
           milliseconds,milliseconds/frames,stats.last_draw_calls,stats.last_glyph_draws,
           stats.cache_bytes,stats.geometry_rebuilds);
    pso_cyber_destroy(cyber);SDL_DestroyRenderer(renderer);SDL_FreeSurface(surface);return 0;
}
int main(int argc,char **argv){
    int frames=120;if(argc==3&&!strcmp(argv[1],"--frames")){frames=atoi(argv[2]);}
    else if(argc!=1){fprintf(stderr,"Usage: %s [--frames count]\n",argv[0]);return 2;}
    if(frames<1||frames>100000)return 2;
    if(SDL_Init(SDL_INIT_VIDEO)!=0||TTF_Init()!=0)return 1;
    puts("backend,resolution,frames,total_ms,cpu_ms_per_frame,draw_calls,glyph_draws,cache_bytes,geometry_rebuilds");
    int status=0;for(size_t i=0;i<sizeof resolutions/sizeof resolutions[0];i++)status|=run_one(&resolutions[i],frames);
    TTF_Quit();SDL_Quit();return status?1:0;
}
