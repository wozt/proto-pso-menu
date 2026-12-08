#include "pso_native_window.h"
#include "menu.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <SDL_ttf.h>
#include "cyber_math.h"
#include "pso_cyber.h"
#include "frame_pacing.h"
#include "../presets/sweetspot_ui.h"
#include "benchmark_stats.h"

/* 0948: reference cyber background; independent of foreground and CRT. */
#if 0 /* Moved to the public PsoCyber component in src/cyber.c (0957). */
typedef struct {
    SDL_Texture *glyphs[36];
    int width[36],height[36];
} CyberGlyphs;
static void cyber_destroy(CyberGlyphs *g)
{
    for(int i=0;i<36;i++){SDL_DestroyTexture(g->glyphs[i]);g->glyphs[i]=NULL;}
}
static bool cyber_load_atlas(CyberGlyphs *g,SDL_Renderer *r,const char *path)
{
    SDL_Surface *bmp=SDL_LoadBMP(path);
    if(!bmp)return false;
    if(bmp->w!=192||bmp->h!=192){SDL_FreeSurface(bmp);return false;}
    SDL_Surface *src=SDL_ConvertSurfaceFormat(bmp,SDL_PIXELFORMAT_RGBA32,0);
    SDL_FreeSurface(bmp);
    if(!src)return false;
    if(SDL_LockSurface(src)<0){SDL_FreeSurface(src);return false;}
    bool ok=true;
    for(int i=0;i<36&&ok;i++){
        SDL_Surface *tile=SDL_CreateRGBSurfaceWithFormat(0,32,32,32,SDL_PIXELFORMAT_RGBA32);
        if(!tile){ok=false;break;}
        if(SDL_LockSurface(tile)<0){SDL_FreeSurface(tile);ok=false;break;}
        for(int y=0;y<32;y++){
            const Uint8 *in=(const Uint8 *)src->pixels+((i/6)*32+y)*src->pitch+(i%6)*32*4;
            Uint8 *out=(Uint8 *)tile->pixels+y*tile->pitch;
            for(int x=0;x<32;x++){
                out[x*4]=out[x*4+1]=out[x*4+2]=255;
                out[x*4+3]=in[x*4]; /* grayscale coverage, not opaque black */
            }
        }
        SDL_UnlockSurface(tile);
        g->glyphs[i]=SDL_CreateTextureFromSurface(r,tile);
        SDL_FreeSurface(tile);
        if(!g->glyphs[i]){ok=false;break;}
        SDL_SetTextureBlendMode(g->glyphs[i],SDL_BLENDMODE_BLEND);
        g->width[i]=g->height[i]=32;
    }
    SDL_UnlockSurface(src);SDL_FreeSurface(src);
    if(!ok)cyber_destroy(g);
    return ok;
}
static void cyber_init(CyberGlyphs *g,SDL_Renderer *r,const char *fallback)
{
    const char *path=SDL_getenv("PSO_GLYPH_FONT");
    TTF_Font *font=path&&*path?TTF_OpenFont(path,30):NULL;
    if(!font){
        if(path&&*path)fprintf(stderr,"[Cyber] Cannot open glyph font: %s\n",path);
        const char *atlas=SDL_getenv("PSO_GLYPH_ATLAS");
        char local[4096];char *pref=NULL;
        if(!atlas||!*atlas){
            pref=SDL_GetPrefPath("wozt","proto-pso-menu");
            if(pref){int n=SDL_snprintf(local,sizeof local,"%spso-glyph-reference-0948.bmp",pref);
                if(n>=0&&(size_t)n<sizeof local)atlas=local;}
        }
        bool loaded=atlas&&*atlas&&cyber_load_atlas(g,r,atlas);
        if(loaded)fprintf(stderr,"[Cyber] Reference glyph atlas loaded: %s\n",atlas);
        SDL_free(pref);
        if(loaded)return;
        fprintf(stderr,"[Cyber] Reference atlas unavailable; using Latin fallback\n");
        font=TTF_OpenFont(fallback,30);
    }
    if(!font)return;
    for(int i=0;i<36;i++){
        char c[2]={(char)(i<26?'A'+i:'0'+i-26),0};
        SDL_Surface *surface=TTF_RenderUTF8_Blended(font,c,(SDL_Color){255,255,255,255});
        if(surface){g->glyphs[i]=SDL_CreateTextureFromSurface(r,surface);SDL_FreeSurface(surface);}
        if(g->glyphs[i]){SDL_SetTextureBlendMode(g->glyphs[i],SDL_BLENDMODE_BLEND);SDL_QueryTexture(g->glyphs[i],NULL,NULL,&g->width[i],&g->height[i]);}
    }
    TTF_CloseFont(font);
}
static bool cyber_project(const PsoCyberSettings *q,float x,float y,SDL_Point *out)
{
    float px,py;if(!cyber_project_reference_fov(x,y,q->curvature,q->vertical_curvature,q->vertical_fov,&px,&py))return false;
    *out=(SDL_Point){(int)lroundf(px),(int)lroundf(py)};
    return true;
}
static bool cyber_project_float(const PsoCyberSettings *q,float x,float y,float *px,float *py)
{
    return cyber_project_reference_fov(x,y,q->curvature,q->vertical_curvature,q->vertical_fov,px,py);
}
static int cyber_index(char c){return c>='A'&&c<='Z'?c-'A':c>='0'&&c<='9'?26+c-'0':-1;}
static int cyber_glyph(int row,int col,uint32_t epoch,uint32_t seed,int messages)
{
    static const char *const text[]={"DISPLAY SYSTEM ONLINE","PIONEER 2 ACCESS RING","RAGOL TELEMETRY READY","WUP THINSERVER READY","CHIQ CALIBRATION MODE","HUNTERS GUILD","RGB FULL RANGE","PSO MENU SYSTEM"};
    if(messages && row%5==1){
        const char *msg=text[(unsigned)(row/5)%8];
        size_t pos=((size_t)col+(size_t)(epoch/12))%strlen(msg);
        int i=cyber_index(msg[pos]);if(i>=0)return i;
    }
    return (int)(cyber_hash(seed^cyber_hash(epoch))%36u);
}
/* Draw every half-pitch line, not merely half-pitch vertices on coarse lines.
 * Short polylines allow a gradual blue-grid attenuation at the perimeter. */
static void cyber_grid_line(SDL_Renderer *r,const SDL_Point *points,int count,int intensity,SDL_Color color)
{
    for(int i=0;i<count-1;i+=5){
        int end=i+5;if(end>=count)end=count-1;
        if(abs(points[i].x)>5000||abs(points[i].y)>5000||abs(points[end].x)>5000||abs(points[end].y)>5000)continue;
        const SDL_Point m=points[(i+end)/2];
        int a=(int)lroundf(intensity*2.55f*cyber_grid_visibility(m.x,m.y));
        if(a<=0)continue;
        SDL_SetRenderDrawColor(r,color.r,color.g,color.b,(Uint8)a);
        SDL_RenderDrawLines(r,points+i,end-i+1);
    }
}
static void cyber_draw_glyph(SDL_Renderer *r,SDL_Texture *tex,int w,int h,
                             float x,float y,const PsoCyberSettings *q,int alpha,SDL_Color tint)
{
    int cell=q->cell>=24&&q->cell<=80?q->cell:64;
    float glyph_scale=q->glyph_scale>=20&&q->glyph_scale<=100?q->glyph_scale/100.f:.45f;
    float gw=cell*glyph_scale,gh=gw;
    if(w>h)gh*=h/(float)w;else gw*=w/(float)h;
#if SDL_VERSION_ATLEAST(2,0,18)
    /* Project all four corners using exactly the lattice transform. This
       includes local scale, orientation and shear, not just centre/angle. */
    SDL_Vertex v[4];const float u[4]={0,1,1,0},t[4]={0,0,1,1};
    const SDL_Color color={tint.r,tint.g,tint.b,(Uint8)alpha};
    for(int i=0;i<4;i++){
        if(!cyber_project_float(q,x+(u[i]-.5f)*gw,y+(t[i]-.5f)*gh,&v[i].position.x,&v[i].position.y))return;
        v[i].color=color;v[i].tex_coord=(SDL_FPoint){u[i],t[i]};
    }
    const int indices[]={0,1,2,0,2,3};
    if(SDL_RenderGeometry(r,tex,v,4,indices,6)==0)return;
#endif
    /* SDL versions before 2.0.18: retain a local affine approximation. */
    float xx,xy,yx,yy;
    if(!cyber_reference_basis(x,y,q->curvature,q->vertical_curvature,q->vertical_fov,&xx,&xy,&yx,&yy))return;
    SDL_Point p;if(!cyber_project(q,x,y,&p))return;
    int dw=(int)lroundf(gw*hypotf(xx,xy)),dh=(int)lroundf(gh*hypotf(yx,yy));
    if(dw<1)dw=1;
    if(dh<1)dh=1;
    SDL_SetTextureColorMod(tex,tint.r,tint.g,tint.b);SDL_SetTextureAlphaMod(tex,(Uint8)alpha);
    SDL_RenderCopyEx(r,tex,NULL,&(SDL_Rect){p.x-dw/2,p.y-dh/2,dw,dh},atan2f(xy,xx)*57.2957795f,NULL,SDL_FLIP_NONE);
}
static void draw_cyber(SDL_Renderer *r,const DemoMenu *s,const CyberGlyphs *g,double seconds)
{
    const PsoCyberSettings *q=&s->cyber;
    int cell=q->cell>=24&&q->cell<=80?q->cell:64;
    const int ratio=2;
    float pitch=cell/(float)ratio;
    /* Signed indices anchor both lattices exactly at the screen centre.
       Overscan prevents holes in the corners for either curvature sign. */
    int gx=(int)ceilf(1440.f/pitch),gy=(int)ceilf(810.f/pitch);
    SDL_BlendMode blend;SDL_GetRenderDrawBlendMode(r,&blend);
    SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(r,s->cyber_background.r,s->cyber_background.g,s->cyber_background.b,255);SDL_RenderClear(r);
    SDL_Point line[513]; /* ratio 4 at cell 24 requires 481 horizontal points */
    for(int row=-gy;row<=gy;row++){
        float y=540.f+row*pitch;
        for(int i=-gx;i<=gx;i++)if(!cyber_project(q,960.f+i*pitch,y,&line[i+gx]))line[i+gx]=(SDL_Point){-9999,-9999};
        cyber_grid_line(r,line,2*gx+1,q->grid_intensity,s->cyber_grid);
    }
    for(int col=-gx;col<=gx;col++){
        float x=960.f+col*pitch;
        for(int i=-gy;i<=gy;i++)if(!cyber_project(q,x,540.f+i*pitch,&line[i+gy]))line[i+gy]=(SDL_Point){-9999,-9999};
        cyber_grid_line(r,line,2*gy+1,q->grid_intensity,s->cyber_grid);
    }
    if(q->glyphs){
        double cycle=fmod(seconds*1000.0/(q->refresh_ms>=60?q->refresh_ms:320),1048576.0);
        /* gx/gy count grid intervals; one glyph interval spans `ratio` of
           them.  Do not assume the historical 2:1 density here. */
        int glyph_gx=(gx+ratio-1)/ratio,glyph_gy=(gy+ratio-1)/ratio;
        for(int row=-glyph_gy;row<=glyph_gy;row++)for(int col=-glyph_gx;col<=glyph_gx;col++){
            float x=960.f+col*cell,y=540.f+row*cell;
            SDL_Point p;if(!cyber_project(q,x,y,&p))continue;
            if(p.x<-160||p.x>2080||p.y<-160||p.y>1240)continue;
            int ri=row+256,ci=col+256;
            uint32_t seed=cyber_hash((uint32_t)(ri*4096+ci+1));
            double t=cycle+(seed&65535u)/65536.0;
            uint32_t epoch=(uint32_t)floor(t);
            CyberPhase phase=cyber_phase(t-floor(t),q->hold_percent,q->blank_percent);
            int index=cyber_glyph(ri,ci,epoch+(uint32_t)phase.next,seed,q->messages);
            SDL_Texture *tex=g->glyphs[index];int w=g->width[index],h=g->height[index];
            if(!tex||w<=0||h<=0||phase.alpha<=0)continue;
            float visibility=cyber_visibility(p.x,p.y,q->center_visibility);
            int alpha=(int)lroundf(255.f*q->glyph_intensity/100.f*visibility*phase.alpha);
            if(alpha<=0)continue;
            cyber_draw_glyph(r,tex,w,h,x,y,q,alpha,s->cyber_glyph);
        }
    }
    SDL_SetRenderDrawBlendMode(r,blend);
}

#endif
static bool draw_pattern(SDL_Renderer *r, const DemoMenu *s,PsoCyber *cyber,PsoGles *gl,
                         double seconds,bool *gpu_cyber)
{
    if(gpu_cyber)*gpu_cyber=false;
    if(s->pattern==3&&gl){
        PsoCyberGrid grid={0};
        pso_cyber_configure(cyber,&s->cyber);
        pso_cyber_palette(cyber,&(PsoCyberPalette){s->cyber_background,s->cyber_grid,s->cyber_glyph});
        if(!pso_cyber_grid(cyber,&grid)||!pso_gles_cyber_begin(gl,&grid,s->cyber_background))return false;
        /* The GLES scene owns the opaque lattice and, when available, the
         * locally supplied PSO atlas.  Keep the font fallback in SDL: its
         * broader character set has no guaranteed atlas layout. */
        SDL_SetRenderDrawColor(r,0,0,0,0);SDL_RenderClear(r);
        PsoCyberGlyphBatch glyphs={0};
        if(!pso_cyber_glyph_batch(cyber,seconds,&glyphs)||!pso_gles_cyber_glyphs(gl,&glyphs))
            if(!pso_cyber_render_layers(cyber,seconds,PSO_CYBER_LAYER_GLYPHS))return false;
        if(gpu_cyber)*gpu_cyber=true;
    } else {
    SDL_SetRenderDrawColor(r,5,14,23,255);
    if (s->pattern==2) SDL_SetRenderDrawColor(r,0,0,0,255);
    SDL_RenderClear(r);
    if (s->pattern==0) {
        static const SDL_Color colors[]={
            {180,180,180,255},{180,180,0,255},{0,180,180,255},
            {0,180,0,255},{180,0,180,255},{180,0,0,255},{0,0,180,255}
        };
        for (int i=0;i<7;++i) {
            SDL_Color c=colors[i];
            SDL_SetRenderDrawColor(r,c.r,c.g,c.b,c.a);
            SDL_Rect b={i*1920/7,0,(i+1)*1920/7-i*1920/7,1080};
            SDL_RenderFillRect(r,&b);
        }
    }
    if(s->pattern==3){pso_cyber_configure(cyber,&s->cyber);pso_cyber_palette(cyber,&(PsoCyberPalette){s->cyber_background,s->cyber_grid,s->cyber_glyph});pso_cyber_render(cyber,seconds);}
    }
    if (s->grid) {
        SDL_SetRenderDrawColor(r,55,90,100,255);
        for (int x=0;x<1920;x+=64) SDL_RenderDrawLine(r,x,0,x,1080);
        for (int y=0;y<1080;y+=64) SDL_RenderDrawLine(r,0,y,1920,y);
    }
    return true;
}

static bool demo_file_path(char *out,size_t size,const char *path){
    if(!out||!size||!path||!*path)return false;
    FILE *file=fopen(path,"rb");if(!file)return false;fclose(file);
    return SDL_strlcpy(out,path,size)<size;
}
/* Returns true only for a locally supplied reference atlas. The tracked demo
 * atlas is intentionally never presented as original PSO content. */
static bool demo_select_glyph_atlas(char *original,size_t original_size){
    const char *configured=SDL_getenv("PSO_GLYPH_ATLAS");
    if(configured&&*configured)return demo_file_path(original,original_size,configured);
    char path[4096];
    if(demo_asset_path(path,sizeof path,"assets/local/pso-glyph-reference-0948.bmp")){
        if(SDL_setenv("PSO_GLYPH_ATLAS",path,0)==0){
            SDL_strlcpy(original,path,original_size);
            fprintf(stderr,"[Cyber] Local reference glyph atlas selected: %s\n",path);
            return true;
        }
        return false;
    }
    if(demo_asset_path(path,sizeof path,"assets/pso-glyph-demo-atlas.bmp")&&SDL_setenv("PSO_GLYPH_ATLAS",path,0)==0)
        fprintf(stderr,"[Cyber] Generated demo glyph atlas selected: %s\n",path);
    return false;
}

static bool demo_apply_cyber_glyph_set(PsoCyber *cyber,DemoMenu *menu)
{
    enum { DEMO_CYBER_GLYPH_ORIGINAL=-2, DEMO_CYBER_GLYPH_GENERATED=-1 };
    if(!cyber||!menu)return true;
    bool unicode=menu->cyber_glyph_set>=PSO_CYBER_GLYPH_SET_LATIN&&menu->cyber_glyph_set<PSO_CYBER_GLYPH_SET_COUNT;
    if(menu->cyber_glyph_applied==menu->cyber_glyph_set&&(!unicode||(menu->cyber_glyph_weight_applied==menu->cyber_glyph_weight&&menu->cyber_unicode_gain_applied==menu->cyber_unicode_gain)))return true;
    bool ok=false;char path[4096];
    if(menu->cyber_glyph_set==DEMO_CYBER_GLYPH_ORIGINAL){
        ok=menu->cyber_original_available&&pso_cyber_load_atlas(cyber,menu->cyber_original_atlas);
        menu->cyber_glyph_status=ok?"Local original atlas active":"Original atlas unavailable";
    }else if(menu->cyber_glyph_set==DEMO_CYBER_GLYPH_GENERATED){
        ok=demo_asset_path(path,sizeof path,"assets/pso-glyph-demo-atlas.bmp")&&pso_cyber_load_atlas(cyber,path);
        menu->cyber_glyph_status=ok?"Generated symbol atlas active":"Generated atlas unavailable";
    }else if(menu->cyber_glyph_set>=PSO_CYBER_GLYPH_SET_LATIN&&menu->cyber_glyph_set<PSO_CYBER_GLYPH_SET_COUNT){
        ok=demo_asset_path(path,sizeof path,"assets/fonts/Unifont-18.0.02.otf")&&
           pso_cyber_load_glyph_set_tuned(cyber,(PsoCyberGlyphSet)menu->cyber_glyph_set,path,menu->cyber_glyph_weight,menu->cyber_unicode_gain);
        menu->cyber_glyph_status=ok?"Unicode glyph set active":"Unicode font unavailable";
    }
    if(ok){menu->cyber_glyph_applied=menu->cyber_glyph_set;menu->cyber_glyph_weight_applied=menu->cyber_glyph_weight;menu->cyber_unicode_gain_applied=menu->cyber_unicode_gain;}
    return true; /* A bad optional source must never stop the demo. */
}

static SDL_Texture *create_gallery_image(SDL_Renderer *r)
{
    SDL_Surface *surface=SDL_CreateRGBSurfaceWithFormat(0,64,64,32,SDL_PIXELFORMAT_RGBA32);
    if (!surface) return NULL;
    Uint32 *pixels=(Uint32 *)surface->pixels;
    for (int y=0;y<64;++y) for (int x=0;x<64;++x) {
        bool light=((x/8+y/8)&1)==0;
        pixels[y*64+x]=SDL_MapRGBA(surface->format,light?64:18,light?166:74,light?200:95,255);
    }
    SDL_Texture *texture=SDL_CreateTextureFromSurface(r,surface);
    SDL_FreeSurface(surface);
    return texture;
}

typedef enum { BACKEND_AUTO, BACKEND_SOFTWARE, BACKEND_LEGACY, BACKEND_GLES } Backend;
typedef struct { int w,h; bool smoke,gl_smoke,tuned_smoke,fx_smoke; Backend backend; const char *font,*cyber_capture; int benchmark_frames,benchmark_scene,benchmark_limit,ui_scale; bool benchmark_vsync; } DemoArgs;
typedef struct { Uint64 samples[120],last_update; int count,next; } DemoFrameMeter;
typedef enum { GPU_PRIMARY, GPU_ALTERNATE, GPU_LLVMPIPE } DemoGpuChoice;

/* The bundled faces are deliberately opt-in: changing the default typeface
 * would alter the approved PSO presentation. "pso" is also opt-in because
 * Tahoma is a Microsoft font and must come from the user's local system. */
static bool demo_resolve_font(const char *requested,char *path,size_t path_size,
                              const char **font)
{
    struct DemoFont { const char *name,*asset; };
    static const struct DemoFont bundled[]={
        {"oxanium","assets/fonts/Oxanium-Variable.ttf"},
        {"rajdhani","assets/fonts/Rajdhani-Regular.ttf"},
        {"share-tech-mono","assets/fonts/ShareTechMono-Regular.ttf"},
    };
    if(!requested||!path||!font)return false;
    if(!strcmp(requested,"pso")){
        const char *tahoma=SDL_getenv("PSO_TAHOMA_FONT");
        if(!tahoma||!*tahoma){
            fprintf(stderr,"[Font] Blue Burst compatibility needs local Tahoma; set PSO_TAHOMA_FONT=/path/to/tahoma.ttf\n");
            return false;
        }
        *font=tahoma;
        return true;
    }
    for(size_t i=0;i<SDL_arraysize(bundled);i++)if(!strcmp(requested,bundled[i].name)){
        if(!demo_asset_path(path,path_size,bundled[i].asset)){
            fprintf(stderr,"[Font] Bundled font unavailable: %s\n",bundled[i].asset);
            return false;
        }
        *font=path;
        return true;
    }
    *font=requested;
    return true;
}

static void demo_gpu_select(DemoGpuChoice choice){
#ifdef __linux__
    /* Primary deliberately preserves the user's/display GPU selection. Mesa
     * uses DRI_PRIME=1 for the other GPU; on this desktop that is the iGPU,
     * while on a hybrid laptop it is normally the discrete GPU. */
    if(choice==GPU_PRIMARY){}
    else if(choice==GPU_ALTERNATE){SDL_setenv("DRI_PRIME","1",1);SDL_setenv("LIBGL_ALWAYS_SOFTWARE","0",1);}
    else {SDL_setenv("DRI_PRIME","0",1);SDL_setenv("LIBGL_ALWAYS_SOFTWARE","1",1);}
#else
    (void)choice;
#endif
}
static const char *demo_gpu_choice_name(DemoGpuChoice choice){
    static const char *const names[]={"primary hardware GPU","PRIME alternate GPU","Mesa llvmpipe"};
    return names[choice];
}
static bool demo_gles_is_integrated(PsoGles *gl){
    PsoGlesDiagnostics info={0};
    if(!pso_gles_diagnostics(gl,&info))return false;
    return strstr(info.renderer,"Radeon Graphics")||strstr(info.renderer,"Intel")||
           strstr(info.renderer,"Iris")||strstr(info.renderer,"UHD")||
           strstr(info.renderer,"Vega");
}
static const char *demo_gles_gpu_class(PsoGles *gl){return demo_gles_is_integrated(gl)?"integrated GPU":"dedicated GPU";}
static bool demo_gles_is_software(PsoGles *gl){
    PsoGlesDiagnostics info={0};
    return !pso_gles_diagnostics(gl,&info)||strstr(info.renderer,"llvmpipe")||
           strstr(info.renderer,"softpipe")||strstr(info.renderer,"swrast");
}

/* Keep this before text/terminal routing: zoom shortcuts are application
 * commands, never shell input. SDLK_EQUALS covers layouts where '+' requires
 * Shift, while keypad symbols cover both SDL keyboard mappings. */
static bool demo_ui_scale_shortcut(DemoMenu *menu,const SDL_Event *event)
{
    if(!menu||!event)return false;
    int next=menu->ui_scale;
    if(event->type==SDL_KEYDOWN&&!event->key.repeat&&(event->key.keysym.mod&KMOD_CTRL)){
        SDL_Keycode key=event->key.keysym.sym;
        SDL_Scancode code=event->key.keysym.scancode;
        if(key==SDLK_PLUS||key==SDLK_EQUALS||key==SDLK_KP_PLUS||code==SDL_SCANCODE_KP_PLUS)next+=10;
        else if(key==SDLK_MINUS||key==SDLK_KP_MINUS||code==SDL_SCANCODE_KP_MINUS)next-=10;
        else if(key==SDLK_0||key==SDLK_KP_0||code==SDL_SCANCODE_KP_0)next=100;
        else return false;
    }else if(event->type==SDL_MOUSEWHEEL&&(SDL_GetModState()&KMOD_CTRL)){
        int steps=event->wheel.y;
        if(event->wheel.direction==SDL_MOUSEWHEEL_FLIPPED)steps=-steps;
        if(!steps)return true;
        next+=steps>0?10:-10;
    }else return false;
    if(next<50)next=50;
    if(next>200)next=200;
    next=((next+5)/10)*10;
    if(next!=menu->ui_scale){menu->ui_scale=next;menu->ui_scale_dirty=true;menu->fps_dirty=true;}
    return true;
}

/* Keep this display-only preference out of V1–V10 SDK profiles. */
static void demo_fps_preference(DemoMenu *menu,bool save)
{
    if(!menu)return;
    char *base=SDL_GetPrefPath("wozt","proto-pso-menu");if(!base)return;
    char path[4096];int n=SDL_snprintf(path,sizeof path,"%spso-demo-preferences-v1",base);SDL_free(base);
    if(n<0||(size_t)n>=sizeof path)return;
    if(save){FILE *file=fopen(path,"w");if(!file)return;fputs("PSO_DEMO_PREFERENCES_V1\n",file);fprintf(file,"show_fps=%d\nframe_limit=%d\nui_scale=%d\npso_cursor=%d\ntheme_preset=%d\ncyber_glyph_set=%d\ncyber_glyph_weight=%d\ncyber_unicode_gain=%d\ndesktop_alpha=%d\ncustom_window=%d\n",menu->show_fps?1:0,menu->frame_limit,menu->ui_scale,menu->pso_cursor?1:0,menu->theme_preset,menu->cyber_glyph_set,menu->cyber_glyph_weight,menu->cyber_unicode_gain,menu->desktop_alpha?1:0,menu->custom_window?1:0);fclose(file);return;}
    FILE *file=fopen(path,"r");if(!file)return;char header[64],line[64];
    if(fgets(header,sizeof header,file)&&!strcmp(header,"PSO_DEMO_PREFERENCES_V1\n"))while(fgets(line,sizeof line,file)){if(!strncmp(line,"show_fps=",9))menu->show_fps=line[9]!='0';else if(!strcmp(line,"desktop_alpha=1\n"))menu->desktop_alpha=true;else if(!strcmp(line,"desktop_alpha=0\n"))menu->desktop_alpha=false;else if(!strcmp(line,"custom_window=1\n"))menu->custom_window=true;else if(!strcmp(line,"custom_window=0\n"))menu->custom_window=false;else if(!strncmp(line,"frame_limit=",12)){int value=atoi(line+12);if(value>=0&&value<=4)menu->frame_limit=value;}else if(!strncmp(line,"ui_scale=",9)){int value=atoi(line+9);if(value>=50&&value<=200&&value%10==0)menu->ui_scale=value;}else if(!strncmp(line,"pso_cursor=",11))menu->pso_cursor=line[11]!='0';else if(!strncmp(line,"theme_preset=",13)){int value=atoi(line+13);if(value>=0&&value<15){menu->theme_preset=value;menu->theme_applied=-1;}}else if(!strncmp(line,"cyber_glyph_set=",16)){int value=atoi(line+16);if(value>=-2&&value<PSO_CYBER_GLYPH_SET_COUNT)menu->cyber_glyph_set=value;}else if(!strncmp(line,"cyber_glyph_weight=",20)){int value=atoi(line+20);if(value>=0&&value<=100)menu->cyber_glyph_weight=value;}else if(!strncmp(line,"cyber_unicode_gain=",19)){int value=atoi(line+19);if(value>=100&&value<=300)menu->cyber_unicode_gain=value;}}
    fclose(file);
}
static void demo_fps_sample(DemoMenu *menu,DemoFrameMeter *meter,Uint64 elapsed,Uint64 now,Uint64 frequency)
{
    if(!menu||!meter||!frequency)return;
    meter->samples[meter->next++%SDL_arraysize(meter->samples)]=elapsed;
    if(meter->count<(int)SDL_arraysize(meter->samples))++meter->count;
    if(!meter->last_update||now-meter->last_update>=frequency/2){
        Uint64 total=0;for(int i=0;i<meter->count;i++)total+=meter->samples[i];
        double average=meter->count?(double)total/(double)meter->count:0.0;
        menu->frame_ms_display=1000.0*average/(double)frequency;
        menu->fps_display=average?(double)frequency/average:0.0;
        meter->last_update=now;
    }
}
static int demo_frame_limit_target(const DemoMenu *menu)
{
    return menu?demo_frame_limit_target_for(menu->frame_limit,menu->vsync_active):0;
}
static void demo_frame_pace(Uint64 frame_begin,Uint64 frequency,int target_fps)
{
    if(!frequency||target_fps<=0)return;
    Uint64 budget=frequency/(Uint64)target_fps;if(!budget)return;
    for(;;){
        Uint64 elapsed=SDL_GetPerformanceCounter()-frame_begin;
        if(elapsed>=budget)return;
        Uint32 sleep=demo_frame_coarse_sleep_ms(budget-elapsed,frequency);
        if(!sleep)break;
        SDL_Delay(sleep);
    }
    /* A bounded final spin avoids the scheduler rounding a 1 ms sleep to two
     * or more milliseconds. It is at most the final ~2 ms of capped frames. */
    while(SDL_GetPerformanceCounter()-frame_begin<budget){}
}
static bool demo_set_vsync(SDL_Renderer *renderer,PsoGles *gl,bool enabled)
{
    if(gl)return SDL_GL_SetSwapInterval(enabled?1:0)==0;
#if SDL_VERSION_ATLEAST(2,0,18)
    return SDL_RenderSetVSync(renderer,enabled?1:0)==0;
#else
    (void)renderer;(void)enabled;return false;
#endif
}
static void demo_apply_frame_limit(DemoMenu *menu,SDL_Renderer *renderer,PsoGles *gl)
{
    if(!menu)return;
    bool wants_vsync=menu->frame_limit==4;
    bool configured=demo_set_vsync(renderer,gl,wants_vsync);menu->vsync_active=wants_vsync&&configured;
    if(wants_vsync)menu->frame_pacing_status=menu->vsync_active?"VSync active":"VSync unavailable; 60 FPS fallback";
    else if(menu->frame_limit==3)menu->frame_pacing_status=configured?"Unlimited":"Unlimited (VSync disable unavailable)";
    else {static const char *const labels[]={"30 FPS software limiter","60 FPS software limiter","120 FPS software limiter"};menu->frame_pacing_status=configured?labels[menu->frame_limit]:"VSync disable unavailable; software limiter active";}
}
static int parse_args(int argc,char **argv,DemoArgs *a)
{
    *a=(DemoArgs){.w=1920,.h=1080,.backend=BACKEND_AUTO,.font=PSO_SS_FONT_PATH};
    bool font_set=false;
    for(int i=1;i<argc;i++){
        const char *arg=argv[i],*res=NULL;
        if(!strcmp(arg,"--help")||!strcmp(arg,"-h"))return 1;
        if(!strcmp(arg,"--resolution")||!strcmp(arg,"-r")){
            if(++i>=argc)return -1;
            res=argv[i];
        }else if(!strncmp(arg,"--resolution=",13))res=arg+13;
        else if(!strcmp(arg,"--480p")||!strcmp(arg,"--720p")||!strcmp(arg,"--1080p")||!strcmp(arg,"--1440p"))res=arg+2;
        else if(!strcmp(arg,"--smoke"))a->smoke=true;
        else if(!strcmp(arg,"--ui-scale")){
            if(++i>=argc)return -1;
            char *end=NULL;long n=strtol(argv[i],&end,10);if(!end||*end||n<50||n>200||n%10)return -1;
            a->ui_scale=(int)n;
        }
        else if(!strcmp(arg,"--gl-smoke"))a->gl_smoke=true;
        else if(!strcmp(arg,"--gl-tuned-smoke"))a->tuned_smoke=true;
        else if(!strcmp(arg,"--gl-fx-smoke"))a->fx_smoke=true;
        else if(!strcmp(arg,"--benchmark-frames")){
            if(++i>=argc)return -1;
            char *end=NULL;long n=strtol(argv[i],&end,10);if(!end||*end||n<1||n>100000)return -1;
            a->benchmark_frames=(int)n;
        }
        else if(!strcmp(arg,"--benchmark-vsync")){
            if(++i>=argc)return -1;
            if(!strcmp(argv[i],"on"))a->benchmark_vsync=true;
            else if(strcmp(argv[i],"off"))return -1;
        }
        else if(!strcmp(arg,"--benchmark-limit")){
            if(++i>=argc)return -1;
            char *end=NULL;long n=strtol(argv[i],&end,10);
            if(!end||*end||(n!=30&&n!=60&&n!=120))return -1;
            a->benchmark_limit=(int)n;
        }
        else if(!strcmp(arg,"--benchmark-scene")){
            if(++i>=argc)return -1;
            if(!strcmp(argv[i],"ui-cyber"))a->benchmark_scene=0;
            else if(!strcmp(argv[i],"ui"))a->benchmark_scene=1;
            else if(!strcmp(argv[i],"cyber"))a->benchmark_scene=2;
            else return -1;
        }
        else if(!strcmp(arg,"--cyber-capture")){if(++i>=argc)return -1;a->cyber_capture=argv[i];}
        else if(!strcmp(arg,"--backend")||!strncmp(arg,"--backend=",10)) {
            const char *b=arg[9]=='='?arg+10:(++i<argc?argv[i]:NULL);
            if(!b)return -1;
            if(!strcmp(b,"auto"))a->backend=BACKEND_AUTO;
            else if(!strcmp(b,"software"))a->backend=BACKEND_SOFTWARE;
            else if(!strcmp(b,"legacy"))a->backend=BACKEND_LEGACY;
            else if(!strcmp(b,"gles"))a->backend=BACKEND_GLES;
            else return -1;
        }
        else if(!strcmp(arg,"--font")){
            if(++i>=argc||font_set)return -1;
            a->font=argv[i];font_set=true;
        }
        else if(!strncmp(arg,"--font=",7)){
            if(font_set||!arg[7])return -1;
            a->font=arg+7;font_set=true;
        }
        else if(arg[0]!='-'&&!font_set){a->font=arg;font_set=true;}
        else return -1;
        if(res){
            if(!strcmp(res,"480p")||!strcmp(res,"480")){a->w=854;a->h=480;}
            else if(!strcmp(res,"720p")||!strcmp(res,"720")){a->w=1280;a->h=720;}
            else if(!strcmp(res,"1080p")||!strcmp(res,"1080")){a->w=1920;a->h=1080;}
            else if(!strcmp(res,"1440p")||!strcmp(res,"1440")){a->w=2560;a->h=1440;}
            else return -1;
        }
    }
    if(a->smoke+a->gl_smoke+a->tuned_smoke+a->fx_smoke>1)return -1;
    if(a->benchmark_frames&&(a->smoke||a->cyber_capture))return -1;
    if(a->benchmark_frames&&(a->gl_smoke||a->tuned_smoke||a->fx_smoke)&&a->benchmark_scene==2)return -1;
    return 0;
}
int main(int argc, char **argv)
{
    DemoArgs args;
    int parsed=parse_args(argc,argv,&args);
    if(parsed){
        fprintf(parsed>0?stdout:stderr,"Usage: %s [--backend auto|software|legacy|gles] [--resolution 480p|720p|1080p|1440p] [--ui-scale 50..200] [--cyber-capture file.bmp] [--smoke|--gl-smoke|--gl-tuned-smoke|--gl-fx-smoke] [--benchmark-frames N] [--benchmark-vsync on|off] [--benchmark-limit 30|60|120] [--benchmark-scene ui-cyber|ui|cyber] [--font oxanium|rajdhani|share-tech-mono|pso|font.ttf]\n",argv[0]);
        return parsed>0?0:2;
    }
    bool smoke=args.smoke,gl_smoke=args.gl_smoke,tuned_smoke=args.tuned_smoke,fx_smoke=args.fx_smoke,capture=args.cyber_capture!=NULL;
    char resolved_font[4096];
    const char *font=NULL;
    if(!demo_resolve_font(args.font,resolved_font,sizeof resolved_font,&font))return 1;
    fprintf(stderr,"[Display] Native render target: %dx%d (logical UI 1920x1080)\n",args.w,args.h);
    SDL_Window *w=NULL;
    PsoNativeWindow native={0};PsoWindowMemory window_memory={0};
    SDL_Renderer *r=NULL;
    SDL_Surface *surface=NULL;
    SDL_Renderer *ui_renderer=NULL;
    SDL_Surface *ui_surface=NULL;
    SDL_Texture *ui_cache=NULL;
    PsoGles *gl=NULL;
    PsoPostFx *legacy_fx=NULL;
    Pso *p=NULL;
    SDL_Texture *gallery_image=NULL;
    PsoImageCache *images=NULL;
    PsoCyber *cyber=NULL;
    SDL_GameController *pad=NULL;
    DemoMenu s={0};
    bool menu_ready=false;
    char original_shader[4096];
    int status=1;
    DemoBenchSample *bench_samples=NULL;int bench_count=0,bench_frame=0;
    const char *bench_sync="off";
    bool desktop_candidate=!smoke&&!gl_smoke&&!tuned_smoke&&!fx_smoke&&!capture&&!args.benchmark_frames;
    if(desktop_candidate)pso_desktop_alpha_init_hints();
    if (SDL_Init(SDL_INIT_VIDEO|SDL_INIT_GAMECONTROLLER)<0) {
        fprintf(stderr,"SDL initialization failed: %s\n",SDL_GetError());
        return 1;
    }
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,0);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER,1);
    bool legacy=args.backend==BACKEND_LEGACY;
    bool wants_gl=!smoke&&!capture&&!legacy&&args.backend!=BACKEND_SOFTWARE;
    bool alpha_requested=wants_gl&&desktop_candidate&&pso_desktop_alpha_prepare();
    SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE,alpha_requested?8:0);
    if (!demo_asset_path(original_shader,sizeof original_shader,alpha_requested?"shaders/zfast_crt_geo_alpha.glsl":"shaders/zfast_crt_geo.glsl")) goto cleanup;
    if (!wants_gl) {
        w=SDL_CreateWindow("PSO Menu Prototype",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,
                           args.w,args.h,SDL_WINDOW_RESIZABLE|SDL_WINDOW_ALLOW_HIGHDPI);
        if(!w)goto cleanup;
        r=SDL_CreateRenderer(w,-1,SDL_RENDERER_SOFTWARE);
    } else {
        retry_demo_gles: ;
        int attempts=args.backend==BACKEND_AUTO?3:1;
        for(int attempt=0;attempt<attempts&&!r;attempt++){
            DemoGpuChoice choice=(DemoGpuChoice)attempt;
            if(args.backend==BACKEND_AUTO)demo_gpu_select(choice);
            w=SDL_CreateWindow("PSO Menu Prototype",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,
                               args.w,args.h,SDL_WINDOW_RESIZABLE|SDL_WINDOW_ALLOW_HIGHDPI|SDL_WINDOW_OPENGL);
            if(!w)continue;
            gl=pso_gles_create(w,original_shader,args.w,args.h);
            if(gl&&args.backend==BACKEND_AUTO&&choice!=GPU_LLVMPIPE&&demo_gles_is_software(gl)){
                fprintf(stderr,"[Backend] %s resolved to software; trying next fallback\n",demo_gpu_choice_name(choice));
                pso_gles_destroy(gl);gl=NULL;
            }
            if(gl&&args.backend==BACKEND_AUTO&&choice==GPU_PRIMARY&&demo_gles_is_integrated(gl)){
                fprintf(stderr,"[Backend] primary renderer is integrated; checking PRIME alternate GPU\n");
                pso_gles_destroy(gl);gl=NULL;
            }
            if(gl){
                surface=SDL_CreateRGBSurfaceWithFormat(0,args.w,args.h,32,SDL_PIXELFORMAT_RGBA32);
                if(surface)r=SDL_CreateSoftwareRenderer(surface);
                if(r){
                    fprintf(stderr,"[Backend] GLES selected: %s (%s)\n",args.backend==BACKEND_AUTO?(choice==GPU_LLVMPIPE?"software GLES":demo_gles_gpu_class(gl)):"requested renderer",args.backend==BACKEND_AUTO?demo_gpu_choice_name(choice):"explicit backend");
                    break;
                }
                SDL_FreeSurface(surface);surface=NULL;pso_gles_destroy(gl);gl=NULL;
            }
            SDL_DestroyWindow(w);w=NULL;
        }
        if(!r&&alpha_requested){
            alpha_requested=false;pso_desktop_alpha_reset();
            if(!demo_asset_path(original_shader,sizeof original_shader,"shaders/zfast_crt_geo.glsl"))goto cleanup;
            goto retry_demo_gles;
        }
        if(!r){
            if (args.gl_smoke||args.tuned_smoke||args.fx_smoke||(args.benchmark_frames&&args.backend==BACKEND_GLES)) goto cleanup;
            fprintf(stderr,"[Backend] GLES unavailable; falling back to SDL Software\n");
            w=SDL_CreateWindow("PSO Menu Prototype",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,
                               args.w,args.h,SDL_WINDOW_RESIZABLE|SDL_WINDOW_ALLOW_HIGHDPI);
            if(w)r=SDL_CreateRenderer(w,-1,SDL_RENDERER_SOFTWARE);
        }
    }
    if (!r || SDL_RenderSetLogicalSize(r,1920,1080)<0) goto cleanup;
    if(gl){
        ui_surface=SDL_CreateRGBSurfaceWithFormat(0,args.w,args.h,32,SDL_PIXELFORMAT_RGBA32);
        ui_renderer=ui_surface?SDL_CreateSoftwareRenderer(ui_surface):NULL;
        if(!ui_renderer||SDL_RenderSetLogicalSize(ui_renderer,1920,1080)<0)goto cleanup;
        ui_cache=SDL_CreateTexture(r,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STATIC,args.w,args.h);
        if(!ui_cache)goto cleanup;
        SDL_SetTextureBlendMode(ui_cache,SDL_BLENDMODE_BLEND);
    }else ui_renderer=r;
    p=pso_create(ui_renderer,font,PSO_SS_FONT_SIZE);
    if (!p) goto cleanup;
    PsoInput input;
    pso_input_init(&input,NULL);
    for (int i=0;i<SDL_NumJoysticks()&&!pad;++i)
        if (SDL_IsGameController(i)) pad=SDL_GameControllerOpen(i);

    demo_menu_init(&s,gl!=NULL||legacy);s.input_adapter=&input;if(!smoke&&!gl_smoke&&!tuned_smoke&&!fx_smoke&&!capture&&!args.benchmark_frames)demo_fps_preference(&s,false);if(args.ui_scale)s.ui_scale=args.ui_scale;
    menu_ready=true;
    demo_menu_capabilities(&s,gl);
    s.desktop_alpha_available=gl&&alpha_requested&&pso_desktop_alpha_check(w);
    if(alpha_requested&&!s.desktop_alpha_available)fprintf(stderr,"[Desktop alpha] Window verification failed; transparency disabled\n");
    pso_native_window_init(&native,w,1920,1080);
    if(desktop_candidate)pso_window_memory_open(&window_memory,w,"wozt","proto-pso-menu");
    gallery_image=create_gallery_image(ui_renderer);
    char control_path[4096];
    if(demo_asset_path(control_path,sizeof control_path,"assets/controls/kenney/README.md")){char *slash=strrchr(control_path,'/');if(slash){*slash=0;s.control_icons=pso_control_icons_create(ui_renderer,control_path);}}
    s.cyber_original_available=demo_select_glyph_atlas(s.cyber_original_atlas,sizeof s.cyber_original_atlas);
    cyber=pso_cyber_create(r,font);
    if(!cyber)goto cleanup;
    if(s.cyber_glyph_set<-2||s.cyber_glyph_set>=PSO_CYBER_GLYPH_SET_COUNT)s.cyber_glyph_set=s.cyber_original_available?-2:-1;
    if(s.cyber_glyph_set==-2&&!s.cyber_original_available)s.cyber_glyph_set=-1;
    s.cyber_glyph_applied=-99;
    s.cyber_glyph_weight_applied=-1;s.cyber_unicode_gain_applied=-1;
    s.cyber_glyph_status=s.cyber_original_available?"Local original atlas active":"Generated symbol atlas active";
    demo_menu_set_gallery_image(&s,gallery_image);
    images=pso_image_cache_create(ui_renderer,16);
    char image_path[4096];const char *custom_image=SDL_getenv("PSO_DEMO_PNG");
    const char *image_file=(custom_image&&*custom_image)?custom_image:NULL;
    if(!image_file&&demo_asset_path(image_path,sizeof image_path,"assets/pso-demo-icon.png"))image_file=image_path;
    if(!image_file){
        char *base=SDL_GetBasePath();
        if(base){int n=snprintf(image_path,sizeof image_path,"%spso-demo-icon.png",base);
            if(n>=0&&(size_t)n<sizeof image_path){FILE *f=fopen(image_path,"rb");if(f){fclose(f);image_file=image_path;}}
            SDL_free(base);}
    }
    if(!pso_png_available()) {
        s.png_status="PNG disabled; fallback";
        fprintf(stderr,"[Images] PNG decoder disabled at build time\n");
    } else if(!images) {
        s.png_status="Image cache allocation failed";
        fprintf(stderr,"[Images] Cannot allocate image cache\n");
    } else if(!image_file) {
        s.png_status="PNG asset not found";
        fprintf(stderr,"[Images] Cannot locate assets/pso-demo-icon.png\n");
    } else {
        const char *path=image_file;
        SDL_ClearError();
        s.png_image=pso_image_cache_get(images,path);
        fprintf(stderr,"[Images] %s: %s%s\n",path,s.png_image?"PNG loaded":"PNG load failed: ",s.png_image?"":SDL_GetError());
        s.png_status=s.png_image?"PNG loaded":"PNG load failed (see terminal)";
    }
    if (!demo_sweetspot(&s,gl!=NULL||legacy)) {
        fprintf(stderr,"[Preset] Cannot load canonical Sweet Spot\n");
        goto cleanup;
    }
    if(capture){s.pattern=3;s.grid=false;}
    if(legacy) { s.crt=true;legacy_fx=pso_post_create(r,1920,1080);if(!legacy_fx)fprintf(stderr,"[Backend] Legacy CRT unavailable; drawing unfiltered UI\n"); }
    s.render_height=args.h;
    demo_apply_frame_limit(&s,r,gl);
    /* Smoke tests must remain deterministic and ignore user configuration. */
    if (tuned_smoke || fx_smoke) {
        if (!demo_menu_profile(&s,gl,true)) goto cleanup;
    } else if (gl_smoke) {
        /* `--gl-smoke` validates the byte-preserved original path. */
        s.tuned=false;
    } else if (!gl_smoke && !smoke && !args.benchmark_frames) {
        /* V1 does not store the profile flag; retain the Tunable default. */
        s.tuned = true;
        bool loaded = demo_preset_startup(&s);
        /* V2 restores the requested profile, even when CRT is disabled. */
        bool profile_ok = !s.tuned || demo_menu_profile(&s,gl,s.tuned);
        if (loaded) {
            s.preset_status = profile_ok ? "Configuration loaded" : "Loaded; original fallback";
            fprintf(stderr,"[Preset] %s\n",s.preset_status);
        } else {
            s.preset_status = "Using Sweet Spot defaults";
            fprintf(stderr,"[Preset] No valid saved configuration; using defaults\n");
        }
    }
    if(fx_smoke){s.fx.bloom=30;s.fx.persistence=40;s.fx.halation=20;s.fx.noise=10;s.fx.rgb=20;s.fx.glow=10;s.fx.sync=10;s.fx.ghost=10;s.fx.bleed=10;s.fx.flicker=2;s.fx.ambient=10;s.fx.reflection=10;s.fx.mask=10;s.fx.interlace=10;s.fx.roll=10;s.fx.breathing=10;s.fx.dropout=10;}
    if(args.benchmark_frames){
        if((gl_smoke||tuned_smoke||fx_smoke)&&!gl)goto cleanup;
        if(legacy&&!legacy_fx)goto cleanup;
        bench_samples=calloc((size_t)args.benchmark_frames,sizeof *bench_samples);if(!bench_samples)goto cleanup;
        s.visible=args.benchmark_scene!=2;s.pattern=args.benchmark_scene==1?2:3;s.grid=false;s.show_fps=false;
        s.crt=legacy||gl_smoke||tuned_smoke||fx_smoke;
        if(!fx_smoke)pso_retro_defaults(&s.fx);
        s.frame_limit=3;
        bool installed=demo_set_vsync(r,gl,args.benchmark_vsync);
        bench_sync=installed?(args.benchmark_vsync?"on":"off"):(args.benchmark_vsync?"requested-on-unavailable":"requested-off-unavailable");
    }
    int frames=0;
    DemoFrameMeter frame_meter={0};
    Uint64 frame_frequency=SDL_GetPerformanceFrequency();
    bool text_input_started=false;
    bool ui_cache_dirty=true;
    double ui_cache_at=0.0;
    while (s.run) {
        Uint64 frame_begin=SDL_GetPerformanceCounter();
        bool want_native=desktop_candidate&&(s.custom_window||(s.desktop_alpha&&s.desktop_alpha_available));
        PsoGlesTuning native_tuning=demo_menu_tuning(&s);
        bool native_crt=gl&&s.crt&&s.visible;
        bool native_gpu=gl!=NULL;
        pso_native_window_contour(&native,native_crt,s.tuned?native_tuning.warp_x:.0276f,s.tuned?native_tuning.warp_y:.0414f,s.tuned?native_tuning.corner:.0001f,native_gpu);
        pso_gles_native_frame(gl,want_native&&native_crt&&native_gpu?(float)native.frame_width/native.canvas_h:0.f);
        if(want_native!=native.active){if(pso_native_window_set(&native,want_native))ui_cache_dirty=true;else if(s.custom_window){s.custom_window=false;s.fps_dirty=true;}}
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if(native.active){if(e.type!=SDL_WINDOWEVENT||e.window.event!=SDL_WINDOWEVENT_MOVED)ui_cache_dirty=true;if(pso_native_window_event(&native,&e,&s.run)){s.cursor_point=(SDL_Point){-1,-1};pso_pointer(p,-1,-1,false);continue;}}
            if(gl&&e.type!=SDL_WINDOWEVENT)ui_cache_dirty=true;
            if(args.benchmark_frames){if(e.type==SDL_QUIT)s.run=false;continue;}
            if (e.type==SDL_QUIT) s.run=false;
            else if(s.visible&&demo_ui_scale_shortcut(&s,&e)) {
                /* Consumed before virtual keyboard and PTY routing. */
            }
            else if(s.visible&&s.binding_capture&&e.type==SDL_KEYDOWN&&!e.key.repeat){
                SDL_Keycode key=e.key.keysym.sym;
                if(key==SDLK_F4)s.binding_status="Capture cancelled";
                else if(key==SDLK_F1||key==SDLK_F2||key==SDLK_F3)s.binding_status="Reserved application key";
                else s.binding_status=pso_input_rebind(&input,(PsoAction)s.binding_action,key)?"Binding updated":"Key already assigned or invalid";
                s.binding_capture=false;PsoInputBindings bindings=input.bindings;pso_input_init(&input,&bindings);
            }
            else if(s.visible&&s.binding_capture_controller&&e.type==SDL_CONTROLLERBUTTONDOWN){
                s.binding_status=pso_input_rebind_controller(&input,(PsoAction)s.binding_action,(SDL_GameControllerButton)e.cbutton.button)?"Controller binding updated":"Button already assigned or invalid";
                s.binding_capture_controller=false;
            }
            else if (s.visible && demo_menu_text_event(&s,&e)) {
                /* Text fields consume committed text, IME composition and
                 * conventional editing keys before they reach navigation. */
            }
            else if(e.type==SDL_WINDOWEVENT&&e.window.event==SDL_WINDOWEVENT_LEAVE) {
                pso_pointer(p,-1,-1,false);
            } else if (e.type==SDL_KEYDOWN&&!e.key.repeat&&e.key.keysym.sym==SDLK_F1) {
                s.visible=!s.visible;
            } else if (e.type==SDL_KEYDOWN&&!e.key.repeat&&e.key.keysym.sym==SDLK_F2) {
                s.crt=(gl||legacy)&&!s.crt;
                fprintf(stderr,"[CRT] %s\n",s.crt?"ON":"OFF");
            } else if (e.type==SDL_KEYDOWN&&!e.key.repeat&&e.key.keysym.sym==SDLK_F3) {
                demo_menu_profile(&s,gl,!s.tuned);
            } else if (s.visible&&(e.type==SDL_MOUSEMOTION||e.type==SDL_MOUSEBUTTONDOWN||e.type==SDL_MOUSEBUTTONUP||e.type==SDL_MOUSEWHEEL)) {
                int mx,my;
                if(e.type==SDL_MOUSEWHEEL) SDL_GetMouseState(&mx,&my);
                else {mx=e.type==SDL_MOUSEMOTION?e.motion.x:e.button.x;my=e.type==SDL_MOUSEMOTION?e.motion.y:e.button.y;}
                int x,y;
                if (gl) {
                    if (s.tuned&&s.crt) {
                        PsoGlesTuning tuning=demo_menu_tuning(&s);
                        pso_gles_pointer_tuned(gl,mx,my,&tuning,&x,&y);
                    } else pso_gles_pointer(gl,mx,my,s.crt,&x,&y);
                    if(x>=0&&y>=0){
                        float sx,sy; SDL_Rect viewport;
                        SDL_RenderGetScale(r,&sx,&sy);SDL_RenderGetViewport(r,&viewport);
                        /* SDL viewport returned in logical units. Keep the 480p rounding offset. */
                        if(sx>0&&sy>0){x=(int)(x/sx-viewport.x);y=(int)(y/sy-viewport.y);}
                    }
                } else {
                    float lx,ly;
                    SDL_RenderWindowToLogical(r,mx,my,&lx,&ly);
                    x=(int)lx; y=(int)ly;
                }
                if(e.type==SDL_MOUSEWHEEL){int steps=e.wheel.y;if(e.wheel.direction==SDL_MOUSEWHEEL_FLIPPED)steps=-steps;pso_wheel(p,x,y,steps);}
                else if(e.type==SDL_MOUSEBUTTONDOWN||e.type==SDL_MOUSEBUTTONUP){if(e.button.button==SDL_BUTTON_LEFT)pso_pointer_button(p,x,y,e.type==SDL_MOUSEBUTTONDOWN);else pso_pointer(p,x,y,false);}
                else pso_pointer(p,x,y,false);
                s.cursor_point=(SDL_Point){x,y};s.cursor_last_motion=SDL_GetTicks()/1000.0;
            } else if ((s.visible||e.type==SDL_KEYUP||e.type==SDL_CONTROLLERBUTTONUP) &&
                       (e.type==SDL_KEYDOWN||e.type==SDL_KEYUP||e.type==SDL_CONTROLLERBUTTONDOWN||
                        e.type==SDL_CONTROLLERBUTTONUP||e.type==SDL_CONTROLLERAXISMOTION||
                        e.type==SDL_CONTROLLERDEVICEADDED||e.type==SDL_CONTROLLERDEVICEREMOVED)) {
                PsoInputEvent result=pso_input_handle_event(&input,&e,0,0);
                if(result==PSO_INPUT_CONTROLLER_ADDED&&!pad&&SDL_IsGameController(e.cdevice.which))
                    pad=SDL_GameControllerOpen(e.cdevice.which);
                if(result==PSO_INPUT_CONTROLLER_REMOVED&&pad&&
                   SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pad))==e.cdevice.which) {
                    SDL_GameControllerClose(pad);pad=NULL;
                }
            }
        }
        if(smoke){demo_menu_smoke_page(&s,p,frames);if(gl)ui_cache_dirty=true;}
        /* Held keyboard/controller actions can emit repeat navigation without
         * a new SDL event. Rebuild the cached UI for those frames so controls
         * retain their usual repeat semantics. */
        if(gl&&s.visible&&input.held)ui_cache_dirty=true;
        if(s.visible)pso_input_apply(&input,p,SDL_GetTicks());
        pso_native_window_update(&native);pso_window_memory_poll(&window_memory);
        SDL_ShowCursor(s.pso_cursor&&!pso_native_window_hover(&native)?SDL_DISABLE:SDL_ENABLE);
        double seconds=capture?0.0:SDL_GetTicks()/1000.0;
        if(gl&&s.visible&&s.show_fps&&seconds-ui_cache_at>=.5)ui_cache_dirty=true;
        if(gl&&s.visible&&s.pso_cursor&&s.cursor_point.x>=0&&seconds-s.cursor_last_motion<5.2&&seconds-ui_cache_at>=.2)ui_cache_dirty=true;
        /* Comparison captures must use an identical glyph phase. */
        bool gpu_cyber=false;
        bool glyph_source_changed=s.cyber_glyph_applied!=s.cyber_glyph_set||(s.cyber_glyph_set>=0&&(s.cyber_glyph_weight_applied!=s.cyber_glyph_weight||s.cyber_unicode_gain_applied!=s.cyber_unicode_gain));
        demo_apply_cyber_glyph_set(cyber,&s);
        if(gl&&glyph_source_changed)ui_cache_dirty=true;
        bool desktop_frame=s.desktop_alpha&&s.desktop_alpha_available&&gl;
        if(!desktop_frame){if(!draw_pattern(r,&s,cyber,gl,seconds,&gpu_cyber))goto cleanup;}
        else {SDL_SetRenderDrawColor(r,0,0,0,0);SDL_RenderClear(r);}
        if(capture){
            SDL_Surface *shot=SDL_CreateRGBSurfaceWithFormat(0,1920,1080,32,SDL_PIXELFORMAT_RGBA32);
            if(!shot||SDL_RenderReadPixels(r,NULL,SDL_PIXELFORMAT_RGBA32,shot->pixels,shot->pitch)<0||SDL_SaveBMP(shot,args.cyber_capture)<0){if(shot)SDL_FreeSurface(shot);goto cleanup;}
            SDL_FreeSurface(shot);status=0;s.run=false;continue;
        }
        bool legacy_layer=legacy_fx&&s.visible&&s.crt&&pso_post_begin_ui(legacy_fx);
        bool draw_ui=!gl||!demo_menu_static_frame(&s)||ui_cache_dirty;
        if(draw_ui){
            if(gl){SDL_SetRenderDrawColor(ui_renderer,0,0,0,0);SDL_RenderClear(ui_renderer);}
            demo_menu_draw(&s,p,gl,seconds);
            pso_native_window_draw(p,&native,"PSO Menu Prototype");
            if(gl){
                if(SDL_UpdateTexture(ui_cache,NULL,ui_surface->pixels,ui_surface->pitch)<0)goto cleanup;
                ui_cache_dirty=false;ui_cache_at=seconds;
            }
        }
        if(gl&&!desktop_frame&&(s.visible||native.active)&&SDL_RenderCopy(r,ui_cache,NULL,NULL)<0)goto cleanup;
        bool wants_text_input=demo_menu_text_active(&s);
        if (wants_text_input&&!text_input_started) { SDL_StartTextInput();text_input_started=true; }
        else if (!wants_text_input&&text_input_started) { SDL_StopTextInput();text_input_started=false; }
        if(legacy_layer) pso_post_end_ui(legacy_fx,(PsoPostSettings){s.scan/150.f,s.mask/100.f,0,0,3},SDL_GetTicks()/1000.0);
        Uint64 bench_submitted=SDL_GetPerformanceCounter();
        SDL_RenderPresent(r);
        if(s.fx.power_cycle&&(uint32_t)(SDL_GetTicks()-s.fx.power_start)>=2200)s.fx.power_cycle=false;
        if (gl) {
            pso_gles_retro_settings(gl,&s.fx);
            bool ok;
            if(desktop_frame){
                PsoGlesTuning tuning=demo_menu_tuning(&s);
                if(!s.visible&&!native.active){SDL_SetRenderDrawColor(ui_renderer,0,0,0,0);SDL_RenderClear(ui_renderer);ui_cache_dirty=true;}
                ok=pso_gles_present_alpha_fx(gl,ui_surface,s.visible&&s.crt,s.scan/10.f,s.mask/100.f,s.visible&&s.crt&&s.tuned?&tuning:NULL);
            } else if(gpu_cyber){
                PsoGlesTuning tuning=demo_menu_tuning(&s);
                ok=pso_gles_cyber_present(gl,surface,s.visible&&s.crt,s.scan/10.f,s.mask/100.f,
                    s.visible&&s.crt&&s.tuned?&tuning:NULL);
            } else if (s.visible&&s.crt&&s.tuned) {
                PsoGlesTuning tuning=demo_menu_tuning(&s);
                ok=pso_gles_present_tuned(gl,surface,s.scan/10.f,s.mask/100.f,&tuning);
            } else {
                /* Original GLSL and copy path: same uniforms as 0909. */
                ok=pso_gles_present(gl,surface,s.visible&&s.crt,s.scan/10.f,s.mask/100.f);
            }
            if (!ok || (fx_smoke&&!pso_gles_retro_ready(gl))) {fprintf(stderr,"GLES presentation failed\n");goto cleanup;}
        }
        if(args.benchmark_frames){
            if(args.benchmark_limit)demo_frame_pace(frame_begin,frame_frequency,args.benchmark_limit);
            Uint64 end=SDL_GetPerformanceCounter();
            if(bench_frame++>=30){
                bench_samples[bench_count++]=(DemoBenchSample){1000.0*(bench_submitted-frame_begin)/frame_frequency,
                    1000.0*(end-bench_submitted)/frame_frequency,1000.0*(end-frame_begin)/frame_frequency};
                if(bench_count>=args.benchmark_frames)s.run=false;
            }
            continue;
        }
        if(s.frame_limit_dirty){demo_apply_frame_limit(&s,r,gl);s.frame_limit_dirty=false;s.fps_dirty=true;}
        if(s.ui_scale_dirty){s.ui_scale_dirty=false;s.fps_dirty=true;}
        if(s.fps_dirty){if(desktop_candidate)demo_fps_preference(&s,true);s.fps_dirty=false;}
        if (smoke && ++frames>=demo_menu_smoke_count()) s.run=false;
        else if ((gl_smoke||tuned_smoke||fx_smoke)&&++frames>=3) s.run=false;
        if(!smoke&&!gl_smoke&&!tuned_smoke&&!fx_smoke)demo_frame_pace(frame_begin,frame_frequency,demo_frame_limit_target(&s));
        Uint64 frame_end=SDL_GetPerformanceCounter();
        demo_fps_sample(&s,&frame_meter,frame_end-frame_begin,frame_end,frame_frequency);
    }
    if(args.benchmark_frames){
        if(bench_count!=args.benchmark_frames)goto cleanup;
        SDL_RendererInfo info={0};SDL_GetRendererInfo(r,&info);
        const char *renderer=gl?(s.gpu_diagnostics_valid?s.gpu_diagnostics.renderer:"unknown GLES renderer"):(info.name?info.name:"unknown SDL renderer");
        demo_bench_report(bench_samples,bench_count,gl?"gles":legacy?"legacy":"software",
            args.benchmark_scene==1?"ui":args.benchmark_scene==2?"cyber":"ui-cyber",
            args.benchmark_scene==2?"off":fx_smoke?"retro-fx":tuned_smoke?"tunable":gl_smoke?"original":legacy?"legacy":"off",
            args.w,args.h,bench_sync,renderer);
    }
    status=0;
cleanup:
    free(bench_samples);
    if (status) fprintf(stderr,"PSO demo failed: %s\n",SDL_GetError());
    SDL_StopTextInput();
    if (pad) SDL_GameControllerClose(pad);
    pso_control_icons_destroy(s.control_icons);s.control_icons=NULL;
    pso_window_memory_close(&window_memory);
    pso_native_window_detach(&native);
    if (menu_ready) demo_menu_shutdown(&s);
    if (p) pso_destroy(p);
    pso_cyber_destroy(cyber);
    pso_image_cache_destroy(images);
    SDL_DestroyTexture(gallery_image);
    pso_post_destroy(legacy_fx);
    SDL_DestroyTexture(ui_cache);
    if(ui_renderer&&ui_renderer!=r)SDL_DestroyRenderer(ui_renderer);
    SDL_FreeSurface(ui_surface);
    if (r) SDL_DestroyRenderer(r);
    if (surface) SDL_FreeSurface(surface);
    pso_gles_destroy(gl);
    if (w) SDL_DestroyWindow(w);
    SDL_Quit();
    return status;
}
