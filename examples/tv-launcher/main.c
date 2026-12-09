#include "pso_native_window.h"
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

typedef struct {int page,theme,language,rate,opacity,previous_app,keyboard_mode,grid_page,context_position,move_position,pointer_x,pointer_y;int opacity_ratio,cyber_alpha;SDL_Window *host_window;char foreground_app[64];bool minimize_pending;bool moving,pointer_used; bool effects,grid,glyphs,crt; PsoList apps,favorites; PsoModal modal; int popup, slots[3], context_app, context_slot; bool cyber_on, alpha_available, controller_used, test_mode; double selected_at; const char *status; PsoControlIcons *prompts; const PsoInputBindings *bindings; int prompt_page,prompt_popup; bool prompt_controller; double prompt_at;} Launcher;
#include "settings_store.h"
#include "app_manager.h"
static const char *const slot_names[]={"YouTube","Browser","Prime Video"};
static SDL_Rect grid_rect(int page){return page==0?(SDL_Rect){PSO_SS_MARGIN+PSO_SS_GRID_INSET,PSO_SS_GRID_TOP,W-2*(PSO_SS_MARGIN+PSO_SS_GRID_INSET),PSO_SS_GRID_HEIGHT}:(SDL_Rect){230,290,1460,490};}
static int card_hit(int page,int x,int y){SDL_Rect r=grid_rect(page);int cols=page==0?TV_COLS:3,rows=page==0?TV_ROWS:1,gap=PSO_SS_GAP;int cw=(r.w-(cols-1)*gap)/cols,ch=(r.h-(rows-1)*gap)/rows;for(int i=0;i<cols*rows;i++){SDL_Rect b={r.x+(i%cols)*(cw+gap),r.y+(i/cols)*(ch+gap),cw,ch};SDL_Point pt={x,y};if(SDL_PointInRect(&pt,&b))return i;}return -1;}
static void open_context(Launcher *s,int i){if(s->popup||s->moving||i<0)return;if(s->page==0&&i<TV_CELLS){s->context_position=s->grid_page*TV_CELLS+i+1;s->context_app=app_at(s->context_position);s->context_slot=-1;s->apps.selected=i;s->popup=s->context_app<0?5:2;}else if(s->page==2&&i<3&&s->slots[i]>=0){s->context_app=s->slots[i];s->context_slot=i;s->favorites.selected=i;s->popup=2;}}
static void change_page(Pso *p,Launcher *s,int delta){int page=s->grid_page+delta;if(page>=0&&page<registry_pages){s->grid_page=page;s->previous_app=-1;s->status=NULL;/* same slot focus */ (void)p;}}
static void header(Pso *p,Launcher *s,int *next){
 pso_panel(p,(SDL_Rect){PSO_SS_MARGIN,48,W-2*PSO_SS_MARGIN,PSO_SS_HEADER},NULL);
 pso_text(p,80,72,tv_tr(s->page==3?(manager.mode==7||manager.mode==8?"Package operation":manager.mode==6?"Uninstall .psoapp":manager.mode>=4?(package_update_index<0?"Install .psoapp":"Update .psoapp"):manager.mode==3?"Remove application":manager.edit_index<0?"Add application":"Edit application"):"TV MENU"));
 if(s->page==0){
  char number[48];snprintf(number,sizeof number,"%d / %d",s->grid_page+1,registry_pages);
  pso_widget_enabled(p,s->grid_page>0);if(pso_button(p,(SDL_Rect){680,64,100,54},"<"))change_page(p,s,-1);
  pso_text_aligned(p,(SDL_Rect){790,64,220,54},number,PSO_TEXT_CENTER);
  pso_widget_enabled(p,s->grid_page+1<registry_pages);if(pso_button(p,(SDL_Rect){1020,64,100,54},">"))change_page(p,s,1);
  pso_widget_enabled(p,!s->moving&&manager.writable&&app_free_position()>0);if(pso_button(p,(SDL_Rect){1150,64,180,54},"+")){manager.add_position=app_free_position();manager_begin(p,-1);*next=3;}
  pso_widget_enabled(p,!s->moving);if(pso_button(p,(SDL_Rect){1370,64,230,54},tv_tr("Settings")))*next=1;if(pso_button(p,(SDL_Rect){1610,64,230,54},tv_tr("Favorites")))*next=2;pso_widget_enabled(p,true);
 }
 else if(s->page!=3){if(pso_button(p,(SDL_Rect){1610,64,230,54},tv_tr("Back")))*next=s->page==3?1:0;}
}
static void footer(Pso *p,Launcher *s,double t){
 PsoControlHint hints[16];int n=0;bool pad=s->controller_used;
 if(s->prompt_page!=s->page||s->prompt_popup!=s->popup||s->prompt_controller!=pad){s->prompt_page=s->page;s->prompt_popup=s->popup;s->prompt_controller=pad;s->prompt_at=t;}
 for(int i=0;i<4;i++)hints[n++]=pso_control_action(s->prompts,s->bindings,(PsoAction)i,pad,i==0?tv_tr("Up"):i==1?tv_tr("Down"):i==2?tv_tr("Left"):tv_tr("Right"));
 hints[n++]=pso_control_action(s->prompts,s->bindings,PSO_OK,pad,s->moving?tv_tr("Drop application"):s->popup||s->page==1||s->page==3?tv_tr("Select"):tv_tr("Launch"));
 if(s->moving||s->popup||s->page!=0)hints[n++]=pso_control_action(s->prompts,s->bindings,PSO_BACK,pad,tv_tr("Back"));
 if(!s->moving&&!s->popup&&(s->page==0||s->page==2)){
  if(pad)hints[n++]=pso_control_button(s->prompts,SDL_CONTROLLER_BUTTON_X,tv_tr("Options"));
  else {hints[n++]=pso_control_named(s->prompts,"mouse_right","RMB",tv_tr("Options"));hints[n++]=pso_control_key(s->prompts,SDLK_F4,tv_tr("Options"));}
 }
 if(!s->popup&&s->page==0){if(pad){hints[n++]=pso_control_button(s->prompts,SDL_CONTROLLER_BUTTON_LEFTSHOULDER,tv_tr("Previous page"));hints[n++]=pso_control_button(s->prompts,SDL_CONTROLLER_BUTTON_RIGHTSHOULDER,tv_tr("Next page"));}else{hints[n++]=pso_control_key(s->prompts,SDLK_PAGEUP,tv_tr("Previous page"));hints[n++]=pso_control_key(s->prompts,SDLK_PAGEDOWN,tv_tr("Next page"));}}
 if(!pad){hints[n++]=pso_control_named(s->prompts,"mouse_left","LMB",tv_tr("Select"));if(!s->popup){hints[n++]=pso_control_key(s->prompts,SDLK_TAB,tv_tr("Focus"));hints[n++]=pso_control_key(s->prompts,SDLK_F1,tv_tr("Settings"));hints[n++]=pso_control_key(s->prompts,SDLK_F2,tv_tr("Favorites"));}}
 int selected=app_at(s->grid_page*TV_CELLS+s->apps.selected+1);
 const char *desc=s->page==0?(s->status?tv_tr(s->status):selected>=0?tv_tr(apps[selected].desc):tv_tr("Empty slot")):s->page==2?(s->status?tv_tr(s->status):(s->favorites.selected>=0&&s->favorites.selected<3&&s->slots[s->favorites.selected]>=0?translated_descriptions[s->slots[s->favorites.selected]]:tv_tr("No application assigned"))):(s->status?tv_tr(s->status):tv_tr("Select a setting. Video effects are based on the factory preset."));
 if(s->page==3)desc=tv_tr(manager.status?manager.status:!manager.writable?"Registry read-only":"Manage installed applications");
 if(s->page==0&&s->previous_app!=s->grid_page*TV_CELLS+s->apps.selected){s->previous_app=s->grid_page*TV_CELLS+s->apps.selected;s->selected_at=t;if(!s->status)desc=selected>=0?tv_tr(apps[selected].desc):tv_tr("Empty slot");}
 if(s->moving)desc=tv_tr("Choose a destination or cancel");
 pso_panel(p,(SDL_Rect){PSO_SS_MARGIN,980,902,PSO_SS_FOOTER},NULL);
 pso_text_marquee(p,(SDL_Rect){72,996,854,44},desc,t-s->selected_at,75.f);
 pso_panel(p,(SDL_Rect){970,980,902,PSO_SS_FOOTER},NULL);pso_controls_marquee(p,(SDL_Rect){994,996,854,44},hints,n,t-s->prompt_at,PSO_SS_MARQUEE_SPEED);
}
static const char *launcher_open(Launcher *s,int index){
 if(s->test_mode)return app_launch(index,true);
 PsoProcess *child=app_running(index);
 if(child){
  if(!pso_native_window_activate_pid(s->host_window,child->pid))return "Application already running";
 }else{
  const char *status=app_launch(index,false);
  if(strcmp(status,"Application started"))return status;
 }
 snprintf(s->foreground_app,sizeof s->foreground_app,"%s",apps[index].id);
 s->minimize_pending=true;return child?"Application activation requested":"Application started";
}
static void launcher_process_tick(Launcher *s){
 if(!s->foreground_app[0])return;
 if(!pso_process_find(&app_processes,s->foreground_app)){
  s->foreground_app[0]=0;s->minimize_pending=false;
  if(SDL_GetWindowFlags(s->host_window)&SDL_WINDOW_MINIMIZED){SDL_RestoreWindow(s->host_window);SDL_RaiseWindow(s->host_window);}
  s->status="Application exited";
 }else if(s->minimize_pending){s->minimize_pending=false;SDL_MinimizeWindow(s->host_window);}
}
static void running_marker(Pso *p,int page,int cell,int index){
 PsoProcess *child=app_running(index);if(!child)return;
 SDL_Rect g=grid_rect(page);int cols=page==0?TV_COLS:3,rows=page==0?TV_ROWS:1;
 int cw=(g.w-(cols-1)*PSO_SS_GAP)/cols,ch=(g.h-(rows-1)*PSO_SS_GAP)/rows;
 /* Use public status widget rather than changing the renderer state. */
 pso_status(p,(SDL_Rect){g.x+(cell%cols)*(cw+PSO_SS_GAP)+8,g.y+(cell/cols)*(ch+PSO_SS_GAP)+8,18,18},"",child->stopping?(SDL_Color){235,175,70,255}:(SDL_Color){108,224,91,255});
}
static void draw(Pso *p,Launcher *s,SDL_Renderer *renderer,SDL_Texture **icons,double t){
 int next=s->page; bool modal=s->popup!=0; pso_begin(p,t); if(modal)pso_modal_begin(p,&s->modal);
 PsoTheme base;pso_get_theme(p,&base);unsigned depth=s->page==0?0:s->page==3?(manager.mode==2?3:2):1;
 pso_theme(p,pso_theme_opacity(base,pso_opacity_level(s->opacity,s->opacity_ratio,depth)));
 if(s->page==3&&manager.keyboard.active)pso_modal_begin(p,&manager.keyboard_modal);
 header(p,s,&next);if(s->page==0){PsoTheme saved,outline;pso_get_theme(p,&saved);outline=saved;outline.fill.a=0;pso_theme(p,outline);pso_panel(p,(SDL_Rect){PSO_SS_MARGIN,140,W-2*PSO_SS_MARGIN,820},NULL);pso_theme(p,saved);}else pso_panel(p,(SDL_Rect){PSO_SS_MARGIN,140,W-2*PSO_SS_MARGIN,820},NULL);
 if(s->page==0){
  const char *labels[TV_CELLS];SDL_Texture *textures[TV_CELLS];
  for(int i=0;i<TV_CELLS;i++){int pos=s->grid_page*TV_CELLS+i+1,a=app_at(pos);labels[i]=a>=0&&(!s->moving||pos!=s->move_position)?tv_tr(apps[a].name):NULL;textures[i]=a>=0?icons[a]:NULL;}
  if(pso_icon_cards_selectable(p,grid_rect(0),labels,textures,TV_CELLS,TV_COLS,TV_ROWS,PSO_SS_GAP,&s->apps.selected,true)){
   int pos=s->grid_page*TV_CELLS+s->apps.selected+1,a=app_at(pos);
   if(s->moving){int from=app_at(s->move_position);if(from>=0&&pos!=s->move_position){TvApp draft[N];memcpy(draft,apps,sizeof draft);draft[from].position=pos;if(a>=0)draft[a].position=s->move_position;if(manager_commit(s,draft,app_count)){s->moving=false;s->status=manager.status;}else s->status=manager.status;}else s->moving=false;}
   else if(a<0)open_context(s,s->apps.selected);else s->status=launcher_open(s,a);
  }
  if(s->moving&&pso_back(p)){s->moving=false;s->status=NULL;}
  if(s->moving){SDL_Rect g=grid_rect(0);int cw=(g.w-(TV_COLS-1)*PSO_SS_GAP)/TV_COLS,ch=(g.h-(TV_ROWS-1)*PSO_SS_GAP)/TV_ROWS;
   int i=s->apps.selected;if(s->pointer_used){int hit=card_hit(0,s->pointer_x,s->pointer_y);if(hit>=0)i=hit;}
   SDL_Rect target={g.x+(i%TV_COLS)*(cw+PSO_SS_GAP),g.y+(i/TV_COLS)*(ch+PSO_SS_GAP),cw,ch};
   SDL_BlendMode blend;Uint8 red,green,blue,alpha;SDL_GetRenderDrawBlendMode(renderer,&blend);SDL_GetRenderDrawColor(renderer,&red,&green,&blue,&alpha);
   SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);SDL_SetRenderDrawColor(renderer,0,0,0,78);SDL_RenderFillRect(renderer,&g);
   SDL_SetRenderDrawColor(renderer,255,190,115,230);for(int k=0;k<4;k++){SDL_Rect b={target.x+k,target.y+k,target.w-2*k,target.h-2*k};SDL_RenderDrawRect(renderer,&b);}
   SDL_SetRenderDrawBlendMode(renderer,blend);SDL_SetRenderDrawColor(renderer,red,green,blue,alpha);
   int from=app_at(s->move_position);int x=s->pointer_used?s->pointer_x:target.x+cw/2,y=s->pointer_used?s->pointer_y:target.y+ch/2;
   if(from>=0&&icons[from])pso_image_fit(p,(SDL_Rect){x-80,y-80,160,160},icons[from]);
  }
  for(int i=0;i<TV_CELLS;i++)running_marker(p,0,i,app_at(s->grid_page*TV_CELLS+i+1));
  /* Launch feedback is shown in the footer, not over the cards. */
 }else if(s->page==1){
  pso_choice(p,(SDL_Rect){100,206,1720,90},tv_tr("Language"),tv_language_names,TV_LANG_COUNT,&s->language);
  if(pso_button(p,(SDL_Rect){100,320,1720,90},tv_tr("Video effects")))s->popup=1;
  pso_choice(p,(SDL_Rect){100,434,1720,90},tv_tr("Menu color"),translated_themes,15,&s->theme);
  if(pso_button(p,(SDL_Rect){100,548,1720,90},tv_tr("Opacity")))s->popup=8;
  pso_separator(p,(SDL_Rect){100,660,1720,8});
  if(pso_button(p,(SDL_Rect){100,688,1720,90},tv_tr("Save settings")))s->status=!s->test_mode&&tv_settings_save(s)?"Settings saved":"Settings not saved";
  if(pso_button(p,(SDL_Rect){100,792,1720,90},tv_tr("Load settings")))s->status=!s->test_mode&&tv_settings_load(s)?"Settings loaded":"No valid saved settings";
  if(pso_button(p,(SDL_Rect){100,898,840,52},tv_tr("Application pages")))s->popup=6;
  if(pso_button(p,(SDL_Rect){980,898,840,52},tv_tr("Keyboard mode")))s->popup=7;
 }else if(s->page==3){if(manager_draw(p,s,base))next=0;}else{
  const char *labels[3];SDL_Texture *textures[3];
  for(int i=0;i<3;i++){int app=s->slots[i];labels[i]=app>=0?translated_names[app]:NULL;textures[i]=app>=0?icons[app]:NULL;pso_text_aligned(p,(SDL_Rect){230+i*493,220,474,52},tv_tr(slot_names[i]),PSO_TEXT_CENTER);}
  if(pso_icon_cards(p,grid_rect(2),labels,textures,3,3,1,PSO_SS_GAP,&s->favorites.selected))s->status=launcher_open(s,s->slots[s->favorites.selected]);
  for(int i=0;i<3;i++)running_marker(p,2,i,s->slots[i]);
 }
 footer(p,s,t);
 if(modal){
  pso_modal_foreground(p);unsigned popup_depth=depth+1+(s->popup==3||s->popup==4);
  pso_theme(p,pso_theme_opacity(base,pso_opacity_level(s->opacity,s->opacity_ratio,popup_depth)));int target=s->popup;bool close=false;
  pso_panel(p,s->popup==8?(SDL_Rect){240,200,1440,680}:(SDL_Rect){480,200,960,680},s->popup==8?tv_tr("Opacity"):s->popup==1?tv_tr("VIDEO EFFECTS"):s->popup==2?translated_names[s->context_app]:s->popup==3?tv_tr("ASSIGN FAVORITE"):s->popup==5?tv_tr("Empty slot"):s->popup==6?tv_tr("Application pages"):s->popup==7?tv_tr("Keyboard mode"):tv_tr("APPLICATION INFO"));
  if(s->popup==1){
   pso_toggle(p,(SDL_Rect){530,290,860,58},tv_tr("Cyber Background"),&s->cyber_on);
   pso_widget_enabled(p,s->alpha_available&&s->cyber_on);
   pso_slider(p,(SDL_Rect){530,350,860,44},tv_tr("Cyber opacity"),&s->cyber_alpha,0,100);
   pso_widget_enabled(p,true);
   pso_toggle(p,(SDL_Rect){530,400,860,58},tv_tr("Cyber grid"),&s->grid);
   pso_toggle(p,(SDL_Rect){530,470,860,58},tv_tr("Cyber glyphs"),&s->glyphs);
   pso_choice(p,(SDL_Rect){530,540,860,58},tv_tr("FPS limit"),rates,3,&s->rate);
   pso_toggle(p,(SDL_Rect){530,610,860,58},tv_tr("CRT / Sweet Spot FX"),&s->crt);
  }else if(s->popup==2){
   PsoProcess *child=app_running(s->context_app);
   if(child){
    pso_widget_enabled(p,!child->stopping);
    if(pso_button(p,(SDL_Rect){530,670,420,58},tv_tr("Return to application"))){s->status=launcher_open(s,s->context_app);close=true;}
    if(pso_button(p,(SDL_Rect){970,670,420,58},tv_tr("Close application"))){s->status=pso_process_stop(&app_processes,apps[s->context_app].id)?"Application close requested":"Application close failed";close=true;}
    pso_widget_enabled(p,true);
   }

   if(pso_button(p,(SDL_Rect){530,270,860,64},s->context_slot<0?tv_tr("Add to favorites"):tv_tr("Remove from favorites"))){if(s->context_slot<0)target=3;else{s->slots[s->context_slot]=-1;close=true;}}
   if(pso_button(p,(SDL_Rect){530,350,860,64},tv_tr("Information"))){target=4;package_draft=(TvApp){0};if(package_managed(s->context_app))package_record("launcher-info",apps[s->context_app].id,&package_draft);}
   if(s->context_slot<0){pso_widget_enabled(p,manager.writable&&!child);
    if(pso_button(p,(SDL_Rect){530,430,860,64},tv_tr(package_managed(s->context_app)?"Update .psoapp":"Edit application"))){if(package_managed(s->context_app)){if(package_begin(p,s->context_position)){package_update_index=s->context_app;next=3;close=true;}}else{manager_begin(p,s->context_app);next=3;close=true;}}
    if(pso_button(p,(SDL_Rect){530,510,860,64},tv_tr("Move application"))){s->moving=true;s->move_position=s->context_position;s->pointer_used=false;close=true;}
    if(pso_button(p,(SDL_Rect){530,590,860,64},tv_tr(package_managed(s->context_app)?"Uninstall .psoapp":"Remove application"))){manager.list.selected=s->context_app;manager.mode=package_managed(s->context_app)?6:3;manager.status=NULL;next=3;close=true;}
    pso_widget_enabled(p,true);
   }
  }else if(s->popup==5){
   pso_widget_enabled(p,manager.writable&&app_count<N);if(pso_button(p,(SDL_Rect){530,340,860,76},tv_tr("Add application"))){manager.add_position=s->context_position;manager_begin(p,-1);next=3;close=true;}
   if(pso_button(p,(SDL_Rect){530,450,860,76},tv_tr("Install .psoapp"))&&package_begin(p,s->context_position)){next=3;close=true;}pso_widget_enabled(p,true);
  }else if(s->popup==6){
   char number[48];snprintf(number,sizeof number,"%d / %d",registry_pages,TV_MAX_PAGES);pso_key_value(p,(SDL_Rect){530,300,860,64},tv_tr("Application pages"),number);
   for(int d=-1;d<=1;d+=2){int wanted=registry_pages+d;pso_widget_enabled(p,manager.writable&&wanted>=app_min_pages(apps,app_count)&&wanted>=1&&wanted<=TV_MAX_PAGES);
    if(pso_button(p,(SDL_Rect){530,d<0?410:500,860,70},tv_tr(d<0?"Remove empty last page":"Add page"))){int old=registry_pages;registry_pages=wanted;if(!app_registry_save(manager.path,apps,app_count)){registry_pages=old;s->status="Registry not saved";}else {if(s->grid_page>=registry_pages)s->grid_page=registry_pages-1;s->status="Registry saved";}}}
   pso_widget_enabled(p,true);
  }else if(s->popup==8){
   pso_slider(p,(SDL_Rect){290,280,1320,74},tv_tr("Base opacity"),&s->opacity,0,100);
   pso_slider(p,(SDL_Rect){290,372,1320,74},tv_tr("Opacity increase"),&s->opacity_ratio,20,50);
   char increment[64];snprintf(increment,sizeof increment,"+%d.%02d",s->opacity*s->opacity_ratio/100,s->opacity*s->opacity_ratio%100);
   pso_key_value(p,(SDL_Rect){290,460,1320,54},tv_tr("Increase per level"),increment);
   for(int i=0;i<5;i++){
    int x=290+i*266,value=pso_opacity_level(s->opacity,s->opacity_ratio,(unsigned)i);char label[64];snprintf(label,sizeof label,"LVL %d : %d%%",i,value);
    PsoTheme current;pso_get_theme(p,&current);pso_theme(p,pso_theme_opacity(base,value));
    pso_panel(p,(SDL_Rect){x,535,246,112},NULL);pso_text_aligned(p,(SDL_Rect){x,560,246,60},label,PSO_TEXT_CENTER);pso_theme(p,current);
   }
   if(pso_button(p,(SDL_Rect){290,675,620,64},tv_tr("Reset opacity levels")))s->opacity_ratio=20;
   if(pso_button(p,(SDL_Rect){950,675,670,64},tv_tr("Save settings")))s->status=!s->test_mode&&tv_settings_save(s)?"Settings saved":"Settings not saved";
  }else if(s->popup==7){
   const char *modes[]={tv_tr("Automatic"),tv_tr("Always virtual"),tv_tr("Physical keyboard")};
   pso_choice(p,(SDL_Rect){530,340,860,74},tv_tr("Keyboard mode"),modes,3,&s->keyboard_mode);
  }else if(s->popup==3){
   for(int i=0;i<3;i++){char label[160];snprintf(label,sizeof label,"%s : %s",tv_tr(slot_names[i]),s->slots[i]<0?tv_tr("Empty"):translated_names[s->slots[i]]);if(pso_button(p,(SDL_Rect){530,320+i*80,860,64},label)){for(int j=0;j<3;j++)if(s->slots[j]==s->context_app)s->slots[j]=-1;s->slots[i]=s->context_app;close=true;}}
  }else{pso_key_value(p,(SDL_Rect){530,320,860,60},tv_tr("Name"),translated_names[s->context_app]);char executable[4096],metadata[128];app_info(s->context_app,executable,sizeof executable,metadata,sizeof metadata);pso_key_value(p,(SDL_Rect){530,390,860,60},tv_tr("Size / date"),metadata);pso_text_ellipsis(p,(SDL_Rect){530,455,860,50},executable,PSO_TEXT_LEFT);pso_text_wrapped(p,(SDL_Rect){530,520,860,170},translated_descriptions[s->context_app],45,3);if(package_draft.args[0]&&package_managed(s->context_app))pso_text_ellipsis(p,(SDL_Rect){530,700,860,48},package_draft.args,PSO_TEXT_LEFT);}
  if(pso_button(p,(SDL_Rect){530,760,860,64},tv_tr("Back"))||pso_back(p))close=true;
  if(close||target!=s->popup){pso_modal_end(p,&s->modal,true);s->popup=close?0:target;}else pso_modal_end(p,&s->modal,false);
 }else if(s->page!=0&&s->page!=3&&pso_back(p))next=0;
 pso_theme(p,base);pso_end(p);
 if(next!=s->page){if(s->page==3)manager_exit_editor(p);s->page=next;s->status=NULL;pso_focus_reset(p);}
}
static SDL_Texture *placeholder(SDL_Renderer *r,int i){
 SDL_Surface *surface=SDL_CreateRGBSurfaceWithFormat(0,128,128,32,SDL_PIXELFORMAT_RGBA32);if(!surface)return NULL;
 SDL_FillRect(surface,NULL,SDL_MapRGBA(surface->format,0,0,0,0));
 Uint32 color=SDL_MapRGBA(surface->format,120,225,230,255);
 SDL_Rect a={18,18,92,8},b={18,102,92,8},c={18,18,8,92},d={102,18,8,92};
 SDL_FillRect(surface,&a,color);SDL_FillRect(surface,&b,color);SDL_FillRect(surface,&c,color);SDL_FillRect(surface,&d,color);
 for(int j=0;j<=i%9;j++){SDL_Rect bar={35+(j%3)*20,39+(j/3)*20,13,13};SDL_FillRect(surface,&bar,color);}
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
 const char *helper=SDL_getenv("PSO_PACKAGE_TOOL");
 if(helper&&*helper)snprintf(package_tool,sizeof package_tool,"%s",helper);else snprintf(package_tool,sizeof package_tool,"%s/tools/pso-package",assets);
 const char *registry=SDL_getenv("PSO_TV_APPS");
 if(!smoke&&!registry){char *dir=SDL_GetPrefPath("wozt","pso-tv-launcher");if(dir){int n=snprintf(manager.path,sizeof manager.path,"%sapps.conf",dir);SDL_free(dir);manager.writable=n>0&&(size_t)n<sizeof manager.path;}if(manager.writable){FILE *probe=fopen(manager.path,"rb");if(probe){fclose(probe);registry=manager.path;}else if(errno!=ENOENT)manager.writable=false;}}
 if(!registry||smoke){snprintf(path,sizeof path,"%s/assets/tv-apps/apps.conf",assets);registry=path;}
 if(!app_registry_load(registry)){fprintf(stderr,"Invalid application registry: %s\n",registry);if(registry!=manager.path)return 1;manager.writable=false;snprintf(path,sizeof path,"%s/assets/tv-apps/apps.conf",assets);if(!app_registry_load(path))return 1;}
 tv_catalogs_load(assets);
 pso_desktop_alpha_init_hints();
 if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_GAMECONTROLLER)!=0){fprintf(stderr,"SDL: %s\n",SDL_GetError());return 1;}
 SDL_Window *window=NULL;PsoNativeWindow native={0};PsoWindowMemory window_memory={0};SDL_Renderer *r=NULL;SDL_Surface *surface=NULL;PsoGles *gl=NULL;
 bool want_gl=!smoke||force_gl; bool alpha_requested=want_gl&&!smoke&&pso_desktop_alpha_prepare();
 if(want_gl){
  retry_gles: SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE,alpha_requested?8:0);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,2);SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,0);
  window=SDL_CreateWindow("PSO TV Launcher - 0982",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,1280,720,SDL_WINDOW_OPENGL|SDL_WINDOW_RESIZABLE|(smoke?SDL_WINDOW_HIDDEN:0));
  snprintf(path,sizeof path,"%s/shaders/zfast_crt_geo_alpha.glsl",assets);
  if(window)gl=pso_gles_create(window,path,W,H);
  if(gl&&config.tuned){snprintf(path,sizeof path,"%s/shaders/zfast_crt_geo_tuned_alpha.glsl",assets);if(!pso_gles_load_tuned(gl,path)){pso_gles_destroy(gl);gl=NULL;}}
  if(gl){surface=SDL_CreateRGBSurfaceWithFormat(0,W,H,32,SDL_PIXELFORMAT_RGBA32);if(surface)r=SDL_CreateSoftwareRenderer(surface);}
  if(!r){pso_gles_destroy(gl);gl=NULL;SDL_FreeSurface(surface);surface=NULL;if(window)SDL_DestroyWindow(window);window=NULL;if(alpha_requested){alpha_requested=false;pso_desktop_alpha_reset();goto retry_gles;}}
 }
 if(!r&&!force_gl){pso_desktop_alpha_reset();if(want_gl)fprintf(stderr,"GLES unavailable: SDL fallback, CRT/retro FX unavailable\n");
  window=SDL_CreateWindow("PSO TV Launcher - 0982 (SDL)",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,1280,720,SDL_WINDOW_RESIZABLE|(smoke?SDL_WINDOW_HIDDEN:0));
  if(window)r=SDL_CreateRenderer(window,-1,SDL_RENDERER_SOFTWARE);}
 Pso *p=NULL;PsoControlIcons *prompts=NULL;PsoCyber *cyber=NULL;SDL_Texture *icons[N]={0};SDL_GameController *controller=NULL;int result=1;
 if(!r||SDL_RenderSetLogicalSize(r,W,H)!=0)goto done;
 p=pso_create(r,font,PSO_SS_FONT_SIZE);cyber=pso_cyber_create(r,font);if(!p||!cyber)goto done;
 const char *atlas=SDL_getenv("PSO_GLYPH_ATLAS");
 if(!atlas||!*atlas){
  snprintf(path,sizeof path,"%s/assets/local/pso-glyph-reference-0948.bmp",assets);
  FILE *reference=fopen(path,"rb");
  if(reference)fclose(reference);else snprintf(path,sizeof path,"%s/assets/pso-glyph-demo-atlas.bmp",assets);
  atlas=path;
 }if(!pso_cyber_load_atlas(cyber,atlas))fprintf(stderr,"Glyph atlas unavailable; using font fallback\n");
 fprintf(stderr,"[0981f] Native window move and independent Cyber alpha\n");pso_native_window_init(&native,window,W,H);if(!smoke){pso_native_window_set(&native,true);pso_window_memory_open(&window_memory,window,"wozt","pso-tv-launcher");}
 if(!reload_icons(r,assets,icons))goto done;
 PsoTheme theme;pso_get_theme(p,&theme);PsoTheme initial=theme;theme.fill=(SDL_Color){config.red,config.green,config.blue,255};initial=theme;
 pso_panel_material(p,(PsoPanelMaterial){config.thickness,config.gap,config.contrast,config.gradient,config.radius});
 pso_frame_material(p,(PsoFrameMaterial){(PsoFrameStyle)config.frame_style,config.frame_width,config.frame_shadow_depth,config.frame_shadow,config.frame_highlight});pso_crt(p,(PsoCrt){0,0,config.jitter/100.f});
 Launcher s={.host_window=window,.rate=2,.opacity=config.opacity,.previous_app=-1,.grid=true,.glyphs=config.cyber.glyphs!=0,.crt=config.crt,.slots={-1,-1,-1},.context_slot=-1,.cyber_on=true,.alpha_available=gl&&alpha_requested&&pso_desktop_alpha_check(window)};PsoInput input;pso_input_init(&input,NULL);s.test_mode=smoke;s.opacity_ratio=20;s.cyber_alpha=25;if(!smoke)tv_settings_load(&s);
 snprintf(path,sizeof path,"%s/assets/controls/kenney",assets);prompts=pso_control_icons_create(r,path);s.prompts=prompts;s.bindings=&input.bindings;
 for(int i=0;i<SDL_NumJoysticks()&&!controller;i++)if(SDL_IsGameController(i))controller=SDL_GameControllerOpen(i);
 PsoGlesTuning tuning={.warp_x=config.warp_x/10000.f,.warp_y=config.warp_y/10000.f,.vignette=config.vignette/100.f,.corner=config.corner/10000.f,.gamma=config.gamma/100.f,.sharpness=config.sharpness/100.f,.phosphor=config.phosphor/100.f,.compensation=config.compensation/100.f,.flicker=config.flicker/100.f,.virtual_lines=(float)config.lines,.cross_strength=config.cross/100.f,.cross_frequency=config.frequency/100.f,.cross_softness=config.softness/100.f};
 int applied=-1,frames=0,applied_language=-1; char unicode_font[4096];
 int unicode_n=snprintf(unicode_font,sizeof unicode_font,"%s/assets/fonts/Unifont-18.0.02.otf",assets);bool running=true;Uint64 freq=SDL_GetPerformanceFrequency(),start=SDL_GetPerformanceCounter();
 while(running){Uint64 frame=SDL_GetPerformanceCounter();double t=(double)(frame-start)/freq;SDL_Event e;
  pso_native_window_contour(&native,gl&&s.crt,config.tuned?tuning.warp_x:.0276f,config.tuned?tuning.warp_y:.0414f,config.tuned?tuning.corner:.0001f,gl!=NULL);
  pso_gles_native_frame(gl,native.active&&native.gpu_contour?(float)native.frame_width/native.canvas_h:0.f);
  pso_native_window_update(&native);pso_window_memory_poll(&window_memory);
  while(SDL_PollEvent(&e)){
   if(pso_native_window_event(&native,&e,&running)){
    if(e.type==SDL_MOUSEBUTTONUP&&e.button.button==SDL_BUTTON_LEFT){
     input.pointer_down=false;input.pointer_click=false;input.pointer_valid=true;
    }
    input.pointer_x=input.pointer_y=-1;
    pso_pointer(p,-1,-1,false);continue;
   }
   if(e.type==SDL_QUIT){running=false;continue;}
   if(e.type==SDL_CONTROLLERDEVICEADDED&&!controller&&SDL_IsGameController(e.cdevice.which))controller=SDL_GameControllerOpen(e.cdevice.which);
   if(e.type==SDL_CONTROLLERDEVICEREMOVED&&controller&&SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(controller))==e.cdevice.which){SDL_GameControllerClose(controller);controller=NULL;}
   if(e.type==SDL_KEYDOWN||e.type==SDL_MOUSEBUTTONDOWN||e.type==SDL_MOUSEMOTION)s.controller_used=false;
   if(e.type==SDL_CONTROLLERBUTTONDOWN||(e.type==SDL_CONTROLLERAXISMOTION&&(e.caxis.value>input.bindings.axis_threshold||e.caxis.value< -input.bindings.axis_threshold)))s.controller_used=true;
   if(s.page==3&&manager_event(&e))continue;
   if(s.page!=3&&!s.moving&&!s.popup&&((e.type==SDL_KEYDOWN&&!e.key.repeat&&e.key.keysym.sym==SDLK_F4)||(e.type==SDL_CONTROLLERBUTTONDOWN&&e.cbutton.button==SDL_CONTROLLER_BUTTON_X))){open_context(&s,s.page==0?s.apps.selected:s.favorites.selected);continue;}
   if(s.page==0&&!s.popup){int delta=0;if(e.type==SDL_KEYDOWN&&!e.key.repeat){if(e.key.keysym.sym==SDLK_PAGEUP)delta=-1;if(e.key.keysym.sym==SDLK_PAGEDOWN)delta=1;}if(e.type==SDL_CONTROLLERBUTTONDOWN){if(e.cbutton.button==SDL_CONTROLLER_BUTTON_LEFTSHOULDER)delta=-1;if(e.cbutton.button==SDL_CONTROLLER_BUTTON_RIGHTSHOULDER)delta=1;}if(delta){change_page(p,&s,delta);continue;}}
   if(s.page!=3&&!s.moving&&e.type==SDL_KEYDOWN&&!e.key.repeat&&!s.popup){SDL_Keycode key=e.key.keysym.sym;if(key==SDLK_F1||key==SDLK_F2){s.page=key==SDLK_F1?1:2;pso_focus_reset(p);continue;}if(key==SDLK_TAB){int count=s.page==0?TV_CELLS+5:s.page==1?9:1+(s.slots[0]>=0)+(s.slots[1]>=0)+(s.slots[2]>=0);pso_focus_set(p,(pso_focus_index(p)+1)%count);continue;}}
   int x=0,y=0;if(e.type==SDL_MOUSEMOTION){x=e.motion.x;y=e.motion.y;}else if(e.type==SDL_MOUSEBUTTONDOWN||e.type==SDL_MOUSEBUTTONUP){x=e.button.x;y=e.button.y;}else SDL_GetMouseState(&x,&y);
   /* SDL renderer logical size already transforms mouse event coordinates. */
   if(gl&&(e.type==SDL_MOUSEMOTION||e.type==SDL_MOUSEBUTTONDOWN||e.type==SDL_MOUSEBUTTONUP||e.type==SDL_MOUSEWHEEL)){
    int lx,ly;if(s.crt&&config.tuned)pso_gles_pointer_tuned(gl,x,y,&tuning,&lx,&ly);else pso_gles_pointer(gl,x,y,s.crt,&lx,&ly);x=lx;y=ly;
   }
   if(e.type==SDL_MOUSEMOTION||e.type==SDL_MOUSEBUTTONDOWN){s.pointer_x=x;s.pointer_y=y;s.pointer_used=true;}else if(e.type==SDL_KEYDOWN||e.type==SDL_CONTROLLERBUTTONDOWN||e.type==SDL_CONTROLLERAXISMOTION)s.pointer_used=false;
   if((e.type==SDL_MOUSEBUTTONDOWN||e.type==SDL_MOUSEBUTTONUP)&&e.button.button==SDL_BUTTON_RIGHT){if(s.moving&&e.type==SDL_MOUSEBUTTONDOWN){s.moving=false;continue;}if(e.type==SDL_MOUSEBUTTONDOWN&&(s.page==0||s.page==2))open_context(&s,card_hit(s.page,x,y));continue;}
   pso_input_event(&input,&e,x,y);
  }
  if(!running)break;
  app_reap();launcher_process_tick(&s);
  if(smoke){s.page=frames%3;s.popup=frames==3?1:0;if(frames==3)s.page=1;if(frames>=4){s.page=3;s.popup=0;if(frames==4)manager_begin(p,0);if(frames==5){manager_exit_editor(p);s.page=0;s.grid_page=1;s.apps.selected=0;s.context_position=TV_CELLS+1;s.context_app=-1;s.popup=5;}}pso_focus_reset(p);}
  if(manager.changed){if(!reload_icons(r,assets,icons))goto done;manager.changed=false;applied_language=-1;}
  if(applied_language!=s.language){
   bool cjk=s.language>=7;const char *wanted=cjk&&unicode_n>0&&(size_t)unicode_n<sizeof unicode_font?unicode_font:font;
   if(!pso_set_font_path(p,wanted))fprintf(stderr,"[TV i18n] Font switch failed: %s\n",wanted);
   tv_language_set(s.language);applied_language=s.language;s.prompt_at=t;s.selected_at=t;
   for(int i=0;i<app_count;i++){translated_names[i]=tv_tr(names[i]);translated_descriptions[i]=tv_tr(descriptions[i]);}
   for(int i=0;i<15;i++)translated_themes[i]=tv_tr(theme_names[i]);
  }
  if(applied!=s.theme){theme=initial;if(s.theme){snprintf(path,sizeof path,"%s/%s",assets,theme_paths[s.theme]);if(!pso_theme_load_file(path,&theme))theme=initial;}applied=s.theme;}
  pso_theme(p,theme); /* draw() applies exactly one absolute opacity per layer. */
  if(gl&&!s.crt)pso_crt(p,(PsoCrt){0,0,0});else pso_crt(p,(PsoCrt){0,0,config.jitter/100.f});
  PsoCyberPalette palette=pso_ss_cyber_palettes[s.theme];
  /* Keep the factory geometry and glyph/grid strengths. Only the base tint
   * is translucent in desktop-alpha mode; glyphs retain their own alpha. */
  if(s.alpha_available){
   palette.background.a=(Uint8)((s.cyber_alpha*255+50)/100);
   const char *alpha_env=SDL_getenv("PSO_CYBER_ALPHA");
   if(alpha_env&&*alpha_env){char *end=NULL;long percent=strtol(alpha_env,&end,10);if(end&&!*end&&percent>=0&&percent<=100)palette.background.a=(Uint8)((percent*255+50)/100);}
  }
  pso_cyber_palette(cyber,&palette);
  pso_cyber_configure(cyber,&config.cyber);
  bool gpu_cyber=false;
  if(s.cyber_on){
   PsoCyberGrid lattice={0};
   if(gl&&s.alpha_available&&(!s.grid||pso_cyber_grid(cyber,&lattice))&&pso_gles_cyber_begin_layers(gl,s.grid?&lattice:NULL,palette.background,s.grid)){
    /* The GPU owns the tinted Cyber scene; SDL draws a transparent UI layer. */
    SDL_SetRenderDrawColor(r,0,0,0,0);SDL_RenderClear(r);
    if(s.glyphs){PsoCyberGlyphBatch glyphs={0};
     if(!pso_cyber_glyph_batch(cyber,t,&glyphs)||!pso_gles_cyber_glyphs(gl,&glyphs)){
      if(!pso_cyber_render_layers(cyber,t,PSO_CYBER_LAYER_GLYPHS))goto done;
     }
    }
    gpu_cyber=true;
   }else if(!pso_cyber_render_layers(cyber,t,PSO_CYBER_LAYER_CLEAR|(s.grid?PSO_CYBER_LAYER_GRID:0)|(s.glyphs?PSO_CYBER_LAYER_GLYPHS:0)))goto done;
  }else{SDL_SetRenderDrawColor(r,0,0,0,s.alpha_available?0:255);SDL_RenderClear(r);}
  int previous_cyber_alpha=s.cyber_alpha;
  bool cyber_frame=s.cyber_on; pso_input_apply(&input,p,SDL_GetTicks());draw(p,&s,r,icons,t);if(!smoke&&s.cyber_alpha!=previous_cyber_alpha)tv_settings_save(&s);pso_native_window_contour(&native,gl&&s.crt,config.tuned?tuning.warp_x:.0276f,config.tuned?tuning.warp_y:.0414f,config.tuned?tuning.corner:.0001f,gl!=NULL);pso_gles_native_frame(gl,native.active&&native.gpu_contour?(float)native.frame_width/native.canvas_h:0.f);pso_native_window_draw(p,&native,"PSO TV Launcher");SDL_RenderPresent(r);
  if(gl){pso_gles_retro_settings(gl,&config.fx);bool ok=gpu_cyber?pso_gles_cyber_present_alpha(gl,surface,s.crt,config.scan/10.f,config.mask/100.f,s.crt&&config.tuned?&tuning:NULL):s.alpha_available?pso_gles_present_alpha_fx(gl,surface,s.crt,config.scan/10.f,config.mask/100.f,s.crt&&config.tuned?&tuning:NULL):s.crt&&config.tuned?pso_gles_present_tuned(gl,surface,config.scan/10.f,config.mask/100.f,&tuning):pso_gles_present(gl,surface,s.crt,config.scan/10.f,config.mask/100.f);if(!ok||(force_gl&&cyber_frame&&config.tuned&&s.crt&&!pso_gles_retro_ready(gl)))goto done;}
  if(smoke&&++frames>=6)break;
  double elapsed=(double)(SDL_GetPerformanceCounter()-frame)/freq;double remaining=1.0/fps_values[s.rate]-elapsed;if(remaining>0)SDL_Delay((Uint32)(remaining*1000.0));
 }
 result=0;
 done: pso_window_memory_close(&window_memory);pso_native_window_detach(&native);package_job_shutdown();pso_virtual_keyboard_session_dispose(&manager.keyboard);pso_control_icons_destroy(prompts);if(controller)SDL_GameControllerClose(controller);for(int i=0;i<N;i++)SDL_DestroyTexture(icons[i]);pso_cyber_destroy(cyber);if(p)pso_destroy(p);if(r)SDL_DestroyRenderer(r);SDL_FreeSurface(surface);pso_gles_destroy(gl);if(window)SDL_DestroyWindow(window);SDL_Quit();return result;
}
