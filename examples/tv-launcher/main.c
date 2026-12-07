/* 0970: independent desktop TV launcher skeleton. */
#include "psomenu.h"
#include "../../presets/sweetspot_ui.h"
#include "../../presets/sweetspot_palette.h"
#include "pso_gles.h"
#include "pso_control_icons.h"
#include "pso_image.h"
#include "pso_extra.h"
#include <errno.h>
/* 0975 SDK desktop alpha */
/* 0973 controls */
/* 0974 alpha FX */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define W 1920
#define H 1080
#include "tv_i18n.h"
#define TV_APP_TR(x) tv_tr(x)
#include "app_registry.h"
#undef TV_APP_TR
static const char *const theme_paths[]={"themes/pso-cyan.theme","themes/azure.theme","themes/emerald.theme","themes/amber.theme","themes/violet.theme","themes/monochrome.theme","themes/silver.theme","themes/gold.theme","themes/crimson.theme","themes/cobalt.theme","themes/copper.theme","themes/ice.theme","themes/forest.theme","themes/matrix.theme","themes/mint.theme"};
static const char *const theme_names[]={"Cyan","Azure","Emerald","Amber","Violet","Monochrome","Silver","Gold","Crimson","Cobalt","Copper","Ice","Forest","Matrix","Mint"};
static const char *translated_names[N],*translated_descriptions[N],*translated_themes[15];
static const char *const rates[]={"15","30","60"};
static const int fps_values[]={15,30,60};

typedef struct {int page,theme,language,rate,opacity,previous_app; bool effects,grid,glyphs,crt; PsoList apps,favorites; PsoModal modal; int popup, slots[3], context_app, context_slot; bool cyber_on, alpha_available, controller_used, test_mode; double selected_at; const char *status; PsoControlIcons *prompts; const PsoInputBindings *bindings; int prompt_page,prompt_popup; bool prompt_controller; double prompt_at;} Launcher;
#include "settings_store.h"
#include "app_manager.h"
static const char *const slot_names[]={"YouTube","Browser","Prime Video"};
static SDL_Rect grid_rect(int page){return page==0?(SDL_Rect){PSO_SS_MARGIN+PSO_SS_GRID_INSET,PSO_SS_GRID_TOP,W-2*(PSO_SS_MARGIN+PSO_SS_GRID_INSET),PSO_SS_GRID_HEIGHT}:(SDL_Rect){230,290,1460,490};}
static int card_hit(int page,int x,int y){SDL_Rect r=grid_rect(page);int cols=page==0?4:3,rows=page==0?3:1,gap=PSO_SS_GAP;int cw=(r.w-(cols-1)*gap)/cols,ch=(r.h-(rows-1)*gap)/rows;for(int i=0;i<cols*rows;i++){SDL_Rect b={r.x+(i%cols)*(cw+gap),r.y+(i/cols)*(ch+gap),cw,ch};SDL_Point pt={x,y};if(SDL_PointInRect(&pt,&b))return i;}return -1;}
static void open_context(Launcher *s,int i){if(s->popup||i<0)return;if(s->page==0&&i<app_count){s->context_app=i;s->context_slot=-1;s->apps.selected=i;s->popup=2;}else if(s->page==2&&i<3&&s->slots[i]>=0){s->context_app=s->slots[i];s->context_slot=i;s->favorites.selected=i;s->popup=2;}}
static void header(Pso *p,Launcher *s,int *next){
 pso_panel(p,(SDL_Rect){PSO_SS_MARGIN,24,W-2*PSO_SS_MARGIN,PSO_SS_HEADER},NULL);
 pso_text(p,80,48,tv_tr(s->page==3?"Manage applications":"TV MENU"));
 if(s->page==0){if(pso_button(p,(SDL_Rect){1370,40,230,54},tv_tr("Settings")))*next=1;if(pso_button(p,(SDL_Rect){1610,40,230,54},tv_tr("Favorites")))*next=2;}
 else if(s->page!=3||manager.mode==0){if(pso_button(p,(SDL_Rect){1610,40,230,54},tv_tr("Back")))*next=s->page==3?1:0;}
}
static void footer(Pso *p,Launcher *s,double t){
 PsoControlHint hints[16];int n=0;bool pad=s->controller_used;
 if(s->prompt_page!=s->page||s->prompt_popup!=s->popup||s->prompt_controller!=pad){s->prompt_page=s->page;s->prompt_popup=s->popup;s->prompt_controller=pad;s->prompt_at=t;}
 for(int i=0;i<4;i++)hints[n++]=pso_control_action(s->prompts,s->bindings,(PsoAction)i,pad,i==0?tv_tr("Up"):i==1?tv_tr("Down"):i==2?tv_tr("Left"):tv_tr("Right"));
 hints[n++]=pso_control_action(s->prompts,s->bindings,PSO_OK,pad,s->popup||s->page==1||s->page==3?tv_tr("Select"):tv_tr("Launch"));
 if(s->popup||s->page!=0)hints[n++]=pso_control_action(s->prompts,s->bindings,PSO_BACK,pad,tv_tr("Back"));
 if(!s->popup&&(s->page==0||s->page==2)){
  if(pad)hints[n++]=pso_control_button(s->prompts,SDL_CONTROLLER_BUTTON_X,tv_tr("Options"));
  else {hints[n++]=pso_control_named(s->prompts,"mouse_right","RMB",tv_tr("Options"));hints[n++]=pso_control_key(s->prompts,SDLK_F4,tv_tr("Options"));}
 }
 if(!pad){hints[n++]=pso_control_named(s->prompts,"mouse_left","LMB",tv_tr("Select"));if(!s->popup){hints[n++]=pso_control_key(s->prompts,SDLK_TAB,tv_tr("Focus"));hints[n++]=pso_control_key(s->prompts,SDLK_F1,tv_tr("Settings"));hints[n++]=pso_control_key(s->prompts,SDLK_F2,tv_tr("Favorites"));}}
 const char *desc=s->page==0?(s->status?tv_tr(s->status):translated_descriptions[s->apps.selected]):s->page==2?(s->status?tv_tr(s->status):(s->favorites.selected>=0&&s->favorites.selected<3&&s->slots[s->favorites.selected]>=0?translated_descriptions[s->slots[s->favorites.selected]]:tv_tr("No application assigned"))):(s->status?tv_tr(s->status):tv_tr("Select a setting. Video effects are based on the factory preset."));
 if(s->page==3)desc=tv_tr(manager.status?manager.status:!manager.writable?"Registry read-only":"Manage installed applications");
 if(s->page==0&&s->previous_app!=s->apps.selected){s->previous_app=s->apps.selected;s->selected_at=t;s->status=NULL;desc=translated_descriptions[s->apps.selected];}
 pso_panel(p,(SDL_Rect){PSO_SS_MARGIN,980,902,PSO_SS_FOOTER},NULL);
 pso_text_marquee(p,(SDL_Rect){72,996,854,44},desc,t-s->selected_at,75.f);
 pso_panel(p,(SDL_Rect){970,980,902,PSO_SS_FOOTER},NULL);pso_controls_marquee(p,(SDL_Rect){994,996,854,44},hints,n,t-s->prompt_at,PSO_SS_MARQUEE_SPEED);
}
static void draw(Pso *p,Launcher *s,SDL_Texture **icons,double t){
 int next=s->page; bool modal=s->popup!=0; pso_begin(p,t); if(modal)pso_modal_begin(p,&s->modal);
 header(p,s,&next);if(s->page==0){PsoTheme saved,outline;pso_get_theme(p,&saved);outline=saved;outline.fill.a=0;pso_theme(p,outline);pso_panel(p,(SDL_Rect){PSO_SS_MARGIN,132,W-2*PSO_SS_MARGIN,828},NULL);pso_theme(p,saved);}else pso_panel(p,(SDL_Rect){PSO_SS_MARGIN,132,W-2*PSO_SS_MARGIN,828},NULL);
 if(s->page==0){
  if(pso_icon_cards(p,grid_rect(0),translated_names,icons,app_count,4,3,PSO_SS_GAP,&s->apps.selected))s->status=app_launch(s->apps.selected,s->test_mode);
  /* Launch feedback is shown in the footer, not over the cards. */
 }else if(s->page==1){
  pso_choice(p,(SDL_Rect){100,206,1720,90},tv_tr("Language"),tv_language_names,TV_LANG_COUNT,&s->language);
  if(pso_button(p,(SDL_Rect){100,320,1720,90},tv_tr("Video effects")))s->popup=1;
  pso_choice(p,(SDL_Rect){100,434,1720,90},tv_tr("Menu color"),translated_themes,15,&s->theme);
  pso_slider(p,(SDL_Rect){100,548,1720,90},tv_tr("Opacity"),&s->opacity,0,100);
  pso_separator(p,(SDL_Rect){100,660,1720,8});
  if(pso_button(p,(SDL_Rect){100,688,1720,90},tv_tr("Save settings")))s->status=!s->test_mode&&tv_settings_save(s)?"Settings saved":"Settings not saved";
  if(pso_button(p,(SDL_Rect){100,792,1720,90},tv_tr("Load settings")))s->status=!s->test_mode&&tv_settings_load(s)?"Settings loaded":"No valid saved settings";
  if(pso_button(p,(SDL_Rect){100,898,1720,52},tv_tr("Manage applications"))){next=3;manager.status=NULL;}
 }else if(s->page==3){if(manager_draw(p,s))next=1;}else{
  const char *labels[3];SDL_Texture *textures[3];
  for(int i=0;i<3;i++){int app=s->slots[i];labels[i]=app>=0?translated_names[app]:NULL;textures[i]=app>=0?icons[app]:NULL;pso_text_aligned(p,(SDL_Rect){230+i*493,220,474,52},tv_tr(slot_names[i]),PSO_TEXT_CENTER);}
  if(pso_icon_cards(p,grid_rect(2),labels,textures,3,3,1,PSO_SS_GAP,&s->favorites.selected))s->status=app_launch(s->slots[s->favorites.selected],s->test_mode);
 }
 footer(p,s,t);
 if(modal){
  pso_modal_foreground(p);int target=s->popup;bool close=false;
  pso_panel(p,(SDL_Rect){480,200,960,680},s->popup==1?tv_tr("VIDEO EFFECTS"):s->popup==2?translated_names[s->context_app]:s->popup==3?tv_tr("ASSIGN FAVORITE"):tv_tr("APPLICATION INFO"));
  if(s->popup==1){
   pso_widget_enabled(p,s->alpha_available);pso_toggle(p,(SDL_Rect){530,290,860,58},tv_tr("Cyber Background"),&s->cyber_on);pso_widget_enabled(p,true);
   if(!s->alpha_available)pso_text_ellipsis(p,(SDL_Rect){530,350,860,40},tv_tr("Desktop alpha unavailable on this backend"),PSO_TEXT_LEFT);
   pso_toggle(p,(SDL_Rect){530,400,860,58},tv_tr("Cyber grid"),&s->grid);
   pso_toggle(p,(SDL_Rect){530,470,860,58},tv_tr("Cyber glyphs"),&s->glyphs);
   pso_choice(p,(SDL_Rect){530,540,860,58},tv_tr("FPS limit"),rates,3,&s->rate);
   pso_toggle(p,(SDL_Rect){530,610,860,58},tv_tr("CRT / Sweet Spot FX"),&s->crt);
  }else if(s->popup==2){
   if(pso_button(p,(SDL_Rect){530,320,860,64},s->context_slot<0?tv_tr("Add to favorites"):tv_tr("Remove from favorites"))){if(s->context_slot<0)target=3;else{s->slots[s->context_slot]=-1;close=true;}}
   if(pso_button(p,(SDL_Rect){530,400,860,64},tv_tr("Information")))target=4;
  }else if(s->popup==3){
   for(int i=0;i<3;i++){char label[160];snprintf(label,sizeof label,"%s : %s",tv_tr(slot_names[i]),s->slots[i]<0?tv_tr("Empty"):translated_names[s->slots[i]]);if(pso_button(p,(SDL_Rect){530,320+i*80,860,64},label)){for(int j=0;j<3;j++)if(s->slots[j]==s->context_app)s->slots[j]=-1;s->slots[i]=s->context_app;close=true;}}
  }else{pso_key_value(p,(SDL_Rect){530,320,860,60},tv_tr("Name"),translated_names[s->context_app]);char executable[4096],metadata[128];app_info(s->context_app,executable,sizeof executable,metadata,sizeof metadata);pso_key_value(p,(SDL_Rect){530,390,860,60},tv_tr("Size / date"),metadata);pso_text_ellipsis(p,(SDL_Rect){530,455,860,50},executable,PSO_TEXT_LEFT);pso_text_wrapped(p,(SDL_Rect){530,520,860,170},translated_descriptions[s->context_app],45,3);}
  if(pso_button(p,(SDL_Rect){530,760,860,64},tv_tr("Back"))||pso_back(p))close=true;
  if(close||target!=s->popup){pso_modal_end(p,&s->modal,true);s->popup=close?0:target;}else pso_modal_end(p,&s->modal,false);
 }else if(s->page!=0&&s->page!=3&&pso_back(p))next=0;
 pso_end(p);
 if(next!=s->page){if(s->page==3)manager_exit_editor(p);s->page=next;s->status=NULL;pso_focus_reset(p);}
}
static SDL_Texture *placeholder(SDL_Renderer *r,int i){
 SDL_Surface *surface=SDL_CreateRGBSurfaceWithFormat(0,128,128,32,SDL_PIXELFORMAT_RGBA32);if(!surface)return NULL;
 SDL_FillRect(surface,NULL,SDL_MapRGBA(surface->format,0,0,0,0));
 Uint32 color=SDL_MapRGBA(surface->format,120,225,230,255);
 SDL_Rect a={18,18,92,8},b={18,102,92,8},c={18,18,8,92},d={102,18,8,92};
 SDL_FillRect(surface,&a,color);SDL_FillRect(surface,&b,color);SDL_FillRect(surface,&c,color);SDL_FillRect(surface,&d,color);
 for(int j=0;j<=i;j++){SDL_Rect bar={35+(j%3)*20,39+(j/3)*20,13,13};SDL_FillRect(surface,&bar,color);}
 SDL_Texture *tex=SDL_CreateTextureFromSurface(r,surface);SDL_FreeSurface(surface);if(tex)SDL_SetTextureBlendMode(tex,SDL_BLENDMODE_BLEND);return tex;
}
static bool reload_icons(SDL_Renderer *r,const char *assets,SDL_Texture **icons){
 for(int i=0;i<N;i++){SDL_DestroyTexture(icons[i]);icons[i]=NULL;}
 for(int i=0;i<app_count;i++){char path[4096];int k=apps[i].icon[0]=='/'?snprintf(path,sizeof path,"%s",apps[i].icon):snprintf(path,sizeof path,"%s/%s",assets,apps[i].icon);if(*apps[i].icon&&k>0&&(size_t)k<sizeof path)icons[i]=pso_image_load(r,path);if(!icons[i])icons[i]=placeholder(r,i);if(!icons[i])return false;}return true;
}
int main(int argc,char **argv){
 bool smoke=false,force_gl=false;const char *assets=SDL_getenv("PSO_MENU_ASSET_DIR"),*font=SDL_getenv("PSO_FONT");if(!assets)assets=".";
 for(int i=1;i<argc;i++){if(!strcmp(argv[i],"--smoke"))smoke=true;else if(!strcmp(argv[i],"--gl-smoke")){smoke=true;force_gl=true;}else if(!strcmp(argv[i],"--assets")&&i+1<argc)assets=argv[++i];else {fprintf(stderr,"Usage: %s [--smoke|--gl-smoke] [--assets DIR]\n",argv[0]);return 2;}}
 char path[4096],font_path[4096];if(!font)font=PSO_SS_FONT_PATH; (void)font_path;
 /* 0972 preset path */
 PsoConfig config;
 int preset_n=snprintf(path,sizeof path,"%s/presets/sweetspot.conf",assets);
 if(preset_n<0||(size_t)preset_n>=sizeof path||!pso_config_load_path(path,&config)){fprintf(stderr,"Cannot load Sweet Spot from %s\n",assets);return 1;}
 const char *registry=SDL_getenv("PSO_TV_APPS");
 if(!smoke&&!registry){char *dir=SDL_GetPrefPath("wozt","pso-tv-launcher");if(dir){int n=snprintf(manager.path,sizeof manager.path,"%sapps.conf",dir);SDL_free(dir);manager.writable=n>0&&(size_t)n<sizeof manager.path;}if(manager.writable){FILE *probe=fopen(manager.path,"rb");if(probe){fclose(probe);registry=manager.path;}else if(errno!=ENOENT)manager.writable=false;}}
 if(!registry||smoke){snprintf(path,sizeof path,"%s/assets/tv-apps/apps.conf",assets);registry=path;}
 if(!app_registry_load(registry)){fprintf(stderr,"Invalid application registry: %s\n",registry);if(registry!=manager.path)return 1;manager.writable=false;snprintf(path,sizeof path,"%s/assets/tv-apps/apps.conf",assets);if(!app_registry_load(path))return 1;}
 tv_catalogs_load(assets);
 pso_desktop_alpha_init_hints();
 if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_GAMECONTROLLER)!=0){fprintf(stderr,"SDL: %s\n",SDL_GetError());return 1;}
 SDL_Window *window=NULL;SDL_Renderer *r=NULL;SDL_Surface *surface=NULL;PsoGles *gl=NULL;
 bool want_gl=!smoke||force_gl; bool alpha_requested=want_gl&&!smoke&&pso_desktop_alpha_prepare();
 if(want_gl){
  retry_gles: SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE,alpha_requested?8:0);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,2);SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,0);
  window=SDL_CreateWindow("PSO TV Launcher - 0980",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,1280,720,SDL_WINDOW_OPENGL|SDL_WINDOW_RESIZABLE|(smoke?SDL_WINDOW_HIDDEN:0));
  snprintf(path,sizeof path,"%s/shaders/zfast_crt_geo_alpha.glsl",assets);
  if(window)gl=pso_gles_create(window,path,W,H);
  if(gl&&config.tuned){snprintf(path,sizeof path,"%s/shaders/zfast_crt_geo_tuned_alpha.glsl",assets);if(!pso_gles_load_tuned(gl,path)){pso_gles_destroy(gl);gl=NULL;}}
  if(gl){surface=SDL_CreateRGBSurfaceWithFormat(0,W,H,32,SDL_PIXELFORMAT_RGBA32);if(surface)r=SDL_CreateSoftwareRenderer(surface);}
  if(!r){pso_gles_destroy(gl);gl=NULL;SDL_FreeSurface(surface);surface=NULL;if(window)SDL_DestroyWindow(window);window=NULL;if(alpha_requested){alpha_requested=false;pso_desktop_alpha_reset();goto retry_gles;}}
 }
 if(!r&&!force_gl){pso_desktop_alpha_reset();if(want_gl)fprintf(stderr,"GLES unavailable: SDL fallback, CRT/retro FX unavailable\n");
  window=SDL_CreateWindow("PSO TV Launcher - 0980 (SDL)",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,1280,720,SDL_WINDOW_RESIZABLE|(smoke?SDL_WINDOW_HIDDEN:0));
  if(window)r=SDL_CreateRenderer(window,-1,SDL_RENDERER_SOFTWARE);}
 Pso *p=NULL;PsoControlIcons *prompts=NULL;PsoCyber *cyber=NULL;SDL_Texture *icons[N]={0};SDL_GameController *controller=NULL;int result=1;
 if(!r||SDL_RenderSetLogicalSize(r,W,H)!=0)goto done;
 p=pso_create(r,font,PSO_SS_FONT_SIZE);cyber=pso_cyber_create(r,font);if(!p||!cyber)goto done;
 const char *atlas=SDL_getenv("PSO_GLYPH_ATLAS");if(!atlas){snprintf(path,sizeof path,"%s/assets/pso-glyph-demo-atlas.bmp",assets);atlas=path;}if(!pso_cyber_load_atlas(cyber,atlas))fprintf(stderr,"Glyph atlas unavailable; using font fallback\n");
 if(!reload_icons(r,assets,icons))goto done;
 PsoTheme theme;pso_get_theme(p,&theme);PsoTheme initial=theme;theme.fill=(SDL_Color){config.red,config.green,config.blue,255};initial=theme;
 pso_panel_material(p,(PsoPanelMaterial){config.thickness,config.gap,config.contrast,config.gradient,config.radius});
 pso_frame_material(p,(PsoFrameMaterial){(PsoFrameStyle)config.frame_style,config.frame_width,config.frame_shadow_depth,config.frame_shadow,config.frame_highlight});pso_crt(p,(PsoCrt){0,0,config.jitter/100.f});
 Launcher s={.rate=2,.opacity=config.opacity,.previous_app=-1,.grid=true,.glyphs=config.cyber.glyphs!=0,.crt=config.crt,.slots={-1,-1,-1},.context_slot=-1,.cyber_on=true,.alpha_available=gl&&alpha_requested&&pso_desktop_alpha_check(window)};PsoInput input;pso_input_init(&input,NULL);s.test_mode=smoke;if(!smoke)tv_settings_load(&s);
 snprintf(path,sizeof path,"%s/assets/controls/kenney",assets);prompts=pso_control_icons_create(r,path);s.prompts=prompts;s.bindings=&input.bindings;
 for(int i=0;i<SDL_NumJoysticks()&&!controller;i++)if(SDL_IsGameController(i))controller=SDL_GameControllerOpen(i);
 PsoGlesTuning tuning={.warp_x=config.warp_x/10000.f,.warp_y=config.warp_y/10000.f,.vignette=config.vignette/100.f,.corner=config.corner/10000.f,.gamma=config.gamma/100.f,.sharpness=config.sharpness/100.f,.phosphor=config.phosphor/100.f,.compensation=config.compensation/100.f,.flicker=config.flicker/100.f,.virtual_lines=(float)config.lines,.cross_strength=config.cross/100.f,.cross_frequency=config.frequency/100.f,.cross_softness=config.softness/100.f};
 int applied=-1,frames=0,applied_language=-1; char unicode_font[4096];
 int unicode_n=snprintf(unicode_font,sizeof unicode_font,"%s/assets/fonts/Unifont-18.0.02.otf",assets);bool running=true;Uint64 freq=SDL_GetPerformanceFrequency(),start=SDL_GetPerformanceCounter();
 while(running){Uint64 frame=SDL_GetPerformanceCounter();double t=(double)(frame-start)/freq;SDL_Event e;
  while(SDL_PollEvent(&e)){
   if(e.type==SDL_QUIT){running=false;continue;}
   if(e.type==SDL_CONTROLLERDEVICEADDED&&!controller&&SDL_IsGameController(e.cdevice.which))controller=SDL_GameControllerOpen(e.cdevice.which);
   if(e.type==SDL_CONTROLLERDEVICEREMOVED&&controller&&SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(controller))==e.cdevice.which){SDL_GameControllerClose(controller);controller=NULL;}
   if(e.type==SDL_KEYDOWN||e.type==SDL_MOUSEBUTTONDOWN||e.type==SDL_MOUSEMOTION)s.controller_used=false;
   if(e.type==SDL_CONTROLLERBUTTONDOWN||(e.type==SDL_CONTROLLERAXISMOTION&&(e.caxis.value>input.bindings.axis_threshold||e.caxis.value< -input.bindings.axis_threshold)))s.controller_used=true;
   if(s.page==3&&manager_event(&e))continue;
   if(s.page!=3&&!s.popup&&((e.type==SDL_KEYDOWN&&!e.key.repeat&&e.key.keysym.sym==SDLK_F4)||(e.type==SDL_CONTROLLERBUTTONDOWN&&e.cbutton.button==SDL_CONTROLLER_BUTTON_X))){open_context(&s,s.page==0?s.apps.selected:s.favorites.selected);continue;}
   if(s.page!=3&&e.type==SDL_KEYDOWN&&!e.key.repeat&&!s.popup){SDL_Keycode key=e.key.keysym.sym;if(key==SDLK_F1||key==SDLK_F2){s.page=key==SDLK_F1?1:2;pso_focus_reset(p);continue;}if(key==SDLK_TAB){int count=s.page==0?app_count+2:s.page==1?8:1+(s.slots[0]>=0)+(s.slots[1]>=0)+(s.slots[2]>=0);pso_focus_set(p,(pso_focus_index(p)+1)%count);continue;}}
   int x=0,y=0;if(e.type==SDL_MOUSEMOTION){x=e.motion.x;y=e.motion.y;}else if(e.type==SDL_MOUSEBUTTONDOWN||e.type==SDL_MOUSEBUTTONUP){x=e.button.x;y=e.button.y;}else SDL_GetMouseState(&x,&y);
   /* SDL renderer logical size already transforms mouse event coordinates. */
   if(gl&&(e.type==SDL_MOUSEMOTION||e.type==SDL_MOUSEBUTTONDOWN||e.type==SDL_MOUSEBUTTONUP||e.type==SDL_MOUSEWHEEL)){
    int lx,ly;if(s.crt&&config.tuned)pso_gles_pointer_tuned(gl,x,y,&tuning,&lx,&ly);else pso_gles_pointer(gl,x,y,s.crt,&lx,&ly);x=lx;y=ly;
   }
   if((e.type==SDL_MOUSEBUTTONDOWN||e.type==SDL_MOUSEBUTTONUP)&&e.button.button==SDL_BUTTON_RIGHT){if(e.type==SDL_MOUSEBUTTONDOWN&&(s.page==0||s.page==2))open_context(&s,card_hit(s.page,x,y));continue;}
   pso_input_event(&input,&e,x,y);
  }
  if(!running)break;
  app_reap();
  if(smoke){s.page=frames%3;s.popup=frames==3?1:0;if(frames==3)s.page=1;if(frames>=4){s.page=3;s.popup=0;if(frames==5)manager_begin(p,0);}pso_focus_reset(p);}
  if(manager.changed){if(!reload_icons(r,assets,icons))goto done;manager.changed=false;applied_language=-1;}
  if(applied_language!=s.language){
   bool cjk=s.language>=7;const char *wanted=cjk&&unicode_n>0&&(size_t)unicode_n<sizeof unicode_font?unicode_font:font;
   if(!pso_set_font_path(p,wanted))fprintf(stderr,"[TV i18n] Font switch failed: %s\n",wanted);
   tv_language_set(s.language);applied_language=s.language;s.prompt_at=t;s.selected_at=t;
   for(int i=0;i<app_count;i++){translated_names[i]=tv_tr(names[i]);translated_descriptions[i]=tv_tr(descriptions[i]);}
   for(int i=0;i<15;i++)translated_themes[i]=tv_tr(theme_names[i]);
  }
  if(applied!=s.theme){theme=initial;if(s.theme){snprintf(path,sizeof path,"%s/%s",assets,theme_paths[s.theme]);if(!pso_theme_load_file(path,&theme))theme=initial;}applied=s.theme;}
  PsoTheme visible_theme=theme;visible_theme.fill.a=(Uint8)(s.opacity*255/100);
  visible_theme.track.a=(Uint8)(s.opacity*theme.track.a/100);visible_theme.inner.a=(Uint8)(s.opacity*theme.inner.a/100);
  pso_theme(p,visible_theme);
  if(gl&&!s.crt)pso_crt(p,(PsoCrt){0,0,0});else pso_crt(p,(PsoCrt){0,0,config.jitter/100.f});
  PsoCyberPalette palette=pso_ss_cyber_palettes[s.theme];pso_cyber_palette(cyber,&palette);
  pso_cyber_configure(cyber,&config.cyber);
  if(s.cyber_on){if(!pso_cyber_render_layers(cyber,t,PSO_CYBER_LAYER_CLEAR|(s.grid?PSO_CYBER_LAYER_GRID:0)|(s.glyphs?PSO_CYBER_LAYER_GLYPHS:0)))goto done;}else{SDL_SetRenderDrawColor(r,0,0,0,0);SDL_RenderClear(r);}
  bool cyber_frame=s.cyber_on; static bool previous_cyber=true; if(cyber_frame!=previous_cyber){if(!cyber_frame&&s.alpha_available)pso_desktop_alpha_check(window);previous_cyber=cyber_frame;} pso_input_apply(&input,p,SDL_GetTicks());draw(p,&s,icons,t);SDL_RenderPresent(r);
  if(gl){pso_gles_retro_settings(gl,&config.fx);bool ok=!cyber_frame?pso_gles_present_alpha_fx(gl,surface,s.crt,config.scan/10.f,config.mask/100.f,s.crt&&config.tuned?&tuning:NULL):s.crt&&config.tuned?pso_gles_present_tuned(gl,surface,config.scan/10.f,config.mask/100.f,&tuning):pso_gles_present(gl,surface,s.crt,config.scan/10.f,config.mask/100.f);if(!ok||(force_gl&&cyber_frame&&config.tuned&&s.crt&&!pso_gles_retro_ready(gl)))goto done;}
  if(smoke&&++frames>=6)break;
  double elapsed=(double)(SDL_GetPerformanceCounter()-frame)/freq;double remaining=1.0/fps_values[s.rate]-elapsed;if(remaining>0)SDL_Delay((Uint32)(remaining*1000.0));
 }
 result=0;
 done: pso_virtual_keyboard_session_dispose(&manager.keyboard);pso_control_icons_destroy(prompts);if(controller)SDL_GameControllerClose(controller);for(int i=0;i<N;i++)SDL_DestroyTexture(icons[i]);pso_cyber_destroy(cyber);if(p)pso_destroy(p);if(r)SDL_DestroyRenderer(r);SDL_FreeSurface(surface);pso_gles_destroy(gl);if(window)SDL_DestroyWindow(window);SDL_Quit();return result;
}
