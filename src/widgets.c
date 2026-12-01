#include "internal.h"
#include <stdio.h>
bool pso_row(Pso *p,SDL_Rect r,const char *s,int *id){*id=p->count++;if(p->pointer_pending&&p->open<0&&SDL_PointInRect(&(SDL_Point){p->pointer_x,p->pointer_y},&r)){p->focus=*id;if(p->pointer_click){p->actions|=1u<<PSO_OK;p->pointer_click=false;}}bool focused=*id==p->focus;if(focused){pso_fill(p,r,(SDL_Color){34,107,117,65});pso_fill(p,(SDL_Rect){r.x,r.y+r.h-2,r.w,1},p->theme.inner);for(int i=0;i<12;i++)pso_fill(p,(SDL_Rect){r.x+4+i,r.y+r.h/2-(12-i),1,2*(12-i)+1},p->theme.selected);}pso_label(p,r.x+28,r.y+6,s,focused?p->theme.selected:p->theme.text);return focused;}
bool pso_button(Pso *p,SDL_Rect r,const char *s){int id;return pso_row(p,r,s,&id)&&p->open<0&&pso_has(p,PSO_OK);}
bool pso_toggle(Pso *p,SDL_Rect r,const char *s,bool *v){bool changed=pso_button(p,r,s);if(changed)*v=!*v;pso_text(p,r.x+r.w-130,r.y+6,*v?"ON":"OFF");return changed;}
bool pso_slider(Pso *p,SDL_Rect r,const char *s,int *v,int lo,int hi){int id;bool focus=pso_row(p,r,s,&id);if(hi<=lo)return false;int old=*v;if(*v<lo)*v=lo;if(*v>hi)*v=hi;if(focus&&p->open<0){if(pso_has(p,PSO_LEFT)&&*v>lo)--*v;if(pso_has(p,PSO_RIGHT)&&*v<hi)++*v;}char b[32];snprintf(b,sizeof b,"%d",*v);pso_text(p,r.x+r.w-96,r.y+6,b);pso_bar(p,(SDL_Rect){r.x+r.w/2,r.y+16,r.w/2-120,28},(float)(((double)*v-lo)/((double)hi-lo)),(SDL_Color){108,224,91,255});return old!=*v;}
bool pso_choice(Pso *p,SDL_Rect r,const char *s,const char *const *items,int n,int *v){int id;bool focus=pso_row(p,r,s,&id);if(n<=0)return false;int old=*v;if(*v<0||*v>=n)*v=0; if(focus){if(p->open==id){if(pso_has(p,PSO_DOWN)||pso_has(p,PSO_RIGHT))*v=(*v+1)%n;if(pso_has(p,PSO_UP)||pso_has(p,PSO_LEFT))*v=(*v+n-1)%n;if(pso_has(p,PSO_OK)||pso_has(p,PSO_BACK)){p->open=-1;p->actions&=~((1u<<PSO_OK)|(1u<<PSO_BACK));}}else if(p->open<0&&pso_has(p,PSO_OK))p->open=id;}
 pso_text(p,r.x+r.w/2,r.y+6,items[*v]);pso_text(p,r.x+r.w-44,r.y+6,p->open==id?"-":"+");if(p->open==id){SDL_Rect pop={r.x+r.w+16,r.y,440,64*n+32};pso_panel(p,pop,NULL);for(int i=0;i<n;i++)pso_label(p,pop.x+24,pop.y+16+i*64,items[i],i==*v?p->theme.selected:p->theme.text);}return old!=*v;}

void pso_separator(Pso *p,SDL_Rect r){pso_fill(p,(SDL_Rect){r.x,r.y,r.w,1},p->theme.inner);pso_fill(p,(SDL_Rect){r.x,r.y+1,r.w,1},p->theme.track);}
void pso_key_value(Pso *p,SDL_Rect r,const char *key,const char *value){int w=0;TTF_SizeUTF8(p->font,value,&w,NULL);pso_text(p,r.x,r.y,key);pso_text(p,r.x+r.w-w,r.y,value);}
bool pso_stepper(Pso *p,SDL_Rect r,const char *label,int *value,int lo,int hi,int step){
 int id,old=*value;bool focus=pso_row(p,r,label,&id);if(lo>hi||step<=0)return false;
 long long v=*value;if(focus&&p->open<0){if(pso_has(p,PSO_LEFT))v-=step;if(pso_has(p,PSO_RIGHT))v+=step;}
 *value=v<lo?lo:v>hi?hi:(int)v;char buf[64];snprintf(buf,sizeof buf,"< %d >",*value);int w=0;TTF_SizeUTF8(p->font,buf,&w,NULL);pso_text(p,r.x+r.w-w-16,r.y+6,buf);return old!=*value;
}
void pso_get_theme(Pso *p,PsoTheme *out){if(p&&out)*out=p->theme;}
