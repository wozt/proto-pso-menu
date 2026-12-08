#include "internal.h"
#include "pso_native_window.h"
/* Same aspect-preserving canvas as SDL_RenderSetLogicalSize. */
static SDL_Point logical_point(int w,int h,int cw,int ch,SDL_Point pt){
 if(w<1||h<1||cw<1||ch<1)return (SDL_Point){-1,-1};
 double sx=(double)w/cw,sy=(double)h/ch,s=sx<sy?sx:sy;
 return (SDL_Point){(int)((pt.x-(w-cw*s)/2)/s),(int)((pt.y-(h-ch*s)/2)/s)};
}
static int button_at(int cw,int th,int bw,SDL_Point pt){
 if(pt.y<2||pt.y>=th||pt.x<cw-3*bw-4||pt.x>=cw-4)return 0;
 return (pt.x-(cw-3*bw-4))/bw+1;
}
SDL_HitTestResult pso_native_window_hit(int w,int h,int cw,int ch,int th,int bw,int e,bool max,SDL_Point pt){
 if(w<1||h<1||pt.x<0||pt.y<0||pt.x>=w||pt.y>=h)return SDL_HITTEST_NORMAL;
 if(!max){bool l=pt.x<e,r=pt.x>=w-e,t=pt.y<e,b=pt.y>=h-e;
  if(t&&l)return SDL_HITTEST_RESIZE_TOPLEFT;
  if(t&&r)return SDL_HITTEST_RESIZE_TOPRIGHT;
  if(b&&l)return SDL_HITTEST_RESIZE_BOTTOMLEFT;
  if(b&&r)return SDL_HITTEST_RESIZE_BOTTOMRIGHT;
  if(l)return SDL_HITTEST_RESIZE_LEFT;
  if(r)return SDL_HITTEST_RESIZE_RIGHT;
  if(t)return SDL_HITTEST_RESIZE_TOP;
  if(b)return SDL_HITTEST_RESIZE_BOTTOM;
 }
 SDL_Point q=logical_point(w,h,cw,ch,pt);
 if(q.x>=0&&q.x<cw&&q.y>=0&&q.y<th&&!button_at(cw,th,bw,q))return SDL_HITTEST_DRAGGABLE;
 return SDL_HITTEST_NORMAL;
}
static SDL_HitTestResult SDLCALL native_hit(SDL_Window *w,const SDL_Point *pt,void *data){
 PsoNativeWindow *n=data;int width,height;SDL_GetWindowSize(w,&width,&height);
 return pso_native_window_hit(width,height,n->canvas_w,n->canvas_h,n->title_height,n->button_width,n->resize_border,(SDL_GetWindowFlags(w)&SDL_WINDOW_MAXIMIZED)!=0,*pt);
}
void pso_native_window_init(PsoNativeWindow *n,SDL_Window *w,int cw,int ch){
 if(n)*n=(PsoNativeWindow){.window=w,.canvas_w=cw,.canvas_h=ch,.title_height=44,.button_width=72,.resize_border=6};
}
bool pso_native_window_set(PsoNativeWindow *n,bool enabled){
 if(!n||!n->window)return false;
 if(n->active==enabled)return true;
 if(enabled){
  /* Do not remove the OS chrome when this backend cannot perform hit testing. */
  if(SDL_SetWindowHitTest(n->window,native_hit,n)<0)return false;
  SDL_SetWindowBordered(n->window,SDL_FALSE);n->active=true;
 }else{
  SDL_SetWindowHitTest(n->window,NULL,NULL);SDL_SetWindowBordered(n->window,SDL_TRUE);n->active=false;n->pressed=0;
 }
 return true;
}
void pso_native_window_detach(PsoNativeWindow *n){
 if(!n||!n->window)return;
 if(n->active)SDL_SetWindowHitTest(n->window,NULL,NULL);
 n->window=NULL;n->active=false;n->pressed=0;
}
static SDL_Point pointer(const PsoNativeWindow *n,SDL_Point *raw,int *w,int *h){
 SDL_GetWindowSize(n->window,w,h);SDL_GetMouseState(&raw->x,&raw->y);
 return logical_point(*w,*h,n->canvas_w,n->canvas_h,*raw);
}
bool pso_native_window_hover(const PsoNativeWindow *n){
 if(!n||!n->active||SDL_GetMouseFocus()!=n->window)return false;
 int w,h;SDL_Point raw,q=pointer(n,&raw,&w,&h);
 return native_hit(n->window,&raw,(void*)n)!=SDL_HITTEST_NORMAL||button_at(n->canvas_w,n->title_height,n->button_width,q)!=0;
}
bool pso_native_window_event(PsoNativeWindow *n,const SDL_Event *e,bool *running){
 if(!n||!n->active||!e)return false;
 Uint32 id=SDL_GetWindowID(n->window);
 if(e->type==SDL_WINDOWEVENT&&e->window.windowID==id){
  if(e->window.event==SDL_WINDOWEVENT_CLOSE){if(running)*running=false;return true;}
  if(e->window.event==SDL_WINDOWEVENT_FOCUS_LOST)n->pressed=0;
 }
 if(e->type!=SDL_MOUSEBUTTONDOWN&&e->type!=SDL_MOUSEBUTTONUP&&e->type!=SDL_MOUSEMOTION)return false;
 if((e->type==SDL_MOUSEMOTION?e->motion.windowID:e->button.windowID)!=id)return false;
 int w,h;SDL_Point raw,q=pointer(n,&raw,&w,&h);int button=button_at(n->canvas_w,n->title_height,n->button_width,q);
 if(native_hit(n->window,&raw,n)!=SDL_HITTEST_NORMAL)button=0;
 if(e->type==SDL_MOUSEMOTION)return n->pressed||pso_native_window_hover(n);
 if(e->button.button!=SDL_BUTTON_LEFT)return button!=0;
 if(e->type==SDL_MOUSEBUTTONDOWN){n->pressed=button;return button!=0;}
 int pressed=n->pressed;n->pressed=0;
 if(pressed&&pressed==button){
  if(button==1)SDL_MinimizeWindow(n->window);
  else if(button==2){if(SDL_GetWindowFlags(n->window)&SDL_WINDOW_MAXIMIZED)SDL_RestoreWindow(n->window);else SDL_MaximizeWindow(n->window);}
  else if(button==3&&running)*running=false;
 }
 return pressed!=0||button!=0;
}
void pso_native_window_draw(Pso *p,const PsoNativeWindow *n,const char *title){
 if(!p||!n||!n->active)return;
 SDL_Renderer *r=p->r;int w=n->canvas_w,h=n->canvas_h,th=n->title_height,bw=n->button_width;
 SDL_BlendMode blend;Uint8 red,green,blue,alpha;
 SDL_GetRenderDrawBlendMode(r,&blend);SDL_GetRenderDrawColor(r,&red,&green,&blue,&alpha);
 SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);
 /* Silver frame palette, from the SDK's PSO_FRAME_SILVER material. */
 SDL_SetRenderDrawColor(r,196,207,208,235);SDL_RenderDrawRect(r,&(SDL_Rect){0,0,w,h});
 SDL_SetRenderDrawColor(r,115,136,140,235);SDL_RenderDrawRect(r,&(SDL_Rect){1,1,w-2,h-2});
 SDL_Color fill=p->theme.fill;SDL_SetRenderDrawColor(r,fill.r,fill.g,fill.b,fill.a);SDL_RenderFillRect(r,&(SDL_Rect){2,2,w-4,th-2});
 SDL_SetRenderDrawColor(r,196,207,208,235);SDL_RenderDrawLine(r,2,th,w-3,th);
 int ww,wh;SDL_Point raw,q=pointer(n,&raw,&ww,&wh);int hover=SDL_GetMouseFocus()==n->window?button_at(w,th,bw,q):0;
 float scale=p->ui_scale,ox=p->ui_offset_x,oy=p->ui_offset_y;int dx=p->dx;
 p->ui_scale=1;p->ui_offset_x=0;p->ui_offset_y=0;p->dx=0;
 pso_text_ellipsis(p,(SDL_Rect){12,2,w-3*bw-24,th-4},title?title:SDL_GetWindowTitle(n->window),PSO_TEXT_LEFT);
 const char *labels[]={"-","v","X"};if(SDL_GetWindowFlags(n->window)&SDL_WINDOW_MAXIMIZED)labels[1]="^";
 for(int i=0;i<3;i++){
  SDL_Rect b={w-3*bw-4+i*bw,3,bw-3,th-5};
  SDL_Color c=hover==i+1?p->theme.selected:p->theme.edge;
  SDL_SetRenderDrawColor(r,c.r,c.g,c.b,hover==i+1?100:35);SDL_RenderFillRect(r,&b);
  SDL_SetRenderDrawColor(r,c.r,c.g,c.b,230);SDL_RenderDrawRect(r,&b);
  pso_text_ellipsis(p,b,labels[i],PSO_TEXT_CENTER);
 }
 p->ui_scale=scale;p->ui_offset_x=ox;p->ui_offset_y=oy;p->dx=dx;
 SDL_SetRenderDrawBlendMode(r,blend);SDL_SetRenderDrawColor(r,red,green,blue,alpha);
}
