#include "internal.h"
#include <stdlib.h>
#include <math.h>
#include <string.h>
const char *pso_version(void){ return "1.0.0-rc1"; }
Pso *pso_create(SDL_Renderer *r,const char *path,int size){
 if(!r||!path||size<=0)return NULL;
 bool owned=TTF_WasInit()==0;if(owned&&TTF_Init()<0)return NULL;
 Pso *p=calloc(1,sizeof *p); if(!p){if(owned)TTF_Quit();return NULL;}
 p->r=r;p->font=TTF_OpenFont(path,size);p->open=-1;p->pointer_capture=-1;p->enabled=true;
 if(!p->font){free(p);if(owned)TTF_Quit();return NULL;}
 p->ttf_owned=owned;
 p->theme=(PsoTheme){{5,38,47,218},{113,239,243,235},{39,111,125,255},{231,250,247,255},{255,157,83,255},{5,18,26,220}};
 p->rng=SDL_GetTicks() ^ 0x9e3779b9u; p->crt=(PsoCrt){.35f,.015f,.12f};return p;
}
void pso_destroy(Pso *p){if(!p)return;for(int i=0;i<128;i++){free(p->cache[i].key);SDL_DestroyTexture(p->cache[i].texture);}TTF_CloseFont(p->font);if(p->ttf_owned)TTF_Quit();free(p);}
void pso_theme(Pso *p,PsoTheme t){p->theme=t;}
static float clamp(float x){return x<0?0:x>1?1:x;}
void pso_crt(Pso *p,PsoCrt c){p->crt=(PsoCrt){clamp(c.scanlines),clamp(c.flicker),clamp(c.jitter)};}
void pso_action_from(Pso *p,PsoAction a,PsoInputSource source){if(p&&a>=PSO_UP&&a<=PSO_BACK){p->actions|=1u<<a;p->action_sources[a]=source;p->pointer_hover_valid=false;}}
void pso_action(Pso *p,PsoAction a){pso_action_from(p,a,PSO_SOURCE_KEYBOARD);}
PsoInputSource pso_action_source(const Pso *p,PsoAction a){return !p||a<PSO_UP||a>PSO_BACK?PSO_SOURCE_KEYBOARD:p->action_sources[a];}
void pso_widget_enabled(Pso *p,bool enabled){if(p)p->enabled=enabled;}
bool pso_has(Pso *p,PsoAction a){return (p->actions&(1u<<a))!=0;}
PsoWidgetId pso_widget_id_from_string(const char *name){PsoWidgetId hash=1469598103934665603ULL;if(!name)return 0;for(;*name;++name){hash^=(unsigned char)*name;hash*=1099511628211ULL;}return hash?hash:1;}
void pso_next_widget_id(Pso *p,PsoWidgetId id){if(p)p->next_widget_id=id;}
void pso_focus_scope_init(PsoFocusScope *scope){if(scope)scope->focused_id=0;}
void pso_focus_scope_begin(Pso *p,PsoFocusScope *scope){if(!p)return;p->scope=scope;p->scope_start=p->count;}
void pso_focus_scope_end(Pso *p,PsoFocusScope *scope){if(!p||p->scope!=scope)return;if(scope&&p->focus>=p->scope_start&&p->focus<p->count&&p->focus<128)scope->focused_id=p->ids[p->focus];p->scope=NULL;}
void pso_focus_reset(Pso *p){p->focus=0;p->focused_id=0;p->focus_restore_pending=false;p->open=-1;p->previous_count=0;}
bool pso_input_contains(Pso *p,SDL_Rect rect,int x,int y){
 if(!p)return false;
 rect.x+=p->dx;SDL_Point point={x,y};
 if(!SDL_PointInRect(&point,&rect))return false;
 if(p->input_clip_enabled&&!SDL_PointInRect(&point,&p->input_clip))return false;
 if(SDL_RenderIsClipEnabled(p->r)){SDL_Rect clip;SDL_RenderGetClipRect(p->r,&clip);if(!SDL_PointInRect(&point,&clip))return false;}
 return true;
}
void pso_register_widget(Pso *p,int id,SDL_Rect rect){
 if(!p||id<0||id>=128)return;
 PsoWidgetId stable=p->next_widget_id?p->next_widget_id:(PsoWidgetId)(id+1);p->next_widget_id=0;p->ids[id]=stable;p->rects[id]=rect;
 if(p->modal.owner&&!p->modal.foreground)return;
 if(p->pointer_capture==id&&p->pointer_capture_id&&p->pointer_capture_id!=stable){p->pointer_capture=-1;p->pointer_capture_id=0;}
 if(p->enabled&&p->focused_id&&stable==p->focused_id){p->focus=id;p->focus_restore_pending=false;}
 if(!p->focused_id&&p->scope&&p->scope->focused_id&&stable==p->scope->focused_id)p->focus=id;
}
void pso_focus_widget(Pso *p,int id){p->focus=id;p->focused_id=id>=0&&id<128?p->ids[id]:0;if(p->scope&&id>=p->scope_start)p->scope->focused_id=p->focused_id;}
void pso_reserve_navigation(Pso *p,int id,unsigned axes){if(id>=0&&id<128)p->nav_axes[id]=axes;}
static unsigned random_u(Pso *p){p->rng=p->rng*1664525u+1013904223u;return p->rng;}
void pso_begin(Pso *p,double t){
 if(t<p->time||p->next_glitch==0){p->next_glitch=t+8+(random_u(p)%9000)/1000.0; p->glitch_until=0;}
 p->focus_navigated=false;
 p->time=t;p->count=0;p->dx=0;p->popup.pending=false;p->enabled=true;p->input_clip_enabled=false;p->next_widget_id=0;p->scope=NULL;memset(p->focusable,1,sizeof p->focusable);memset(p->ids,0,sizeof p->ids);memset(p->rects,0,sizeof p->rects);memset(p->nav_axes,0,sizeof p->nav_axes);
 if(p->crt.jitter>0){
  if(t>=p->next_glitch){p->glitch_dx=(random_u(p)&0x80000000u)?1:-1; p->glitch_until=t+.025; p->next_glitch=t+3+(random_u(p)%7000)/1000.0+(1-p->crt.jitter)*8;}
  if(t<p->glitch_until)p->dx=p->glitch_dx;
 }else{p->glitch_until=0;p->next_glitch=t+5;}
SDL_GetRenderDrawColor(p->r,&p->old_color.r,&p->old_color.g,&p->old_color.b,&p->old_color.a);SDL_GetRenderDrawBlendMode(p->r,&p->old_blend);SDL_SetRenderDrawBlendMode(p->r,SDL_BLENDMODE_BLEND);
 if(p->open<0&&p->previous_count>0){
  int dx=pso_has(p,PSO_RIGHT)?1:pso_has(p,PSO_LEFT)?-1:0,dy=pso_has(p,PSO_DOWN)?1:pso_has(p,PSO_UP)?-1:0;
  int origin=p->focus;if(origin<0||origin>=p->previous_count)origin=0;if(p->previous_nav_axes[origin]&PSO_NAV_HORIZONTAL)dx=0;if(p->previous_nav_axes[origin]&PSO_NAV_VERTICAL)dy=0;SDL_Rect from=p->previous_rects[origin];int fx=from.x+from.w/2,fy=from.y+from.h/2,best=-1,best_score=0;
  if(dx||dy)for(int i=0;i<p->previous_count;i++){if(i==origin||!p->previous_focusable[i])continue;SDL_Rect candidate=p->previous_rects[i];int ax=candidate.x+candidate.w/2-fx,ay=candidate.y+candidate.h/2-fy;int primary=dx?ax*dx:ay*dy,secondary=dx?abs(ay):abs(ax);if(primary<=0)continue;int score=primary*4096+secondary;if(best<0||score<best_score){best=i;best_score=score;}}
  if(best>=0){p->focus_navigated=true;p->focus=best;p->focused_id=p->previous_ids[best];p->actions&=~(dx?((1u<<PSO_LEFT)|(1u<<PSO_RIGHT)):((1u<<PSO_UP)|(1u<<PSO_DOWN)));}
 }}
void pso_end(Pso *p){
 if(p->popup.pending)pso_draw_deferred(p);else if(p->open>=0)p->open=-1;
 p->previous_count=p->count>128?128:p->count;
 memcpy(p->previous_focusable,p->focusable,sizeof p->focusable);
 memcpy(p->previous_ids,p->ids,sizeof p->ids);
 memcpy(p->previous_rects,p->rects,sizeof p->rects);
 memcpy(p->previous_nav_axes,p->nav_axes,sizeof p->nav_axes);
 bool focus_valid=p->focus>=0&&p->focus<p->previous_count&&p->focusable[p->focus];
 if(!focus_valid){p->focus=0;for(int i=0;i<p->previous_count;i++)if(p->focusable[i]){p->focus=i;focus_valid=true;break;}}
 /* A hidden/removed widget must not retain an obsolete stable ID. A pending
  * explicit restoration (keyboard/modal) is the exception. */
 if(!p->focus_restore_pending)p->focused_id=focus_valid?p->ids[p->focus]:0;
 if(p->modal.restore){p->focus=p->modal.saved_focus;p->focused_id=p->modal.saved_id;p->previous_count=0;p->modal.restore=false;}
 if(!p->pointer_down||p->pointer_capture<0||p->pointer_capture>=p->previous_count||
    !p->focusable[p->pointer_capture]){p->pointer_capture=-1;p->pointer_capture_id=0;}
 else p->pointer_capture_id=p->ids[p->pointer_capture];
 p->actions=0;memset(p->action_sources,0,sizeof p->action_sources);p->pointer_pending=false;p->pointer_click=false;p->wheel=0;
 SDL_SetRenderDrawColor(p->r,p->old_color.r,p->old_color.g,p->old_color.b,p->old_color.a);SDL_SetRenderDrawBlendMode(p->r,p->old_blend);
}

void pso_pointer(Pso *p,int x,int y,bool click){p->pointer_x=x;p->pointer_y=y;p->pointer_pending=true;p->pointer_hover_valid=x>=0&&y>=0;p->pointer_click|=click;}
void pso_pointer_button(Pso *p,int x,int y,bool down){if(!p)return;bool pressed=down&&!p->pointer_down;p->pointer_x=x;p->pointer_y=y;p->pointer_pending=true;p->pointer_hover_valid=x>=0&&y>=0;p->pointer_down=down;p->pointer_click|=pressed;}
bool pso_back(Pso *p){return p->open<0&&pso_has(p,PSO_BACK);}
int pso_focus_index(const Pso *p){return p->focus;}
void pso_focus_set(Pso *p,int index){p->focus=index<0?0:index;p->focused_id=0;p->focus_restore_pending=false;p->open=-1;p->previous_count=0;}

void pso_wheel(Pso *p,int x,int y,int steps){if(!p)return;p->wheel_x=x;p->wheel_y=y;long long n=(long long)p->wheel+steps;p->wheel=n>32?32:n< -32?-32:(int)n;}

void pso_modal_begin(Pso *p,PsoModal *m){
 if(!p||!m||p->modal.owner==m)return;
 PsoModal *parent=p->modal.owner;
 bool fresh=!m->active;
 if(fresh){m->active=true;m->parent=parent;m->saved_focus=p->focus;m->saved_id=p->focused_id;pso_focus_reset(p);p->pointer_capture=-1;}
 else if(m->parent!=parent)return;
 p->modal.owner=m;p->modal.foreground=false;
 p->modal.actions=fresh?0:p->actions;p->modal.wheel=fresh?0:p->wheel;
 p->modal.click=!fresh&&p->pointer_click;p->modal.down=!fresh&&p->pointer_down;
 p->modal.pending=!fresh&&p->pointer_pending;p->modal.hover=!fresh&&p->pointer_hover_valid;
 p->actions=0;p->wheel=0;p->pointer_click=p->pointer_down=p->pointer_pending=p->pointer_hover_valid=false;p->enabled=false;
}
void pso_modal_foreground(Pso *p){
 if(!p||!p->modal.owner||p->modal.foreground)return;
 p->modal.foreground=true;p->count=0;p->next_widget_id=0;p->scope=NULL;p->enabled=true;
 p->actions=p->modal.actions;p->wheel=p->modal.wheel;p->pointer_click=p->modal.click;p->pointer_down=p->modal.down;p->pointer_pending=p->modal.pending;p->pointer_hover_valid=p->modal.hover;
 memset(p->ids,0,sizeof p->ids);memset(p->nav_axes,0,sizeof p->nav_axes);memset(p->focusable,1,sizeof p->focusable);
}
void pso_modal_end(Pso *p,PsoModal *m,bool close){
 if(!p||p->modal.owner!=m)return;
 PsoModal *parent=m->parent;
 if(close){m->active=false;if(parent){p->focus=m->saved_focus;p->focused_id=m->saved_id;p->focus_restore_pending=m->saved_id!=0;p->previous_count=0;}else{p->modal.restore=true;p->modal.saved_focus=m->saved_focus;p->modal.saved_id=m->saved_id;}m->parent=NULL;p->actions=0;p->pointer_click=false;p->wheel=0;p->pointer_capture=-1;p->open=-1;p->popup.pending=false;}
 p->modal.owner=parent;p->enabled=true;
}
