#include "menu.h"
#include <stdio.h>
#include <string.h>

static bool translate(const SDL_Event *e, PsoAction *action)
{
    int key = -1;
    if (e->type == SDL_KEYDOWN) key = e->key.keysym.sym;
    else if (e->type == SDL_CONTROLLERBUTTONDOWN) {
        switch (e->cbutton.button) {
        case SDL_CONTROLLER_BUTTON_DPAD_UP: key=SDLK_UP; break;
        case SDL_CONTROLLER_BUTTON_DPAD_DOWN: key=SDLK_DOWN; break;
        case SDL_CONTROLLER_BUTTON_DPAD_LEFT: key=SDLK_LEFT; break;
        case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: key=SDLK_RIGHT; break;
        case SDL_CONTROLLER_BUTTON_A: key=SDLK_RETURN; break;
        case SDL_CONTROLLER_BUTTON_B: key=SDLK_ESCAPE; break;
        default: break;
        }
    }
    switch (key) {
    case SDLK_UP: *action=PSO_UP; break;
    case SDLK_DOWN: *action=PSO_DOWN; break;
    case SDLK_LEFT: *action=PSO_LEFT; break;
    case SDLK_RIGHT: *action=PSO_RIGHT; break;
    case SDLK_RETURN: *action=PSO_OK; break;
    case SDLK_ESCAPE: *action=PSO_BACK; break;
    default: return false;
    }
    return true;
}

static void draw_pattern(SDL_Renderer *r, const DemoMenu *s)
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
    if (s->grid) {
        SDL_SetRenderDrawColor(r,55,90,100,255);
        for (int x=0;x<1920;x+=64) SDL_RenderDrawLine(r,x,0,x,1080);
        for (int y=0;y<1080;y+=64) SDL_RenderDrawLine(r,0,y,1920,y);
    }
}

int main(int argc, char **argv)
{
    bool smoke=argc>1&&!strcmp(argv[1],"--smoke");
    bool gl_smoke=argc>1&&!strcmp(argv[1],"--gl-smoke");
    bool tuned_smoke=argc>1&&!strcmp(argv[1],"--gl-tuned-smoke");
    bool fx_smoke=argc>1&&!strcmp(argv[1],"--gl-fx-smoke");
    const char *font=argc>1&&!smoke&&!gl_smoke&&!tuned_smoke&&!fx_smoke?argv[1]:
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf";
    SDL_Window *w=NULL;
    SDL_Renderer *r=NULL;
    SDL_Surface *surface=NULL;
    PsoGles *gl=NULL;
    Pso *p=NULL;
    SDL_GameController *pad=NULL;
    int status=1;
    if (SDL_Init(SDL_INIT_VIDEO|SDL_INIT_GAMECONTROLLER)<0) {
        fprintf(stderr,"SDL initialization failed: %s\n",SDL_GetError());
        return 1;
    }
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,0);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER,1);
    w=SDL_CreateWindow("PSO Menu Prototype",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,
                       1920,1080,SDL_WINDOW_RESIZABLE|SDL_WINDOW_ALLOW_HIGHDPI|
                       (smoke?0:SDL_WINDOW_OPENGL));
    if (!w) goto cleanup;
    if (smoke) {
        r=SDL_CreateRenderer(w,-1,SDL_RENDERER_SOFTWARE);
    } else {
        /* Original path is initialized first, exactly as in 0909. */
        gl=pso_gles_create(w,PSO_SHADER_PATH,1920,1080);
        if (!gl) goto cleanup;
        surface=SDL_CreateRGBSurfaceWithFormat(0,1920,1080,32,SDL_PIXELFORMAT_RGBA32);
        if (surface) r=SDL_CreateSoftwareRenderer(surface);
    }
    if (!r || SDL_RenderSetLogicalSize(r,1920,1080)<0) goto cleanup;
    p=pso_create(r,font,36);
    if (!p) goto cleanup;
    for (int i=0;i<SDL_NumJoysticks()&&!pad;++i)
        if (SDL_IsGameController(i)) pad=SDL_GameControllerOpen(i);

    DemoMenu s;
    demo_menu_init(&s,gl!=NULL);
    /* Keep --gl-smoke on the original shader; normal startup uses the preset. */
    if (tuned_smoke || fx_smoke) {
        if (!demo_menu_profile(&s,gl,true)) goto cleanup;
    } else if (gl && !gl_smoke) {
        /* If tuning fails, demo_menu_profile preserves the original shader. */
        demo_menu_profile(&s,gl,true);
    }
    if(fx_smoke){s.fx.bloom=30;s.fx.persistence=40;s.fx.halation=20;s.fx.noise=10;s.fx.rgb=20;s.fx.glow=10;s.fx.sync=10;s.fx.ghost=10;s.fx.bleed=10;s.fx.flicker=2;s.fx.ambient=10;s.fx.reflection=10;s.fx.mask=10;s.fx.interlace=10;s.fx.roll=10;s.fx.breathing=10;s.fx.dropout=10;}
    int frames=0;
    while (s.run) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            PsoAction a;
            if (e.type==SDL_QUIT) s.run=false;
            else if (e.type==SDL_KEYDOWN&&!e.key.repeat&&e.key.keysym.sym==SDLK_F1) {
                s.visible=!s.visible;
            } else if (e.type==SDL_KEYDOWN&&!e.key.repeat&&e.key.keysym.sym==SDLK_F2) {
                s.crt=gl&&!s.crt;
                fprintf(stderr,"[CRT] %s\n",s.crt?"ON":"OFF");
            } else if (e.type==SDL_KEYDOWN&&!e.key.repeat&&e.key.keysym.sym==SDLK_F3) {
                demo_menu_profile(&s,gl,!s.tuned);
            } else if (s.visible&&(e.type==SDL_MOUSEMOTION||e.type==SDL_MOUSEBUTTONDOWN||e.type==SDL_MOUSEWHEEL)) {
                int mx,my;
                if(e.type==SDL_MOUSEWHEEL) SDL_GetMouseState(&mx,&my);
                else {mx=e.type==SDL_MOUSEMOTION?e.motion.x:e.button.x;my=e.type==SDL_MOUSEMOTION?e.motion.y:e.button.y;}
                int x,y;
                if (gl) {
                    if (s.tuned&&s.crt) {
                        PsoGlesTuning tuning=demo_menu_tuning(&s);
                        pso_gles_pointer_tuned(gl,mx,my,&tuning,&x,&y);
                    } else pso_gles_pointer(gl,mx,my,s.crt,&x,&y);
                } else {
                    float lx,ly;
                    SDL_RenderWindowToLogical(r,mx,my,&lx,&ly);
                    x=(int)lx; y=(int)ly;
                }
                if(e.type==SDL_MOUSEWHEEL){int steps=e.wheel.y;if(e.wheel.direction==SDL_MOUSEWHEEL_FLIPPED)steps=-steps;pso_wheel(p,x,y,steps);}
                else pso_pointer(p,x,y,e.type==SDL_MOUSEBUTTONDOWN&&e.button.button==SDL_BUTTON_LEFT);
            } else if (s.visible&&translate(&e,&a)) pso_action(p,a);
        }
        if(smoke) demo_menu_smoke_page(&s,p,frames);
        draw_pattern(r,&s);
        demo_menu_draw(&s,p,gl,SDL_GetTicks()/1000.0);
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
    if (pad) SDL_GameControllerClose(pad);
    if (p) pso_destroy(p);
    if (r) SDL_DestroyRenderer(r);
    if (surface) SDL_FreeSurface(surface);
    pso_gles_destroy(gl);
    if (w) SDL_DestroyWindow(w);
    SDL_Quit();
    return status;
}
