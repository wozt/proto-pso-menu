#include "pso_cyber.h"
#include "psomenu.h"
#include <SDL_ttf.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { const char *name; int width,height; } Resolution;
typedef enum { MODE_CYBER, MODE_UI } Mode;
typedef enum { BACKEND_SOFTWARE, BACKEND_ACCELERATED } Backend;
typedef struct { double cpu,present,frame; } Sample;
static const Resolution resolutions[]={
    {"480p",854,480},{"720p",1280,720},{"1080p",1920,1080},{"1440p",2560,1440}
};

static int compare_double(const void *left,const void *right){double a=*(const double *)left,b=*(const double *)right;return a<b?-1:a>b?1:0;}
static double percentile(const Sample *samples,int count,double fraction,int field){
    double *values=malloc((size_t)count*sizeof *values);if(!values)return 0;
    for(int i=0;i<count;i++)values[i]=field==0?samples[i].cpu:field==1?samples[i].present:samples[i].frame;
    qsort(values,(size_t)count,sizeof *values,compare_double);int index=(int)((count-1)*fraction+.5);double result=values[index];free(values);return result;
}
static void draw_ui(Pso *ui,double seconds,bool legacy_crt){
    static const char *const choices[]={"Software","Legacy","GLES2"};int selected=(int)seconds%3,amount=60;
    pso_crt(ui,legacy_crt?(PsoCrt){.35f,.015f,.12f}:(PsoCrt){0,0,0});pso_begin(ui,seconds);
    pso_panel(ui,(SDL_Rect){64,48,760,360},"BENCHMARK UI");pso_button(ui,(SDL_Rect){96,124,440,48},"Apply settings");
    pso_slider(ui,(SDL_Rect){96,184,620,48},"Intensity",&amount,0,100);pso_choice(ui,(SDL_Rect){96,244,620,48},"Renderer",choices,3,&selected);
    pso_text_wrapped(ui,(SDL_Rect){96,316,620,56},"Full UI measurement: panels, controls, text cache and Legacy CRT.",24,2);pso_end(ui);
}
static SDL_Renderer *make_renderer(const Resolution *resolution,Backend backend,bool vsync,SDL_Window **window){
    *window=SDL_CreateWindow("pso-benchmark",SDL_WINDOWPOS_UNDEFINED,SDL_WINDOWPOS_UNDEFINED,resolution->width,resolution->height,SDL_WINDOW_HIDDEN);
    if(!*window)return NULL;
    Uint32 flags=backend==BACKEND_SOFTWARE?SDL_RENDERER_SOFTWARE:SDL_RENDERER_ACCELERATED;if(vsync)flags|=SDL_RENDERER_PRESENTVSYNC;
    return SDL_CreateRenderer(*window,-1,flags);
}
static int run_one(const Resolution *resolution,int frames,int repetitions,Backend backend,Mode mode,bool legacy_crt,bool vsync){
    int total=frames*repetitions;Sample *samples=calloc((size_t)total,sizeof *samples);if(!samples)return 1;
    SDL_Window *window=NULL;SDL_Renderer *renderer=make_renderer(resolution,backend,vsync,&window);
    if(!renderer){fprintf(stderr,"%s,%s unavailable: %s\n",backend==BACKEND_SOFTWARE?"software":"accelerated",resolution->name,SDL_GetError());free(samples);SDL_DestroyWindow(window);return 1;}
    SDL_RenderSetLogicalSize(renderer,1920,1080);SDL_RendererInfo info={0};SDL_GetRendererInfo(renderer,&info);
    PsoCyber *cyber=pso_cyber_create(renderer,"/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf");Pso *ui=mode==MODE_UI?pso_create(renderer,"/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",22):NULL;
    if(!cyber||(mode==MODE_UI&&!ui)){pso_destroy(ui);pso_cyber_destroy(cyber);SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);free(samples);return 1;}
    PsoCyberSettings settings=pso_cyber_defaults();pso_cyber_configure(cyber,&settings);
    for(int warmup=0;warmup<30;warmup++){pso_cyber_render(cyber,(double)warmup/60.0);if(ui)draw_ui(ui,(double)warmup/60.0,legacy_crt);SDL_RenderPresent(renderer);}
    Uint64 frequency=SDL_GetPerformanceFrequency();double cpu_total=0,present_total=0,frame_total=0;
    for(int i=0;i<total;i++){
        Uint64 begin=SDL_GetPerformanceCounter();double seconds=(double)i/60.0;pso_cyber_render(cyber,seconds);if(ui)draw_ui(ui,seconds,legacy_crt);Uint64 submitted=SDL_GetPerformanceCounter();SDL_RenderPresent(renderer);Uint64 ended=SDL_GetPerformanceCounter();
        samples[i]=(Sample){1000.0*(submitted-begin)/frequency,1000.0*(ended-submitted)/frequency,1000.0*(ended-begin)/frequency};cpu_total+=samples[i].cpu;present_total+=samples[i].present;frame_total+=samples[i].frame;
    }
    PsoCyberStats stats={0};pso_cyber_stats(cyber,&stats);
    printf("%s,%s,%s,%s,%s,%s,%d,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.2f,%u,%u,%zu,%u\n",backend==BACKEND_SOFTWARE?"software":"accelerated",info.name?info.name:"unknown",mode==MODE_CYBER?"cyber":"ui",legacy_crt?"legacy-crt":"no-crt",vsync?"on":"off",resolution->name,frames,repetitions,cpu_total/total,present_total/total,frame_total/total,percentile(samples,total,.50,2),percentile(samples,total,.95,2),percentile(samples,total,.99,2),frame_total?1000.0*total/frame_total:0.0,stats.last_draw_calls,stats.last_glyph_draws,stats.cache_bytes,stats.geometry_rebuilds);
    free(samples);pso_destroy(ui);pso_cyber_destroy(cyber);SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);return 0;
}
static int usage(const char *program){fprintf(stderr,"Usage: %s [--frames count] [--repetitions count] [--backend software|accelerated] [--mode cyber|ui] [--crt off|legacy] [--vsync on|off] [--resolution 480p|720p|1080p|1440p|all]\n",program);return 2;}
int main(int argc,char **argv){
    int frames=120,repetitions=3;Backend backend=BACKEND_SOFTWARE;Mode mode=MODE_CYBER;bool legacy_crt=false,vsync=false;const char *only_resolution=NULL;
    for(int i=1;i<argc;i++){
        if(!strcmp(argv[i],"--frames")&&i+1<argc)frames=atoi(argv[++i]);
        else if(!strcmp(argv[i],"--repetitions")&&i+1<argc)repetitions=atoi(argv[++i]);
        else if(!strcmp(argv[i],"--backend")&&i+1<argc){const char *value=argv[++i];if(!strcmp(value,"software"))backend=BACKEND_SOFTWARE;else if(!strcmp(value,"accelerated"))backend=BACKEND_ACCELERATED;else return usage(argv[0]);}
        else if(!strcmp(argv[i],"--mode")&&i+1<argc){const char *value=argv[++i];if(!strcmp(value,"cyber"))mode=MODE_CYBER;else if(!strcmp(value,"ui"))mode=MODE_UI;else return usage(argv[0]);}
        else if(!strcmp(argv[i],"--crt")&&i+1<argc){const char *value=argv[++i];if(!strcmp(value,"off"))legacy_crt=false;else if(!strcmp(value,"legacy"))legacy_crt=true;else return usage(argv[0]);}
        else if(!strcmp(argv[i],"--vsync")&&i+1<argc){const char *value=argv[++i];if(!strcmp(value,"off"))vsync=false;else if(!strcmp(value,"on"))vsync=true;else return usage(argv[0]);}
        else if(!strcmp(argv[i],"--resolution")&&i+1<argc){only_resolution=argv[++i];if(!strcmp(only_resolution,"all"))only_resolution=NULL;}
        else return usage(argv[0]);
    }
    if(frames<1||frames>100000||repetitions<1||repetitions>100)return usage(argv[0]);
    if(SDL_Init(SDL_INIT_VIDEO)!=0||TTF_Init()!=0)return 1;
    puts("backend,renderer,mode,crt,vsync,resolution,frames,repetitions,cpu_submit_ms,present_ms,frame_mean_ms,frame_median_ms,frame_p95_ms,frame_p99_ms,measured_fps,cyber_draw_calls,glyph_draws,cache_bytes,geometry_rebuilds");
    int status=0,matched=0;for(size_t i=0;i<sizeof resolutions/sizeof resolutions[0];i++)if(!only_resolution||!strcmp(only_resolution,resolutions[i].name)){++matched;status|=run_one(&resolutions[i],frames,repetitions,backend,mode,legacy_crt,vsync);}if(!matched)status=2;
    TTF_Quit();SDL_Quit();return status?1:0;
}
