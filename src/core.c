#include "internal.h"
#include <stdlib.h>
#include <math.h>
#include <string.h>
const char *pso_version(void){ return "0.9.0"; }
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
void pso_action(Pso *p,PsoAction a){if(a>=PSO_UP&&a<=PSO_BACK){p->actions|=1u<<a;p->pointer_hover_valid=false;}}
void pso_widget_enabled(Pso *p,bool enabled){if(p)p->enabled=enabled;}
bool pso_has(Pso *p,PsoAction a){return (p->actions&(1u<<a))!=0;}
void pso_focus_reset(Pso *p){p->focus=0;p->open=-1;p->previous_count=0;}
static unsigned random_u(Pso *p){p->rng=p->rng*1664525u+1013904223u;return p->rng;}
void pso_begin(Pso *p,double t){
 if(t<p->time||p->next_glitch==0){p->next_glitch=t+8+(random_u(p)%9000)/1000.0; p->glitch_until=0;}
 p->time=t;p->count=0;p->dx=0;p->popup.pending=false;p->enabled=true;p->input_clip_enabled=false;memset(p->focusable,1,sizeof p->focusable);
 if(p->crt.jitter>0){
  if(t>=p->next_glitch){p->glitch_dx=(random_u(p)&0x80000000u)?1:-1; p->glitch_until=t+.025; p->next_glitch=t+3+(random_u(p)%7000)/1000.0+(1-p->crt.jitter)*8;}
  if(t<p->glitch_until)p->dx=p->glitch_dx;
 }else{p->glitch_until=0;p->next_glitch=t+5;}
SDL_GetRenderDrawColor(p->r,&p->old_color.r,&p->old_color.g,&p->old_color.b,&p->old_color.a);SDL_GetRenderDrawBlendMode(p->r,&p->old_blend);SDL_SetRenderDrawBlendMode(p->r,SDL_BLENDMODE_BLEND);
 if(p->open<0&&p->previous_count>0){int direction=pso_has(p,PSO_DOWN)?1:pso_has(p,PSO_UP)?-1:0;if(direction)for(int i=0;i<p->previous_count;i++){p->focus=(p->focus+p->previous_count+direction)%p->previous_count;if(p->previous_focusable[p->focus])break;}}}
void pso_end(Pso *p){
 if(p->popup.pending)pso_draw_deferred(p);else if(p->open>=0)p->open=-1;
 p->previous_count=p->count>128?128:p->count;memcpy(p->previous_focusable,p->focusable,sizeof p->focusable);if(p->focus>=p->previous_count||!p->focusable[p->focus]){p->focus=0;for(int i=0;i<p->previous_count;i++)if(p->focusable[i]){p->focus=i;break;}}if(!p->pointer_down)p->pointer_capture=-1;p->actions=0;p->pointer_pending=false;p->pointer_click=false;p->wheel=0;SDL_SetRenderDrawColor(p->r,p->old_color.r,p->old_color.g,p->old_color.b,p->old_color.a);SDL_SetRenderDrawBlendMode(p->r,p->old_blend);
}

void pso_pointer(Pso *p,int x,int y,bool click){p->pointer_x=x;p->pointer_y=y;p->pointer_pending=true;p->pointer_hover_valid=x>=0&&y>=0;p->pointer_click|=click;}
void pso_pointer_button(Pso *p,int x,int y,bool down){if(!p)return;bool pressed=down&&!p->pointer_down;p->pointer_x=x;p->pointer_y=y;p->pointer_pending=true;p->pointer_hover_valid=x>=0&&y>=0;p->pointer_down=down;p->pointer_click|=pressed;}
bool pso_back(Pso *p){return p->open<0&&pso_has(p,PSO_BACK);}
int pso_focus_index(const Pso *p){return p->focus;}
void pso_focus_set(Pso *p,int index){p->focus=index<0?0:index;p->open=-1;p->previous_count=0;}

void pso_wheel(Pso *p,int x,int y,int steps){if(!p)return;p->wheel_x=x;p->wheel_y=y;long long n=(long long)p->wheel+steps;p->wheel=n>32?32:n< -32?-32:(int)n;}
