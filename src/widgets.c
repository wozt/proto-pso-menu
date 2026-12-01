#include "internal.h"
#include <stdio.h>
static bool hit(Pso *p,SDL_Rect r,int x,int y){r.x+=p->dx;return SDL_PointInRect(&(SDL_Point){x,y},&r);}
static int wheel(Pso *p,SDL_Rect r){if(p->open<0&&p->wheel&&hit(p,r,p->wheel_x,p->wheel_y)){int n=p->wheel;p->wheel=0;return n;}return 0;}
bool pso_row(Pso *p,SDL_Rect r,const char *s,int *id){*id=p->count++;if(p->pointer_pending&&p->open<0&&hit(p,r,p->pointer_x,p->pointer_y)){p->focus=*id;if(p->pointer_click){p->actions|=1u<<PSO_OK;p->pointer_click=false;}}bool focused=*id==p->focus;if(focused){pso_fill(p,r,(SDL_Color){34,107,117,65});pso_fill(p,(SDL_Rect){r.x,r.y+r.h-2,r.w,1},p->theme.inner);for(int i=0;i<12;i++)pso_fill(p,(SDL_Rect){r.x+4+i,r.y+r.h/2-(12-i),1,2*(12-i)+1},p->theme.selected);}pso_label(p,r.x+28,r.y+6,s,focused?p->theme.selected:p->theme.text);return focused;}
bool pso_button(Pso *p,SDL_Rect r,const char *s){int id;bool ok=pso_row(p,r,s,&id)&&p->open<0&&pso_has(p,PSO_OK);if(ok)p->actions&=~(1u<<PSO_OK);return ok;}
bool pso_toggle(Pso *p,SDL_Rect r,const char *s,bool *v){bool changed=pso_button(p,r,s);if(changed)*v=!*v;pso_text(p,r.x+r.w-130,r.y+6,*v?"ON":"OFF");return changed;}
bool pso_slider(Pso *p,SDL_Rect r,const char *s,int *v,int lo,int hi){
 int id,old=*v;bool click=p->pointer_click&&hit(p,r,p->pointer_x,p->pointer_y)&&p->open<0;
 bool focus=pso_row(p,r,s,&id);if(hi<=lo)return false;
 long long next=*v;int delta=wheel(p,r);if(delta){p->focus=id;next+=delta;}
 if(focus&&p->open<0){if(pso_has(p,PSO_LEFT))--next;if(pso_has(p,PSO_RIGHT))++next;}
 int bx=r.x+r.w/2,bw=r.w/2-120;
 if(click&&bw>0&&p->pointer_x>=bx+p->dx&&p->pointer_x<=bx+p->dx+bw)next=lo+(long long)(p->pointer_x-bx-p->dx)*(hi-lo)/bw;
 if(click)p->actions&=~(1u<<PSO_OK);
 *v=next<lo?lo:next>hi?hi:(int)next;char b[32];snprintf(b,sizeof b,"%d",*v);pso_text(p,r.x+r.w-96,r.y+6,b);pso_bar(p,(SDL_Rect){bx,r.y+16,bw,28},(float)(((double)*v-lo)/((double)hi-lo)),(SDL_Color){108,224,91,255});return old!=*v;
}
bool pso_choice(Pso *p,SDL_Rect r,const char *s,const char *const *items,int n,int *v){
 int id;bool focus=pso_row(p,r,s,&id);if(n<=0||!items)return false;int old=*v;if(*v<0||*v>=n)*v=0;
 SDL_Rect pop={r.x+r.w+16,r.y,440,64*n+32};
 int lw=0,lh=0;SDL_RenderGetLogicalSize(p->r,&lw,&lh);if(lw<=0||lh<=0)SDL_GetRendererOutputSize(p->r,&lw,&lh);
 if(pop.x+pop.w>lw)pop.x=r.x-pop.w-16;
 if(pop.x<0)pop.x=0;
 if(pop.y+pop.h>lh)pop.y=lh-pop.h;
 if(pop.y<0)pop.y=0;
 if(p->open==id){
   if(pso_has(p,PSO_DOWN)||pso_has(p,PSO_RIGHT))*v=(*v+1)%n;
   if(pso_has(p,PSO_UP)||pso_has(p,PSO_LEFT))*v=(*v+n-1)%n;
   if(p->wheel){int delta=p->wheel;p->wheel=0;*v=((*v-delta)%n+n)%n;}
   if(p->pointer_click){
       for(int i=0;i<n;i++){
           SDL_Rect line={pop.x+12,pop.y+16+i*64,pop.w-24,64};
           if(hit(p,line,p->pointer_x,p->pointer_y)){*v=i;break;}
       }
       p->pointer_click=false;p->open=-1;
   }
   if(pso_has(p,PSO_OK)||pso_has(p,PSO_BACK)){p->open=-1;p->actions&=~((1u<<PSO_OK)|(1u<<PSO_BACK));}
 }else if(p->open<0){int delta=wheel(p,r);if(delta){p->focus=id;*v=((*v-delta)%n+n)%n;}if(focus&&pso_has(p,PSO_OK)){p->open=id;p->actions&=~(1u<<PSO_OK);}}
 pso_text(p,r.x+r.w/2,r.y+6,items[*v]);pso_text(p,r.x+r.w-44,r.y+6,p->open==id?"-":"+");
 if(p->open==id){
     pso_panel(p,pop,NULL);
     int hover=-1;
     for(int i=0;i<n;i++){
         SDL_Rect line={pop.x+12,pop.y+16+i*64,pop.w-24,64};
         if(p->pointer_hover_valid&&hit(p,line,p->pointer_x,p->pointer_y))hover=i;
     }
     /* Hover is a persistent pointer position, not a one-frame motion event. */
     for(int i=0;i<n;i++){
         SDL_Rect line={pop.x+12,pop.y+16+i*64,pop.w-24,64};
         bool active=i==(hover>=0?hover:*v);
         if(active){pso_fill(p,line,(SDL_Color){34,107,117,65});pso_fill(p,(SDL_Rect){line.x,line.y+line.h-2,line.w,1},p->theme.inner);}
         pso_label(p,pop.x+24,line.y,items[i],active?p->theme.selected:p->theme.text);
     }
 }
 return old!=*v;
}

void pso_separator(Pso *p,SDL_Rect r){pso_fill(p,(SDL_Rect){r.x,r.y,r.w,1},p->theme.inner);pso_fill(p,(SDL_Rect){r.x,r.y+1,r.w,1},p->theme.track);}
void pso_key_value(Pso *p,SDL_Rect r,const char *key,const char *value){int w=0;TTF_SizeUTF8(p->font,value,&w,NULL);pso_text(p,r.x,r.y,key);pso_text(p,r.x+r.w-w,r.y,value);}
bool pso_stepper(Pso *p,SDL_Rect r,const char *label,int *value,int lo,int hi,int step){
 int id,old=*value;bool click=p->pointer_click&&p->open<0&&hit(p,r,p->pointer_x,p->pointer_y);bool focus=pso_row(p,r,label,&id);if(lo>hi||step<=0)return false;
 long long v=*value;int delta=wheel(p,r);if(delta){p->focus=id;v+=(long long)delta*step;}if(click){char oldbuf[64];int width=0;snprintf(oldbuf,sizeof oldbuf,"< %d >",*value);TTF_SizeUTF8(p->font,oldbuf,&width,NULL);int start=r.x+r.w-width-16+p->dx;if(p->pointer_x>=start)v+=p->pointer_x<start+width/2?-step:step;p->actions&=~(1u<<PSO_OK);}if(focus&&p->open<0){if(pso_has(p,PSO_LEFT))v-=step;if(pso_has(p,PSO_RIGHT))v+=step;}
 *value=v<lo?lo:v>hi?hi:(int)v;char buf[64];snprintf(buf,sizeof buf,"< %d >",*value);int w=0;TTF_SizeUTF8(p->font,buf,&w,NULL);pso_text(p,r.x+r.w-w-16,r.y+6,buf);return old!=*value;
}
void pso_get_theme(Pso *p,PsoTheme *out){if(p&&out)*out=p->theme;}
