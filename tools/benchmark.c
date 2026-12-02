#include "pso_cyber.h"
#include "psomenu.h"
#include <SDL_ttf.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { const char *name; int width,height; } Resolution;
typedef enum { MODE_CYBER, MODE_UI } Mode;
typedef enum { BACKEND_SOFTWARE, BACKEND_ACCELERATED } Backend;
static const Resolution resolutions[]={
    {"480p",854,480},{"720p",1280,720},{"1080p",1920,1080},{"1440p",2560,1440}
};

static void draw_ui(Pso *ui,double seconds,bool legacy_crt){
    static const char *const choices[]={"Software","Legacy","GLES2"};
    int selected=(int)seconds%3,amount=60;
    pso_crt(ui,legacy_crt?(PsoCrt){.35f,.015f,.12f}:(PsoCrt){0,0,0});
    pso_begin(ui,seconds);
    pso_panel(ui,(SDL_Rect){64,48,760,360},"BENCHMARK UI");
    pso_button(ui,(SDL_Rect){96,124,440,48},"Apply settings");
    pso_slider(ui,(SDL_Rect){96,184,620,48},"Intensity",&amount,0,100);
    pso_choice(ui,(SDL_Rect){96,244,620,48},"Renderer",choices,3,&selected);
    pso_text_wrapped(ui,(SDL_Rect){96,316,620,56},"Full UI measurement: panels, controls, text cache and Legacy CRT.",24,2);
    pso_end(ui);
}

static SDL_Renderer *make_renderer(const Resolution *resolution,Backend backend,SDL_Surface **surface,SDL_Window **window){
    *surface=NULL;*window=NULL;
    if(backend==BACKEND_SOFTWARE){
        *surface=SDL_CreateRGBSurfaceWithFormat(0,resolution->width,resolution->height,32,SDL_PIXELFORMAT_RGBA32);
        return *surface?SDL_CreateSoftwareRenderer(*surface):NULL;
    }
    *window=SDL_CreateWindow("pso-benchmark",SDL_WINDOWPOS_UNDEFINED,SDL_WINDOWPOS_UNDEFINED,resolution->width,resolution->height,SDL_WINDOW_HIDDEN);
    return *window?SDL_CreateRenderer(*window,-1,SDL_RENDERER_ACCELERATED):NULL;
}

static int run_one(const Resolution *resolution,int frames,Backend backend,Mode mode,bool legacy_crt){
    SDL_Surface *surface;SDL_Window *window;SDL_Renderer *renderer=make_renderer(resolution,backend,&surface,&window);
    if(!renderer){fprintf(stderr,"%s,%s unavailable\n",backend==BACKEND_SOFTWARE?"software":"accelerated",resolution->name);SDL_DestroyWindow(window);SDL_FreeSurface(surface);return backend==BACKEND_ACCELERATED?0:1;}
    SDL_RenderSetLogicalSize(renderer,1920,1080);
    PsoCyber *cyber=pso_cyber_create(renderer,"/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf");
    Pso *ui=mode==MODE_UI?pso_create(renderer,"/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",22):NULL;
    if(!cyber||(mode==MODE_UI&&!ui)){pso_destroy(ui);pso_cyber_destroy(cyber);SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);SDL_FreeSurface(surface);return 1;}
    PsoCyberSettings settings=pso_cyber_defaults();pso_cyber_configure(cyber,&settings);
    pso_cyber_render(cyber,0.0);if(ui)draw_ui(ui,0.0,legacy_crt);
    Uint64 begin=SDL_GetPerformanceCounter();
    for(int frame=0;frame<frames;frame++){double seconds=(double)frame/60.0;pso_cyber_render(cyber,seconds);if(ui)draw_ui(ui,seconds,legacy_crt);}
    Uint64 end=SDL_GetPerformanceCounter();PsoCyberStats stats={0};pso_cyber_stats(cyber,&stats);
    double milliseconds=1000.0*(double)(end-begin)/(double)SDL_GetPerformanceFrequency();
    printf("%s,%s,%s,%s,%d,%.3f,%.3f,%.2f,%u,%u,%zu,%u\n",backend==BACKEND_SOFTWARE?"software":"accelerated",mode==MODE_CYBER?"cyber":"ui",legacy_crt?"legacy-crt":"no-crt",resolution->name,frames,milliseconds,milliseconds/frames,1000.0*frames/milliseconds,stats.last_draw_calls,stats.last_glyph_draws,stats.cache_bytes,stats.geometry_rebuilds);
    pso_destroy(ui);pso_cyber_destroy(cyber);SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);SDL_FreeSurface(surface);return 0;
}

static int usage(const char *program){fprintf(stderr,"Usage: %s [--frames count] [--backend software|accelerated] [--mode cyber|ui] [--crt off|legacy]\n",program);return 2;}
int main(int argc,char **argv){
    int frames=120;Backend backend=BACKEND_SOFTWARE;Mode mode=MODE_CYBER;bool legacy_crt=false;
    for(int i=1;i<argc;i++){
        if(!strcmp(argv[i],"--frames")&&i+1<argc)frames=atoi(argv[++i]);
        else if(!strcmp(argv[i],"--backend")&&i+1<argc){const char *value=argv[++i];if(!strcmp(value,"software"))backend=BACKEND_SOFTWARE;else if(!strcmp(value,"accelerated"))backend=BACKEND_ACCELERATED;else return usage(argv[0]);}
        else if(!strcmp(argv[i],"--mode")&&i+1<argc){const char *value=argv[++i];if(!strcmp(value,"cyber"))mode=MODE_CYBER;else if(!strcmp(value,"ui"))mode=MODE_UI;else return usage(argv[0]);}
        else if(!strcmp(argv[i],"--crt")&&i+1<argc){const char *value=argv[++i];if(!strcmp(value,"off"))legacy_crt=false;else if(!strcmp(value,"legacy"))legacy_crt=true;else return usage(argv[0]);}
        else return usage(argv[0]);
    }
    if(frames<1||frames>100000)return usage(argv[0]);
    if(SDL_Init(SDL_INIT_VIDEO)!=0||TTF_Init()!=0)return 1;
    puts("backend,mode,crt,resolution,frames,total_ms,cpu_ms_per_frame,fps,cyber_draw_calls,glyph_draws,cache_bytes,geometry_rebuilds");
    int status=0;for(size_t i=0;i<sizeof resolutions/sizeof resolutions[0];i++)status|=run_one(&resolutions[i],frames,backend,mode,legacy_crt);
    TTF_Quit();SDL_Quit();return status?1:0;
}
