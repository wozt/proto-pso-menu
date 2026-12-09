#include "pso_app.h"
#include "pso_gles.h"
#include "pso_native_window.h"
#include "pso_input.h"
#include "pso_config.h"
#include "pso_cyber.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <limits.h>
#include "pso_image.h"
#ifndef PSO_APP_ASSETS
#define PSO_APP_ASSETS "/usr/local/share/proto-pso-menu"
#endif
#define CW 1920
#define CH 1080
PsoAppConfig pso_app_defaults(void){
 return (PsoAppConfig){.id="application",.title="PSO Application",.organization="pso",
  .font="/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",.width=1280,.height=720,
  .font_size=36,.fps=60,.cyber_alpha=25,.sweetspot=true,.desktop_alpha=true,
  .cyber=true,.native_window=true,.remember_window=true};
}
static bool valid_id(const char *s){
 if(!s||!*s||strlen(s)>96)return false;
 for(;*s;s++)if(!((*s>='a'&&*s<='z')||(*s>='A'&&*s<='Z')||(*s>='0'&&*s<='9')||*s=='-'||*s=='_'||*s=='.'))return false;
 return true;
}
static bool path_join(char *out,size_t cap,const char *base,const char *relative){
 int n=snprintf(out,cap,"%s/%s",base,relative);return n>=0&&(size_t)n<cap;
}
struct PsoApp {
 Pso *ui;SDL_Window *window;SDL_Renderer *renderer;PsoImageCache *images;
 const char *assets;const PsoAppConfig *config;PsoAppBackend backend;
 bool alpha,quit;
};
Pso *pso_app_ui(PsoApp *a){return a?a->ui:NULL;}
SDL_Window *pso_app_window(PsoApp *a){return a?a->window:NULL;}
SDL_Renderer *pso_app_renderer(PsoApp *a){return a?a->renderer:NULL;}
PsoAppBackend pso_app_backend(const PsoApp *a){return a?a->backend:PSO_APP_SOFTWARE;}
bool pso_app_has_alpha(const PsoApp *a){return a&&a->alpha;}
void pso_app_quit(PsoApp *a){if(a)a->quit=true;}
static bool safe_components(const char *s){
 if(!s||!*s||strchr(s,'\\'))return false;
 while(*s){while(*s=='/')s++;const char *end=s;while(*end&&*end!='/')end++;
  if(end-s==2&&s[0]=='.'&&s[1]=='.')return false;
  s=end;
 }
 return true;
}
bool pso_app_asset_path(const PsoApp *a,const char *name,char *out,size_t cap){
 if(!a||!out||!cap||!safe_components(name))return false;
 if(name[0]=='/'){size_t n=strlen(name);if(n>=cap)return false;memcpy(out,name,n+1);return true;}
 return path_join(out,cap,a->assets,name);
}
SDL_Texture *pso_app_texture(PsoApp *a,const char *name){
 char path[4096];return pso_app_asset_path(a,name,path,sizeof path)?pso_image_cache_get(a->images,path):NULL;
}
bool pso_app_font(PsoApp *a,const char *name){
 char path[4096];return pso_app_asset_path(a,name,path,sizeof path)&&pso_set_font_path(a->ui,path);
}
static bool pref_path(PsoApp *a,const char *key,char *out,size_t cap){
 if(!a||a->config->hidden||!valid_id(key)||!strcmp(key,".")||!strcmp(key,".."))return false;
 char *dir=SDL_GetPrefPath(a->config->organization,a->config->id);if(!dir)return false;
 int n=snprintf(out,cap,"%spref-%s.int",dir,key);SDL_free(dir);return n>=0&&(size_t)n<cap;
}
bool pso_app_pref_read_int(PsoApp *a,const char *key,int *out){
 char path[4096],line[64];if(!out||!pref_path(a,key,path,sizeof path))return false;
 FILE *f=fopen(path,"rb");if(!f)return false;
 bool ok=fgets(line,sizeof line,f)!=NULL;char *end=NULL;long n=0;
 if(ok){errno=0;n=strtol(line,&end,10);ok=end!=line&&!errno&&n>=INT_MIN&&n<=INT_MAX&&!strcmp(end,"\n")&&fgetc(f)==EOF&&!ferror(f);}
 if(fclose(f))ok=false;
 if(ok)*out=(int)n;
 return ok;
}
bool pso_app_pref_write_int(PsoApp *a,const char *key,int value){
 char path[4096],tmp[4100];if(!pref_path(a,key,path,sizeof path))return false;
 int n=snprintf(tmp,sizeof tmp,"%s.tmp",path);if(n<0||(size_t)n>=sizeof tmp)return false;
 FILE *f=fopen(tmp,"wb");if(!f)return false;bool ok=fprintf(f,"%d\n",value)>0;
 if(fclose(f))ok=false;
 if(ok&&!rename(tmp,path))return true;
 remove(tmp);return false;
}

static PsoGlesTuning tuning_from(const PsoConfig *c){
 return (PsoGlesTuning){.warp_x=c->warp_x/10000.f,.warp_y=c->warp_y/10000.f,
 .vignette=c->vignette/100.f,.corner=c->corner/10000.f,.gamma=c->gamma/100.f,
 .sharpness=c->sharpness/100.f,.phosphor=c->phosphor/100.f,.compensation=c->compensation/100.f,
 .flicker=c->flicker/100.f,.virtual_lines=(float)c->lines,.cross_strength=c->cross/100.f,
 .cross_frequency=c->frequency/100.f,.cross_softness=c->softness/100.f};
}
static void controller_close(SDL_GameController **pad){if(*pad)SDL_GameControllerClose(*pad);*pad=NULL;}
static void controller_open(SDL_GameController **pad){for(int i=0;i<SDL_NumJoysticks()&&!*pad;i++)if(SDL_IsGameController(i))*pad=SDL_GameControllerOpen(i);}
static int run(const PsoAppConfig *a,PsoAppDraw draw,const PsoAppCallbacks *cb,void *userdata){
 if(!a||(!draw&&(!cb||!cb->draw))||!valid_id(a->id)||!valid_id(a->organization)||!strcmp(a->id,".")||!strcmp(a->id,"..")||!strcmp(a->organization,".")||!strcmp(a->organization,"..")||!a->title||!a->font||a->width<320||a->height<180||a->font_size<8||a->font_size>144||a->fps<1||a->fps>240||a->cyber_alpha<0||a->cyber_alpha>100||(a->force_software&&a->require_gles))return 1;
 const char *assets=a->assets;if(!assets||!*assets)assets=SDL_getenv("PSO_MENU_ASSET_DIR");if(!assets||!*assets)assets=PSO_APP_ASSETS;
 char path[4096];PsoConfig c={0};
 if(!path_join(path,sizeof path,assets,"presets/sweetspot.conf")||!pso_config_load_path(path,&c)){fprintf(stderr,"[PsoApp] Cannot load factory preset: %s\n",assets);return 1;}
 SDL_Window *w=NULL;SDL_Renderer *r=NULL;SDL_Surface *surface=NULL;PsoGles *g=NULL;Pso *ui=NULL;PsoCyber *cyber=NULL;SDL_GameController *pad=NULL;
 PsoNativeWindow native={0};PsoWindowMemory memory={0};PsoInput input;int result=1;
 bool alpha=false,requested=false,running=true,started=false;
 PsoApp app={.config=a,.assets=assets};
 if(a->desktop_alpha&&!a->force_software)pso_desktop_alpha_init_hints();
 if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_GAMECONTROLLER)){fprintf(stderr,"[PsoApp] SDL: %s\n",SDL_GetError());return 1;}
 Uint32 flags=SDL_WINDOW_RESIZABLE|(a->hidden?SDL_WINDOW_HIDDEN:0);
 if(!a->force_software){
  requested=a->desktop_alpha&&pso_desktop_alpha_prepare();
  for(int attempt=0;attempt<2;attempt++){
   SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_ES);
   SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,2);SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,0);
   SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER,1);SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE,requested?8:0);
   w=SDL_CreateWindow(a->title,SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,a->width,a->height,flags|SDL_WINDOW_OPENGL);
   if(w&&path_join(path,sizeof path,assets,"shaders/zfast_crt_geo_alpha.glsl"))g=pso_gles_create(w,path,CW,CH);
   if(g&&a->sweetspot&&c.crt&&c.tuned){if(!path_join(path,sizeof path,assets,"shaders/zfast_crt_geo_tuned_alpha.glsl")||!pso_gles_load_tuned(g,path)){pso_gles_destroy(g);g=NULL;}}
   if(g){surface=SDL_CreateRGBSurfaceWithFormat(0,CW,CH,32,SDL_PIXELFORMAT_RGBA32);if(surface)r=SDL_CreateSoftwareRenderer(surface);}
   if(r){alpha=requested&&pso_desktop_alpha_check(w);break;}
   pso_gles_destroy(g);g=NULL;SDL_FreeSurface(surface);surface=NULL;if(w)SDL_DestroyWindow(w);w=NULL;
   if(!requested)break;
   requested=false;pso_desktop_alpha_reset();
  }
 }
 if(!r&&!a->require_gles){pso_desktop_alpha_reset();w=SDL_CreateWindow(a->title,SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,a->width,a->height,flags);if(w)r=SDL_CreateRenderer(w,-1,SDL_RENDERER_SOFTWARE);}
 if(!r||SDL_RenderSetLogicalSize(r,CW,CH))goto done;
 ui=pso_create(r,a->font,a->font_size);if(!ui)goto done;
 if(a->cyber){cyber=pso_cyber_create(r,a->font);if(!cyber)goto done;
  const char *atlas=SDL_getenv("PSO_GLYPH_ATLAS");if(!atlas||!*atlas){if(!path_join(path,sizeof path,assets,"assets/local/pso-glyph-reference-0948.bmp"))goto done;FILE *f=fopen(path,"rb");if(f)fclose(f);else if(!path_join(path,sizeof path,assets,"assets/pso-glyph-demo-atlas.bmp"))goto done;atlas=path;}
  if(!pso_cyber_load_atlas(cyber,atlas))fprintf(stderr,"[PsoApp] Glyph atlas unavailable; font fallback\n");
  pso_cyber_configure(cyber,&c.cyber);
 }
 PsoTheme theme;pso_get_theme(ui,&theme);
 if(a->sweetspot){theme.fill=(SDL_Color){c.red,c.green,c.blue,255};theme=pso_theme_opacity(theme,c.opacity);pso_theme(ui,theme);
  pso_panel_material(ui,(PsoPanelMaterial){c.thickness,c.gap,c.contrast,c.gradient,c.radius});
  pso_frame_material(ui,(PsoFrameMaterial){(PsoFrameStyle)c.frame_style,c.frame_width,c.frame_shadow_depth,c.frame_shadow,c.frame_highlight});}
 bool crt=g&&a->sweetspot&&c.crt;PsoGlesTuning tuning=tuning_from(&c);const PsoGlesTuning *tuned=crt&&c.tuned?&tuning:NULL;
 pso_crt(ui,(PsoCrt){0,0,a->sweetspot?c.jitter/100.f:0});
 if(g&&a->sweetspot)pso_gles_retro_settings(g,&c.fx);
 pso_native_window_init(&native,w,CW,CH);if(a->native_window&&!a->hidden)pso_native_window_set(&native,true);
 if(a->remember_window&&!a->hidden)pso_window_memory_open(&memory,w,a->organization,a->id);
 pso_native_window_contour(&native,crt,tuned?tuned->warp_x:.0276f,tuned?tuned->warp_y:.0414f,tuned?tuned->corner:.0001f,g!=NULL);
 if(g)pso_gles_native_frame(g,native.active&&native.gpu_contour?(float)native.frame_width/CH:0);
 pso_input_init(&input,NULL);controller_open(&pad);
 app.ui=ui;app.window=w;app.renderer=r;app.backend=g?PSO_APP_GLES:PSO_APP_SOFTWARE;app.alpha=alpha;
 app.images=pso_image_cache_create(r,128);if(!app.images)goto done;
 started=true;if(cb&&cb->init&&!cb->init(&app,userdata))goto done;
 Uint64 freq=SDL_GetPerformanceFrequency(),start=SDL_GetPerformanceCounter();unsigned frames=0;
 while(running&&!app.quit){Uint64 begin=SDL_GetPerformanceCounter();double now=(double)(begin-start)/freq;SDL_Event e;
  pso_native_window_update(&native);pso_window_memory_poll(&memory);
  while(SDL_PollEvent(&e)){
   bool consumed=cb&&cb->event&&cb->event(&app,&e,userdata);
   if(e.type==SDL_QUIT){running=false;continue;}
   if(pso_native_window_event(&native,&e,&running)){input.pointer_x=input.pointer_y=-1;input.pointer_valid=true;input.pointer_down=false;input.pointer_click=false;continue;}
   if(e.type==SDL_WINDOWEVENT&&e.window.event==SDL_WINDOWEVENT_CLOSE){running=false;continue;}
   if(e.type==SDL_WINDOWEVENT&&e.window.event==SDL_WINDOWEVENT_FOCUS_LOST){pso_input_init(&input,NULL);pso_pointer_button(ui,-1,-1,false);continue;}
   if(e.type==SDL_CONTROLLERDEVICEADDED&&!pad)controller_open(&pad);
   if(e.type==SDL_CONTROLLERDEVICEREMOVED&&pad&&SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pad))==e.cdevice.which)controller_close(&pad);
   int x=input.pointer_x,y=input.pointer_y;
   if(e.type==SDL_MOUSEMOTION||e.type==SDL_MOUSEBUTTONDOWN||e.type==SDL_MOUSEBUTTONUP||e.type==SDL_MOUSEWHEEL){
    /* A software surface renderer cannot translate window coordinates. SDL's
     * window renderer already provides logical mouse-event coordinates. */
    if(g){int mx,my;if(e.type==SDL_MOUSEWHEEL)SDL_GetMouseState(&mx,&my);else if(e.type==SDL_MOUSEMOTION){mx=e.motion.x;my=e.motion.y;}else{mx=e.button.x;my=e.button.y;}
     if(tuned)pso_gles_pointer_tuned(g,mx,my,tuned,&x,&y);else pso_gles_pointer(g,mx,my,crt,&x,&y);
    }else if(e.type==SDL_MOUSEMOTION){x=e.motion.x;y=e.motion.y;}else if(e.type!=SDL_MOUSEWHEEL){x=e.button.x;y=e.button.y;}
    if(e.type==SDL_MOUSEWHEEL){input.pointer_x=x;input.pointer_y=y;}
   }
   if(consumed){
    if(e.type==SDL_MOUSEBUTTONUP&&e.button.button==SDL_BUTTON_LEFT){input.pointer_down=false;input.pointer_click=false;input.pointer_valid=true;input.pointer_x=input.pointer_y=-1;}
    if(e.type==SDL_FINGERUP){input.pointer_down=false;input.pointer_click=false;input.pointer_valid=true;input.pointer_x=input.pointer_y=-1;}
    /* Release held keys even when the application consumes their release. */
    if(e.type==SDL_KEYUP||e.type==SDL_CONTROLLERBUTTONUP||e.type==SDL_CONTROLLERDEVICEREMOVED)pso_input_event(&input,&e,x,y);
    continue;
   }
   pso_input_event(&input,&e,x,y);
  }
  if(!running||app.quit)break;
  SDL_Color background={2,7,13,alpha?(Uint8)((a->cyber_alpha*255+50)/100):255};bool gpu_cyber=false;
  SDL_SetRenderDrawColor(r,0,0,0,alpha?0:255);SDL_RenderClear(r);
  if(cyber){PsoCyberPalette palette={background,{13,72,168,255},{26,128,112,255}};pso_cyber_palette(cyber,&palette);
   PsoCyberGrid grid={0};if(g&&alpha&&(!c.grid||pso_cyber_grid(cyber,&grid))&&pso_gles_cyber_begin_layers(g,c.grid?&grid:NULL,background,c.grid)){
    gpu_cyber=true;if(c.cyber.glyphs){PsoCyberGlyphBatch batch={0};if(!pso_cyber_glyph_batch(cyber,now,&batch)||!pso_gles_cyber_glyphs(g,&batch)){if(!pso_cyber_render_layers(cyber,now,PSO_CYBER_LAYER_GLYPHS))goto done;}}
   }else if(!pso_cyber_render_layers(cyber,now,PSO_CYBER_LAYER_CLEAR|(c.grid?PSO_CYBER_LAYER_GRID:0)|(c.cyber.glyphs?PSO_CYBER_LAYER_GLYPHS:0)))goto done;
  }
  pso_input_apply(&input,ui,SDL_GetTicks());pso_begin(ui,now);running=cb?cb->draw(&app,userdata):draw(ui,userdata);pso_end(ui);
  pso_native_window_draw(ui,&native,a->title);SDL_RenderPresent(r);
  if(g){bool ok=gpu_cyber?pso_gles_cyber_present_alpha(g,surface,crt,c.scan/10.f,c.mask/100.f,tuned):alpha?pso_gles_present_alpha_fx(g,surface,crt,c.scan/10.f,c.mask/100.f,tuned):tuned?pso_gles_present_tuned(g,surface,c.scan/10.f,c.mask/100.f,tuned):pso_gles_present(g,surface,crt,c.scan/10.f,c.mask/100.f);if(!ok)goto done;}
  if(a->frame_limit&&++frames>=a->frame_limit)break;
  double left=1.0/a->fps-(double)(SDL_GetPerformanceCounter()-begin)/freq;if(left>0)SDL_Delay((Uint32)(left*1000));
 }
 result=0;
 done: if(started&&cb&&cb->shutdown)cb->shutdown(&app,userdata);
 pso_image_cache_destroy(app.images);
 if(result)fprintf(stderr,"[PsoApp] Runtime failed: %s\n",SDL_GetError());
 pso_window_memory_close(&memory);pso_native_window_detach(&native);controller_close(&pad);pso_cyber_destroy(cyber);if(ui)pso_destroy(ui);if(r)SDL_DestroyRenderer(r);SDL_FreeSurface(surface);pso_gles_destroy(g);if(w)SDL_DestroyWindow(w);pso_desktop_alpha_reset();SDL_Quit();return result;
}

int pso_app_run(const PsoAppConfig *a,PsoAppDraw draw,void *userdata){return run(a,draw,NULL,userdata);}
int pso_app_run_ex(const PsoAppConfig *a,const PsoAppCallbacks *cb,void *userdata){if(!cb||!cb->draw)return 1;return run(a,NULL,cb,userdata);}
