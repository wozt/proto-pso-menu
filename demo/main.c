#include "menu.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <SDL_ttf.h>

/* 0940: decorative grid and scrolling messages, outside the UI layer. */
typedef struct {
    SDL_Texture *glyphs[36];
} CyberGlyphs;
static void cyber_destroy(CyberGlyphs *g)
{
    for(int i=0;i<36;i++){SDL_DestroyTexture(g->glyphs[i]);g->glyphs[i]=NULL;}
}
static void cyber_init(CyberGlyphs *g,SDL_Renderer *r,const char *fallback)
{
    const char *path=SDL_getenv("PSO_GLYPH_FONT");
    TTF_Font *font=path&&*path?TTF_OpenFont(path,30):NULL;
    if(!font){if(path&&*path)fprintf(stderr,"[Cyber] Cannot open glyph font; using Latin fallback\n");font=TTF_OpenFont(fallback,30);}
    if(!font)return;
    for(int i=0;i<36;i++){
        char c[2]={(char)(i<26?'A'+i:'0'+i-26),0};
        SDL_Surface *surface=TTF_RenderUTF8_Blended(font,c,(SDL_Color){255,255,255,255});
        if(surface){g->glyphs[i]=SDL_CreateTextureFromSurface(r,surface);SDL_FreeSurface(surface);}
        if(g->glyphs[i])SDL_SetTextureBlendMode(g->glyphs[i],SDL_BLENDMODE_BLEND);
    }
    TTF_CloseFont(font);
}
static SDL_Point cyber_project(float x,float y)
{
    /* Symmetric curvature: lines bow outward toward the perimeter. */
    float a=(x-960.f)/960.f,b=(y-540.f)/540.f;
    return (SDL_Point){(int)(960.f+960.f*a*(1.f+.17f*b*b)),(int)(540.f+540.f*b*(1.f+.17f*a*a))};
}
static void draw_cyber(SDL_Renderer *r,const DemoMenu *s,const CyberGlyphs *g,double seconds)
{
    SDL_BlendMode blend;SDL_GetRenderDrawBlendMode(r,&blend);
    SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(r,4,12,23,255);SDL_RenderClear(r);
    SDL_Point line[81];
    for(int y=0;y<=1080;y+=36){
        int alpha=92-abs(y-540)*55/540;
        SDL_SetRenderDrawColor(r,18,81,151,(Uint8)alpha);
        for(int i=0;i<=80;i++)line[i]=cyber_project((float)i*24,y);
        SDL_RenderDrawLines(r,line,81);
    }
    for(int x=0;x<=1920;x+=48){
        int alpha=100-abs(x-960)*63/960;
        SDL_SetRenderDrawColor(r,18,81,151,(Uint8)alpha);
        for(int i=0;i<=60;i++)line[i]=cyber_project(x,(float)i*18);
        SDL_RenderDrawLines(r,line,61);
    }
    if(s->bg_messages){
        static const char *const messages[]={"DISPLAY SYSTEM ONLINE","PIONEER 2 ACCESS RING","RAGOL TELEMETRY READY","WUP THINSERVER READY","CHIQ CALIBRATION MODE","HUNTERS GUILD","RGB FULL RANGE","PSO MENU SYSTEM"};
        for(int col=0;col<16;col++){
            const char *msg=messages[col%8];size_t len=strlen(msg);
            int x=col<8?24+col*44:1552+(col-8)*44;
            double offset=fmod(seconds*(s->bg_scroll_speed+col%4*3),1152.0);
            for(int j=0;j<36;j++){
                int y=(int)fmod(j*32.0+offset+col*63.0,1152.0)-36;
                char c=msg[j%len];int index=c>='A'&&c<='Z'?c-'A':c>='0'&&c<='9'?26+c-'0':-1;
                if(index<0||!g->glyphs[index])continue;
                SDL_Point p=cyber_project(x,y);SDL_Texture *t=g->glyphs[index];int w,h;
                if(SDL_QueryTexture(t,NULL,NULL,&w,&h)!=0||h<=0)continue;
                int dw=w*23/h;if(dw<1)dw=1;
                SDL_SetTextureColorMod(t,34,170,160);
                SDL_SetTextureAlphaMod(t,(Uint8)(25+(col%4)*8));
                SDL_RenderCopy(r,t,NULL,&(SDL_Rect){p.x,p.y,dw,23});
            }
        }
    }
    SDL_SetRenderDrawBlendMode(r,blend);
}

static void draw_pattern(SDL_Renderer *r, const DemoMenu *s,const CyberGlyphs *g,double seconds)
{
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
    if(s->pattern==3)draw_cyber(r,s,g,seconds);
    if (s->grid) {
        SDL_SetRenderDrawColor(r,55,90,100,255);
        for (int x=0;x<1920;x+=64) SDL_RenderDrawLine(r,x,0,x,1080);
        for (int y=0;y<1080;y+=64) SDL_RenderDrawLine(r,0,y,1920,y);
    }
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
typedef struct { int w,h; bool smoke,gl_smoke,tuned_smoke,fx_smoke; Backend backend; const char *font; } DemoArgs;
static int parse_args(int argc,char **argv,DemoArgs *a)
{
    *a=(DemoArgs){.w=1920,.h=1080,.backend=BACKEND_AUTO,.font="/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"};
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
        else if(!strcmp(arg,"--gl-smoke"))a->gl_smoke=true;
        else if(!strcmp(arg,"--gl-tuned-smoke"))a->tuned_smoke=true;
        else if(!strcmp(arg,"--gl-fx-smoke"))a->fx_smoke=true;
        else if(!strcmp(arg,"--backend")||!strncmp(arg,"--backend=",10)) {
            const char *b=arg[9]=='='?arg+10:(++i<argc?argv[i]:NULL);
            if(!b)return -1;
            if(!strcmp(b,"auto"))a->backend=BACKEND_AUTO;
            else if(!strcmp(b,"software"))a->backend=BACKEND_SOFTWARE;
            else if(!strcmp(b,"legacy"))a->backend=BACKEND_LEGACY;
            else if(!strcmp(b,"gles"))a->backend=BACKEND_GLES;
            else return -1;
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
    return 0;
}
int main(int argc, char **argv)
{
    DemoArgs args;
    int parsed=parse_args(argc,argv,&args);
    if(parsed){
        fprintf(parsed>0?stdout:stderr,"Usage: %s [--backend auto|software|legacy|gles] [--resolution 480p|720p|1080p|1440p] [--smoke|--gl-smoke|--gl-tuned-smoke|--gl-fx-smoke] [font.ttf]\n",argv[0]);
        return parsed>0?0:2;
    }
    bool smoke=args.smoke,gl_smoke=args.gl_smoke,tuned_smoke=args.tuned_smoke,fx_smoke=args.fx_smoke;
    const char *font=args.font;
    fprintf(stderr,"[Display] Native render target: %dx%d (logical UI 1920x1080)\n",args.w,args.h);
    SDL_Window *w=NULL;
    SDL_Renderer *r=NULL;
    SDL_Surface *surface=NULL;
    PsoGles *gl=NULL;
    PsoPostFx *legacy_fx=NULL;
    Pso *p=NULL;
    SDL_Texture *gallery_image=NULL;
    CyberGlyphs cyber={0};
    SDL_GameController *pad=NULL;
    char original_shader[4096];
    int status=1;
    if (SDL_Init(SDL_INIT_VIDEO|SDL_INIT_GAMECONTROLLER)<0) {
        fprintf(stderr,"SDL initialization failed: %s\n",SDL_GetError());
        return 1;
    }
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,0);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER,1);
    bool legacy=args.backend==BACKEND_LEGACY;
    bool wants_gl=!smoke&&!legacy&&args.backend!=BACKEND_SOFTWARE;
    w=SDL_CreateWindow("PSO Menu Prototype",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,
                       args.w,args.h,SDL_WINDOW_RESIZABLE|SDL_WINDOW_ALLOW_HIGHDPI|
                       (wants_gl?SDL_WINDOW_OPENGL:0));
    if (!w) goto cleanup;
    if (!demo_asset_path(original_shader,sizeof original_shader,"shaders/zfast_crt_geo.glsl")) goto cleanup;
    if (smoke||legacy||args.backend==BACKEND_SOFTWARE) {
        r=SDL_CreateRenderer(w,-1,SDL_RENDERER_SOFTWARE);
    } else {
        /* Original path is initialized first, exactly as in 0909. */
        gl=pso_gles_create(w,original_shader,args.w,args.h);
        if (gl) {
            surface=SDL_CreateRGBSurfaceWithFormat(0,args.w,args.h,32,SDL_PIXELFORMAT_RGBA32);
            if (surface) r=SDL_CreateSoftwareRenderer(surface);
        } else if (args.gl_smoke||args.tuned_smoke||args.fx_smoke) goto cleanup;
        else { fprintf(stderr,"[Backend] GLES unavailable; falling back to software\n");r=SDL_CreateRenderer(w,-1,SDL_RENDERER_SOFTWARE); }
    }
    if (!r || SDL_RenderSetLogicalSize(r,1920,1080)<0) goto cleanup;
    p=pso_create(r,font,36);
    if (!p) goto cleanup;
    PsoInput input;
    pso_input_init(&input,NULL);
    for (int i=0;i<SDL_NumJoysticks()&&!pad;++i)
        if (SDL_IsGameController(i)) pad=SDL_GameControllerOpen(i);

    DemoMenu s;
    demo_menu_init(&s,gl!=NULL||legacy);s.input_adapter=&input;
    demo_menu_capabilities(&s,gl);
    gallery_image=create_gallery_image(r);
    cyber_init(&cyber,r,font);
    demo_menu_set_gallery_image(&s,gallery_image);
    if (!demo_sweetspot(&s,gl!=NULL||legacy)) {
        fprintf(stderr,"[Preset] Cannot load canonical Sweet Spot\n");
        goto cleanup;
    }
    if(legacy) { s.crt=true;legacy_fx=pso_post_create(r,1920,1080);if(!legacy_fx)fprintf(stderr,"[Backend] Legacy CRT unavailable; drawing unfiltered UI\n"); }
    s.render_height=args.h;
    /* Smoke tests must remain deterministic and ignore user configuration. */
    if (tuned_smoke || fx_smoke) {
        if (!demo_menu_profile(&s,gl,true)) goto cleanup;
    } else if (gl_smoke) {
        /* `--gl-smoke` validates the byte-preserved original path. */
        s.tuned=false;
    } else if (!gl_smoke && !smoke) {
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
    int frames=0;
    bool text_input_started=false;
    while (s.run) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type==SDL_QUIT) s.run=false;
            else if(s.visible&&s.binding_capture&&e.type==SDL_KEYDOWN&&!e.key.repeat){
                SDL_Keycode key=e.key.keysym.sym;
                if(key==SDLK_F4)s.binding_status="Capture cancelled";
                else if(key==SDLK_F1||key==SDLK_F2||key==SDLK_F3)s.binding_status="Reserved application key";
                else s.binding_status=pso_input_rebind(&input,(PsoAction)s.binding_action,key)?"Binding updated":"Key already assigned or invalid";
                s.binding_capture=false;PsoInputBindings bindings=input.bindings;pso_input_init(&input,&bindings);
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
        if(smoke) demo_menu_smoke_page(&s,p,frames);
        if(s.visible)pso_input_apply(&input,p,SDL_GetTicks());
        draw_pattern(r,&s,&cyber,SDL_GetTicks()/1000.0);
        bool legacy_layer=legacy_fx&&s.visible&&s.crt&&pso_post_begin_ui(legacy_fx);
        demo_menu_draw(&s,p,gl,SDL_GetTicks()/1000.0);
        bool wants_text_input=demo_menu_text_active(&s);
        if (wants_text_input&&!text_input_started) { SDL_StartTextInput();text_input_started=true; }
        else if (!wants_text_input&&text_input_started) { SDL_StopTextInput();text_input_started=false; }
        if(legacy_layer) pso_post_end_ui(legacy_fx,(PsoPostSettings){s.scan/150.f,s.mask/100.f,0,0,3},SDL_GetTicks()/1000.0);
        SDL_RenderPresent(r);
        if(s.fx.power_cycle&&(uint32_t)(SDL_GetTicks()-s.fx.power_start)>=2200)s.fx.power_cycle=false;
        if (gl) {
            pso_gles_retro_settings(gl,&s.fx);
            bool ok;
            if (s.visible&&s.crt&&s.tuned) {
                PsoGlesTuning tuning=demo_menu_tuning(&s);
                ok=pso_gles_present_tuned(gl,surface,s.scan/10.f,s.mask/100.f,&tuning);
            } else {
                /* Original GLSL and copy path: same uniforms as 0909. */
                ok=pso_gles_present(gl,surface,s.visible&&s.crt,s.scan/10.f,s.mask/100.f);
            }
            if (!ok || (fx_smoke&&!pso_gles_retro_ready(gl))) {fprintf(stderr,"GLES presentation failed\n");goto cleanup;}
        }
        if (smoke && ++frames>=demo_menu_smoke_count()) s.run=false;
        else if ((gl_smoke||tuned_smoke||fx_smoke)&&++frames>=3) s.run=false;
        SDL_Delay(8);
    }
    status=0;
cleanup:
    if (status) fprintf(stderr,"PSO demo failed: %s\n",SDL_GetError());
    SDL_StopTextInput();
    if (pad) SDL_GameControllerClose(pad);
    if (p) pso_destroy(p);
    cyber_destroy(&cyber);
    SDL_DestroyTexture(gallery_image);
    pso_post_destroy(legacy_fx);
    if (r) SDL_DestroyRenderer(r);
    if (surface) SDL_FreeSurface(surface);
    pso_gles_destroy(gl);
    if (w) SDL_DestroyWindow(w);
    SDL_Quit();
    return status;
}
