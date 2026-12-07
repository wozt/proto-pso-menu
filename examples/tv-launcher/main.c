/* 0970: independent desktop TV launcher skeleton. */
#include "psomenu.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define W 1920
#define H 1080
#define N 8
static const char *const names[N]={"Calculator","Media Player","Files","Terminal","Music","Photos","Network","System"};
static const char *const descriptions[N]={
 "Calculator: perform mathematical calculations. This is a prototype application entry; execution will be connected in a later patch.",
 "Play audio and video files.","Browse local files and storage.","Open a terminal.","Listen to music.","View photographs.","Browse network resources.","View system information."};
static const char *const theme_paths[]={"themes/pso-cyan.theme","themes/azure.theme","themes/emerald.theme","themes/amber.theme","themes/violet.theme","themes/monochrome.theme","themes/silver.theme","themes/gold.theme","themes/crimson.theme","themes/cobalt.theme","themes/copper.theme","themes/ice.theme","themes/forest.theme","themes/matrix.theme","themes/mint.theme"};
static const char *const theme_names[]={"Cyan","Azure","Emerald","Amber","Violet","Monochrome","Silver","Gold","Crimson","Cobalt","Copper","Ice","Forest","Matrix","Mint"};
static const char *const langs[]={"English","French"};
static const char *const rates[]={"15","30","60"};
static const int fps_values[]={15,30,60};

typedef struct {int page,theme,language,rate,opacity,previous_app; bool effects,grid,glyphs; PsoList apps,favorites; PsoModal modal; int popup; double selected_at; const char *status;} Launcher;
static void header(Pso *p,Launcher *s,int *next){
 pso_panel(p,(SDL_Rect){24,24,1872,80},NULL);
 pso_text(p,58,47,"TV MENU");
 if(s->page==0){if(pso_button(p,(SDL_Rect){1420,37,220,54},"Settings"))*next=1;if(pso_button(p,(SDL_Rect){1652,37,216,54},"Favorites"))*next=2;}
 else if(pso_button(p,(SDL_Rect){1652,37,216,54},"Back"))*next=0;
}
static void footer(Pso *p,Launcher *s,double t){
 const char *desc=s->page==0?descriptions[s->apps.selected]:s->page==2?"Favorite slots will be assigned to YouTube, Browser and Prime Video.":"Select a setting. Video effects are based on the factory preset.";
 if(s->page==0&&s->previous_app!=s->apps.selected){s->previous_app=s->apps.selected;s->selected_at=t;}
 pso_panel(p,(SDL_Rect){24,984,s->page==0?930:1872,72},NULL);
 pso_text_marquee(p,(SDL_Rect){48,998,s->page==0?882:1824,44},desc,t-s->selected_at,75.f);
 if(s->page==0){pso_panel(p,(SDL_Rect){966,984,930,72},NULL);pso_text_ellipsis(p,(SDL_Rect){990,998,882,44},"Arrows: navigate | Enter: select | Tab: focus | F1/F2: pages",PSO_TEXT_LEFT);}
}
static void draw(Pso *p,Launcher *s,SDL_Texture **icons,double t){
 int next=s->page; bool modal=s->popup!=0; pso_begin(p,t); if(modal)pso_modal_begin(p,&s->modal);
 header(p,s,&next);pso_panel(p,(SDL_Rect){24,116,1872,856},NULL);
 if(s->page==0){
  if(pso_icon_grid(p,(SDL_Rect){58,144,1804,798},names,icons,N,4,&s->apps))s->status="Launch simulated (not connected)";
  if(s->status)pso_text_ellipsis(p,(SDL_Rect){70,920,1780,38},s->status,PSO_TEXT_CENTER);
 }else if(s->page==1){
  pso_choice(p,(SDL_Rect){100,206,1720,90},"Language (preview)",langs,2,&s->language);
  if(pso_button(p,(SDL_Rect){100,320,1720,90},"Video effects"))s->popup=1;
  pso_choice(p,(SDL_Rect){100,434,1720,90},"Menu color",theme_names,15,&s->theme);
  pso_slider(p,(SDL_Rect){100,548,1720,90},"Opacity",&s->opacity,0,100);
 }else{
  const char *const labels[]={"YouTube: empty","Browser: empty","Prime Video: empty"};
  pso_icon_grid(p,(SDL_Rect){230,290,1460,490},labels,NULL,3,3,&s->favorites);
 }
 footer(p,s,t);
 if(modal){
  pso_modal_foreground(p);pso_panel(p,(SDL_Rect){480,240,960,600},"VIDEO EFFECTS - PREVIEW");
  pso_toggle(p,(SDL_Rect){530,340,860,64},"Cyber grid",&s->grid);
  pso_toggle(p,(SDL_Rect){530,420,860,64},"Cyber glyphs",&s->glyphs);
  pso_choice(p,(SDL_Rect){530,500,860,64},"FPS limit",rates,3,&s->rate);
  pso_text_ellipsis(p,(SDL_Rect){530,580,860,52},"CRT / retro FX: deferred to the next prototype patch",PSO_TEXT_LEFT);
  bool close=pso_button(p,(SDL_Rect){530,690,860,64},"Back")||pso_back(p);
  pso_modal_end(p,&s->modal,close);if(close)s->popup=0;
 }else if(s->page!=0&&pso_back(p))next=0;
 pso_end(p);
 if(next!=s->page){s->page=next;s->status=NULL;pso_focus_reset(p);}
}
static SDL_Texture *placeholder(SDL_Renderer *r,int i){
 SDL_Surface *surface=SDL_CreateRGBSurfaceWithFormat(0,128,128,32,SDL_PIXELFORMAT_RGBA32);if(!surface)return NULL;
 SDL_FillRect(surface,NULL,SDL_MapRGBA(surface->format,0,0,0,0));
 Uint32 color=SDL_MapRGBA(surface->format,120,225,230,255);
 SDL_Rect a={18,18,92,8},b={18,102,92,8},c={18,18,8,92},d={102,18,8,92};
 SDL_FillRect(surface,&a,color);SDL_FillRect(surface,&b,color);SDL_FillRect(surface,&c,color);SDL_FillRect(surface,&d,color);
 for(int j=0;j<=i;j++){SDL_Rect bar={35+(j%3)*20,39+(j/3)*20,13,13};SDL_FillRect(surface,&bar,color);}
 SDL_Texture *tex=SDL_CreateTextureFromSurface(r,surface);SDL_FreeSurface(surface);return tex;
}
int main(int argc,char **argv){
 bool smoke=false;const char *assets=SDL_getenv("PSO_MENU_ASSET_DIR"),*font=SDL_getenv("PSO_FONT");if(!assets)assets=".";
 for(int i=1;i<argc;i++){if(!strcmp(argv[i],"--smoke"))smoke=true;else if(!strcmp(argv[i],"--assets")&&i+1<argc)assets=argv[++i];else {fprintf(stderr,"Usage: %s [--smoke] [--assets DIR]\n",argv[0]);return 2;}}
 char path[4096],font_path[4096];if(!font){snprintf(font_path,sizeof font_path,"%s/assets/fonts/Rajdhani-Regular.ttf",assets);font=font_path;}
 PsoConfig config;if(!pso_config_load_factory(assets,&config)){fprintf(stderr,"Cannot load Sweet Spot from %s\n",assets);return 1;}
 if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_GAMECONTROLLER)!=0){fprintf(stderr,"SDL: %s\n",SDL_GetError());return 1;}
 SDL_Window *window=SDL_CreateWindow("PSO TV Launcher - 0970",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,1280,720,SDL_WINDOW_RESIZABLE|(smoke?SDL_WINDOW_HIDDEN:0));
 SDL_Renderer *r=window?SDL_CreateRenderer(window,-1,SDL_RENDERER_ACCELERATED):NULL;if(window&&!r)r=SDL_CreateRenderer(window,-1,SDL_RENDERER_SOFTWARE);
 Pso *p=NULL;PsoCyber *cyber=NULL;SDL_Texture *icons[N]={0};SDL_GameController *controller=NULL;int result=1;
 if(!r||SDL_RenderSetLogicalSize(r,W,H)!=0)goto done;
 p=pso_create(r,font,32);cyber=pso_cyber_create(r,font);if(!p||!cyber)goto done;
 const char *atlas=SDL_getenv("PSO_GLYPH_ATLAS");if(!atlas){snprintf(path,sizeof path,"%s/assets/pso-glyph-demo-atlas.bmp",assets);atlas=path;}if(!pso_cyber_load_atlas(cyber,atlas))fprintf(stderr,"Glyph atlas unavailable; using font fallback\n");
 for(int i=0;i<N;i++){icons[i]=placeholder(r,i);if(!icons[i])goto done;}
 PsoTheme theme;pso_get_theme(p,&theme);PsoTheme initial=theme;theme.fill=(SDL_Color){config.red,config.green,config.blue,255};initial=theme;
 pso_panel_material(p,(PsoPanelMaterial){config.thickness,config.gap,config.contrast,config.gradient,config.radius});
 pso_frame_material(p,(PsoFrameMaterial){(PsoFrameStyle)config.frame_style,config.frame_width,config.frame_shadow_depth,config.frame_shadow,config.frame_highlight});pso_crt(p,(PsoCrt){0,0,0});
 Launcher s={.rate=2,.opacity=config.opacity,.previous_app=-1,.grid=true,.glyphs=config.cyber.glyphs!=0};PsoInput input;pso_input_init(&input,NULL);
 for(int i=0;i<SDL_NumJoysticks()&&!controller;i++)if(SDL_IsGameController(i))controller=SDL_GameControllerOpen(i);
 int applied=-1,frames=0;bool running=true;Uint64 freq=SDL_GetPerformanceFrequency(),start=SDL_GetPerformanceCounter();
 while(running){Uint64 frame=SDL_GetPerformanceCounter();double t=(double)(frame-start)/freq;SDL_Event e;
  while(SDL_PollEvent(&e)){
   if(e.type==SDL_QUIT){running=false;continue;}
   if(e.type==SDL_CONTROLLERDEVICEADDED&&!controller&&SDL_IsGameController(e.cdevice.which))controller=SDL_GameControllerOpen(e.cdevice.which);
   if(e.type==SDL_CONTROLLERDEVICEREMOVED&&controller&&SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(controller))==e.cdevice.which){SDL_GameControllerClose(controller);controller=NULL;}
   if(e.type==SDL_KEYDOWN&&!e.key.repeat&&!s.popup){SDL_Keycode key=e.key.keysym.sym;if(key==SDLK_F1||key==SDLK_F2){s.page=key==SDLK_F1?1:2;pso_focus_reset(p);continue;}if(key==SDLK_TAB){int count=s.page==0?3:s.page==1?5:2;pso_focus_set(p,(pso_focus_index(p)+1)%count);continue;}}
   int x=0,y=0;if(e.type==SDL_MOUSEMOTION){x=e.motion.x;y=e.motion.y;}else if(e.type==SDL_MOUSEBUTTONDOWN||e.type==SDL_MOUSEBUTTONUP){x=e.button.x;y=e.button.y;}else SDL_GetMouseState(&x,&y);
   /* SDL renderer logical size already transforms mouse event coordinates. */
   pso_input_event(&input,&e,x,y);
  }
  if(!running)break;
  if(smoke){s.page=frames%3;s.popup=frames==3?1:0;if(frames==3)s.page=1;pso_focus_reset(p);}
  if(applied!=s.theme){theme=initial;if(s.theme){snprintf(path,sizeof path,"%s/%s",assets,theme_paths[s.theme]);if(!pso_theme_load_file(path,&theme))theme=initial;}applied=s.theme;}
  theme.fill.a=(Uint8)(s.opacity*255/100);pso_theme(p,theme);
  pso_cyber_configure(cyber,&config.cyber);
  if(!pso_cyber_render_layers(cyber,t,PSO_CYBER_LAYER_CLEAR|(s.grid?PSO_CYBER_LAYER_GRID:0)|(s.glyphs?PSO_CYBER_LAYER_GLYPHS:0)))goto done;
  pso_input_apply(&input,p,SDL_GetTicks());draw(p,&s,icons,t);SDL_RenderPresent(r);
  if(smoke&&++frames>=4)break;
  double elapsed=(double)(SDL_GetPerformanceCounter()-frame)/freq;double remaining=1.0/fps_values[s.rate]-elapsed;if(remaining>0)SDL_Delay((Uint32)(remaining*1000.0));
 }
 result=0;
 done: if(controller)SDL_GameControllerClose(controller);for(int i=0;i<N;i++)SDL_DestroyTexture(icons[i]);pso_cyber_destroy(cyber);if(p)pso_destroy(p);if(r)SDL_DestroyRenderer(r);if(window)SDL_DestroyWindow(window);SDL_Quit();return result;
}
