#include "internal.h"
#include "pso_native_window.h"
#include "native_contour.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#ifdef PSO_NATIVE_X11_MOVE
#include <SDL_syswm.h>
#if defined(SDL_VIDEO_DRIVER_X11)
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#endif
#endif

/* EWMH _NET_WM_MOVERESIZE: the WM moves the existing composited surface
 * without waiting for our next expensive CRT frame. Keep the SDL fallback
 * on non-X11 or WMs which do not advertise support. */
static bool wm_move(SDL_Window *window){
#if defined(PSO_NATIVE_X11_MOVE) && defined(SDL_VIDEO_DRIVER_X11)
 if(SDL_getenv("PSO_FORCE_SDL_MOVE"))return false;
 SDL_SysWMinfo info;SDL_VERSION(&info.version);
 if(!SDL_GetWindowWMInfo(window,&info)||info.subsystem!=SDL_SYSWM_X11)return false;
 Display *d=info.info.x11.display;Window win=info.info.x11.window;
 XWindowAttributes attr;if(!XGetWindowAttributes(d,win,&attr))return false;
 Window root=attr.root;
 Atom move=XInternAtom(d,"_NET_WM_MOVERESIZE",True);
 Atom supported=XInternAtom(d,"_NET_SUPPORTED",True);
 if(move==None||supported==None)return false;
 Atom type=None;int format=0;unsigned long count=0,left=0;unsigned char *data=NULL;
 bool found=false;
 if(XGetWindowProperty(d,root,supported,0,4096,False,XA_ATOM,&type,&format,&count,&left,&data)==Success&&type==XA_ATOM&&format==32&&data){
  const Atom *atoms=(const Atom *)data;
  for(unsigned long i=0;i<count;i++)if(atoms[i]==move){found=true;break;}
 }
 if(data)XFree(data);
 if(!found)return false;
 Window rr,child;int gx,gy,wx,wy;unsigned mask;
 if(!XQueryPointer(d,root,&rr,&child,&gx,&gy,&wx,&wy,&mask)||!(mask&Button1Mask))return false;
 XEvent ev={0};ev.xclient.type=ClientMessage;ev.xclient.display=d;
 ev.xclient.window=win;ev.xclient.message_type=move;ev.xclient.format=32;
 ev.xclient.data.l[0]=gx;ev.xclient.data.l[1]=gy;
 ev.xclient.data.l[2]=8; /* _NET_WM_MOVERESIZE_MOVE */
 ev.xclient.data.l[3]=1; /* left mouse button */
 ev.xclient.data.l[4]=1; /* normal application */
 SDL_CaptureMouse(SDL_FALSE);
 XUngrabPointer(d,CurrentTime);
 Status sent=XSendEvent(d,root,False,SubstructureRedirectMask|SubstructureNotifyMask,&ev);
 XFlush(d);
 if(sent){fprintf(stderr,"[0981f] X11 WM move requested\n");return true;}
#else
 (void)window;
#endif
 return false;
}
/* Best-effort EWMH activation of a managed top-level window belonging to
 * a tracked PID. No process-name matching, no forced keyboard focus. */
bool pso_native_window_activate_pid(SDL_Window *window,long pid){
#if defined(PSO_NATIVE_X11_MOVE) && defined(SDL_VIDEO_DRIVER_X11)
 if(!window||pid<=0)return false;
 SDL_SysWMinfo info;SDL_VERSION(&info.version);
 if(!SDL_GetWindowWMInfo(window,&info)||info.subsystem!=SDL_SYSWM_X11)return false;
 Display *d=info.info.x11.display;XWindowAttributes attr;
 if(!XGetWindowAttributes(d,info.info.x11.window,&attr))return false;
 Atom clients=XInternAtom(d,"_NET_CLIENT_LIST_STACKING",True),pid_atom=XInternAtom(d,"_NET_WM_PID",True),active=XInternAtom(d,"_NET_ACTIVE_WINDOW",True);
 if(clients==None||pid_atom==None||active==None)return false;
 Atom type;int format;unsigned long count,left;unsigned char *data=NULL;Window target=None;
 if(XGetWindowProperty(d,attr.root,clients,0,65536,False,XA_WINDOW,&type,&format,&count,&left,&data)==Success&&type==XA_WINDOW&&format==32&&data){
  Window *wins=(Window *)data;
  for(unsigned long i=count;i>0;i--){
   unsigned char *v=NULL;Atom pt;int pf;unsigned long pn,pl;
   if(XGetWindowProperty(d,wins[i-1],pid_atom,0,1,False,XA_CARDINAL,&pt,&pf,&pn,&pl,&v)==Success&&pt==XA_CARDINAL&&pf==32&&pn==1&&v&&*(unsigned long *)v==(unsigned long)pid)target=wins[i-1];
   if(v)XFree(v);
   if(target!=None)break;
  }
 }
 if(data)XFree(data);
 if(target==None)return false;
 XEvent e={0};e.xclient.type=ClientMessage;e.xclient.display=d;e.xclient.window=target;e.xclient.message_type=active;e.xclient.format=32;
 e.xclient.data.l[0]=1;e.xclient.data.l[1]=CurrentTime;e.xclient.data.l[2]=info.info.x11.window;
 Status sent=XSendEvent(d,attr.root,False,SubstructureRedirectMask|SubstructureNotifyMask,&e);XFlush(d);return sent!=0;
#else
 (void)window;(void)pid;return false;
#endif
}

/* Same aspect-preserving canvas as SDL_RenderSetLogicalSize. */
static SDL_Point logical_point(int w,int h,int cw,int ch,SDL_Point pt){
 if(w<1||h<1||cw<1||ch<1)return (SDL_Point){-1,-1};
 double sx=(double)w/cw,sy=(double)h/ch,s=sx<sy?sx:sy;
 return (SDL_Point){(int)((pt.x-(w-cw*s)/2)/s),(int)((pt.y-(h-ch*s)/2)/s)};
}
static SDL_Point contour_point(const PsoNativeWindow *n,int w,int h,SDL_Point pt){
 if(w<1||h<1||n->canvas_w<1||n->canvas_h<1)return (SDL_Point){-1,-1};
 double scale=fmin((double)w/n->canvas_w,(double)h/n->canvas_h);
 if(n->gpu_contour)scale/=1.0+2.0*(n->frame_width+4.0)/n->canvas_h;
 double u=(pt.x-(w-n->canvas_w*scale)/2)/(n->canvas_w*scale);
 double v=(pt.y-(h-n->canvas_h*scale)/2)/(n->canvas_h*scale);
 if(n->crt)pso_contour_warp(&u,&v,n->warp_x,n->warp_y);
 return (SDL_Point){(int)floor(u*n->canvas_w),(int)floor(v*n->canvas_h)};
}
static int button_at(int cw,int th,int bw,SDL_Point pt){
 if(pt.y<21||pt.y>=th||pt.x<cw-3*bw-26||pt.x>=cw-26)return 0;
 return (pt.x-(cw-3*bw-26))/bw+1;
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
 if(q.x>=0&&q.x<cw&&q.y>=0&&q.y<th&&!(q.y>=2&&q.x>=cw-3*bw-4&&q.x<cw-4))return SDL_HITTEST_DRAGGABLE;
 return SDL_HITTEST_NORMAL;
}
void pso_native_window_contour(PsoNativeWindow *n,bool crt,float wx,float wy,float corner,bool gpu_contour){
 if(!n)return;
 n->crt=crt;n->gpu_contour=crt&&gpu_contour;
 n->warp_x=(float)pso_contour_clamp(wx,0,.08,.0276);
 n->warp_y=(float)pso_contour_clamp(wy,0,.10,.0414);
 n->corner=(float)pso_contour_clamp(corner,0,.02,.0001);
}
SDL_HitTestResult pso_native_window_hit_contour(const PsoNativeWindow *n,int w,int h,bool max,SDL_Point pt){
 if(!n||w<1||h<1||n->canvas_w<1||n->canvas_h<1||pt.x<0||pt.y<0||pt.x>=w||pt.y>=h)return SDL_HITTEST_NORMAL;
 double scale=fmin((double)w/n->canvas_w,(double)h/n->canvas_h);
 if(n->gpu_contour)scale/=1.0+2.0*(n->frame_width+4.0)/n->canvas_h;
 double vw=n->canvas_w*scale,vh=n->canvas_h*scale;
 double u=(pt.x-(w-vw)/2)/vw,v=(pt.y-(h-vh)/2)/vh;
 double wx=n->crt?n->warp_x:0,wy=n->crt?n->warp_y:0,c=n->crt?n->corner:0;
 double distance=pso_contour_distance(u,v,wx,wy,c,vw,vh);
 SDL_Point q=contour_point(n,w,h,pt);
 int button=button_at(n->canvas_w,n->title_height,n->button_width,q);
 if(!max){
  double band=fmax((double)n->resize_border,n->frame_width*scale);
  /* The GPU ring is outside the content; flat SDL keeps its inward ring. */
  double outer=n->gpu_contour?band+2.0:fmax(4.0,band*.30);
  double inner=n->gpu_contour?1.0:band;
  if(distance>=-outer&&distance<=inner){
   double a=u,z=v;pso_contour_warp(&a,&z,wx,wy);
   double ex=fmin(a,1-a)*vw,ey=fmin(z,1-z)*vh;
   bool left=a<.5,top=z<.5;
   /* The rounded corner belongs to the diagonal even if both edges are inset. */
   if((ex<band*3&&ey<band*3)||(c>0&&ex>0&&ey>0&&ex<ey*3&&ey<ex*3)){
    if(left)return top?SDL_HITTEST_RESIZE_TOPLEFT:SDL_HITTEST_RESIZE_BOTTOMLEFT;
    return top?SDL_HITTEST_RESIZE_TOPRIGHT:SDL_HITTEST_RESIZE_BOTTOMRIGHT;
   }
   if(ex<ey)return left?SDL_HITTEST_RESIZE_LEFT:SDL_HITTEST_RESIZE_RIGHT;
   return top?SDL_HITTEST_RESIZE_TOP:SDL_HITTEST_RESIZE_BOTTOM;
  }
 }
 if(distance>=-1.0&&q.x>=0&&q.x<n->canvas_w&&q.y>=0&&q.y<n->title_height&&!button)return SDL_HITTEST_DRAGGABLE;
 return SDL_HITTEST_NORMAL;
}
static SDL_HitTestResult SDLCALL native_hit(SDL_Window *w,const SDL_Point *pt,void *data){
 PsoNativeWindow *n=data;int width,height;SDL_GetWindowSize(w,&width,&height);
 return pso_native_window_hit_contour(n,width,height,(SDL_GetWindowFlags(w)&SDL_WINDOW_MAXIMIZED)!=0,*pt);
}
void pso_native_window_init(PsoNativeWindow *n,SDL_Window *w,int cw,int ch){
 if(n)*n=(PsoNativeWindow){.window=w,.canvas_w=cw,.canvas_h=ch,.title_height=44,.button_width=72,.resize_border=10,.frame_width=16};
}
static void release_grab(PsoNativeWindow *n){
 if(n->grab!=SDL_HITTEST_NORMAL)SDL_CaptureMouse(SDL_FALSE);
 n->grab=SDL_HITTEST_NORMAL;
}
static void release_cursor(PsoNativeWindow *n){
 if(n->cursor_owned){SDL_SetCursor(n->previous_cursor?n->previous_cursor:SDL_GetDefaultCursor());n->cursor_owned=false;n->previous_cursor=NULL;}
}
static void release_resources(PsoNativeWindow *n){
 release_grab(n);release_cursor(n);
 for(int i=0;i<5;i++){if(n->cursors[i])SDL_FreeCursor(n->cursors[i]);n->cursors[i]=NULL;}
}
bool pso_native_window_set(PsoNativeWindow *n,bool enabled){
 if(!n||!n->window)return false;
 if(n->active==enabled)return true;
 if(enabled){
  SDL_SetWindowHitTest(n->window,NULL,NULL);
  SDL_SetWindowBordered(n->window,SDL_FALSE);n->active=true;
  const SDL_SystemCursor kinds[]={SDL_SYSTEM_CURSOR_SIZEWE,SDL_SYSTEM_CURSOR_SIZENS,SDL_SYSTEM_CURSOR_SIZENWSE,SDL_SYSTEM_CURSOR_SIZENESW,SDL_SYSTEM_CURSOR_SIZEALL};
  for(int i=0;i<5;i++)n->cursors[i]=SDL_CreateSystemCursor(kinds[i]);
 }else{
  release_resources(n);SDL_SetWindowBordered(n->window,SDL_TRUE);n->active=false;n->pressed=0;
 }
 return true;
}
void pso_native_window_detach(PsoNativeWindow *n){
 if(!n||!n->window)return;
 release_resources(n);
 n->window=NULL;n->active=false;n->pressed=0;
}
static SDL_Point pointer(const PsoNativeWindow *n,SDL_Point *raw,int *w,int *h){
 SDL_GetWindowSize(n->window,w,h);SDL_GetMouseState(&raw->x,&raw->y);
 return contour_point(n,*w,*h,*raw);
}
static int cursor_index(SDL_HitTestResult hit){
 switch(hit){
 case SDL_HITTEST_RESIZE_LEFT:case SDL_HITTEST_RESIZE_RIGHT:return 0;
 case SDL_HITTEST_RESIZE_TOP:case SDL_HITTEST_RESIZE_BOTTOM:return 1;
 case SDL_HITTEST_RESIZE_TOPLEFT:case SDL_HITTEST_RESIZE_BOTTOMRIGHT:return 2;
 case SDL_HITTEST_RESIZE_TOPRIGHT:case SDL_HITTEST_RESIZE_BOTTOMLEFT:return 3;
 case SDL_HITTEST_DRAGGABLE:return 4;
 default:return -1;
 }
}
static void resize_grab(PsoNativeWindow *n,int gx,int gy){
 SDL_Rect r=n->grab_rect;int dx=gx-n->grab_mouse.x,dy=gy-n->grab_mouse.y;
 SDL_HitTestResult hit=n->grab;
 if(hit==SDL_HITTEST_DRAGGABLE){
  int x,y;SDL_GetWindowPosition(n->window,&x,&y);
  if(x!=r.x+dx||y!=r.y+dy)SDL_SetWindowPosition(n->window,r.x+dx,r.y+dy);
  return;
 }
 bool l=hit==SDL_HITTEST_RESIZE_LEFT||hit==SDL_HITTEST_RESIZE_TOPLEFT||hit==SDL_HITTEST_RESIZE_BOTTOMLEFT;
 bool rr=hit==SDL_HITTEST_RESIZE_RIGHT||hit==SDL_HITTEST_RESIZE_TOPRIGHT||hit==SDL_HITTEST_RESIZE_BOTTOMRIGHT;
 bool t=hit==SDL_HITTEST_RESIZE_TOP||hit==SDL_HITTEST_RESIZE_TOPLEFT||hit==SDL_HITTEST_RESIZE_TOPRIGHT;
 bool b=hit==SDL_HITTEST_RESIZE_BOTTOM||hit==SDL_HITTEST_RESIZE_BOTTOMLEFT||hit==SDL_HITTEST_RESIZE_BOTTOMRIGHT;
 int minw,minh,maxw,maxh;SDL_GetWindowMinimumSize(n->window,&minw,&minh);SDL_GetWindowMaximumSize(n->window,&maxw,&maxh);
 if(minw<320)minw=320;
 if(minh<180)minh=180;
 if(l)r.w-=dx;
 if(rr)r.w+=dx;
 if(t)r.h-=dy;
 if(b)r.h+=dy;
 if(r.w<minw)r.w=minw;
 if(r.h<minh)r.h=minh;
 if(maxw>=minw&&r.w>maxw)r.w=maxw;
 if(maxh>=minh&&r.h>maxh)r.h=maxh;
 if(l)r.x=n->grab_rect.x+n->grab_rect.w-r.w;
 if(t)r.y=n->grab_rect.y+n->grab_rect.h-r.h;
 int x,y,w,h;SDL_GetWindowPosition(n->window,&x,&y);SDL_GetWindowSize(n->window,&w,&h);
 if(w!=r.w||h!=r.h)SDL_SetWindowSize(n->window,r.w,r.h);
 if(x!=r.x||y!=r.y)SDL_SetWindowPosition(n->window,r.x,r.y);
}
void pso_native_window_update(PsoNativeWindow *n){
 if(!n||!n->active)return;
 int gx,gy;
 if(n->grab!=SDL_HITTEST_NORMAL){
  Uint32 buttons=SDL_GetGlobalMouseState(&gx,&gy);
  if(!(buttons&SDL_BUTTON_LMASK))release_grab(n);else resize_grab(n,gx,gy);
 }
 SDL_HitTestResult hit=n->grab;
 if(hit==SDL_HITTEST_NORMAL&&SDL_GetMouseFocus()==n->window){SDL_Point q;SDL_GetMouseState(&q.x,&q.y);hit=native_hit(n->window,&q,n);}
 int i=cursor_index(hit);
 if(i>=0&&n->cursors[i]){
  if(!n->cursor_owned){n->previous_cursor=SDL_GetCursor();n->cursor_owned=true;}
  SDL_ShowCursor(SDL_ENABLE);if(SDL_GetCursor()!=n->cursors[i])SDL_SetCursor(n->cursors[i]);
 }else release_cursor(n);
}
bool pso_native_window_hover(const PsoNativeWindow *n){
 if(!n||!n->active)return false;
 if(n->grab!=SDL_HITTEST_NORMAL)return true;
 if(SDL_GetMouseFocus()!=n->window)return false;
 int w,h;SDL_Point raw,q=pointer(n,&raw,&w,&h);
 return native_hit(n->window,&raw,(void*)n)!=SDL_HITTEST_NORMAL||button_at(n->canvas_w,n->title_height,n->button_width,q)!=0;
}
bool pso_native_window_event(PsoNativeWindow *n,const SDL_Event *e,bool *running){
 if(!n||!n->active||!e)return false;
 Uint32 id=SDL_GetWindowID(n->window);
 if(e->type==SDL_WINDOWEVENT&&e->window.windowID==id){
  if(e->window.event==SDL_WINDOWEVENT_CLOSE){if(running)*running=false;return true;}
  if(e->window.event==SDL_WINDOWEVENT_FOCUS_LOST){n->pressed=0;release_grab(n);release_cursor(n);}
 }
 if(e->type!=SDL_MOUSEBUTTONDOWN&&e->type!=SDL_MOUSEBUTTONUP&&e->type!=SDL_MOUSEMOTION)return false;
 if((e->type==SDL_MOUSEMOTION?e->motion.windowID:e->button.windowID)!=id)return false;
 int w,h;SDL_Point raw;
 SDL_GetWindowSize(n->window,&w,&h);
 /* SDL renderer may translate event coordinates; SDL_GetMouseState stays in window space. */
 SDL_GetMouseState(&raw.x,&raw.y);
 SDL_Point q=contour_point(n,w,h,raw);int button=button_at(n->canvas_w,n->title_height,n->button_width,q);
 SDL_HitTestResult hit=native_hit(n->window,&raw,n);
 if(hit!=SDL_HITTEST_NORMAL)button=0;
 if(e->type==SDL_MOUSEMOTION){pso_native_window_update(n);return n->pressed||pso_native_window_hover(n);}
 if(e->button.button!=SDL_BUTTON_LEFT)return button!=0;
 if(e->type==SDL_MOUSEBUTTONDOWN){
  if(hit!=SDL_HITTEST_NORMAL){
   if(hit==SDL_HITTEST_DRAGGABLE&&e->button.clicks>=2){if(SDL_GetWindowFlags(n->window)&SDL_WINDOW_MAXIMIZED)SDL_RestoreWindow(n->window);else SDL_MaximizeWindow(n->window);return true;}
   if(!(SDL_GetWindowFlags(n->window)&SDL_WINDOW_MAXIMIZED)){
    if(hit==SDL_HITTEST_DRAGGABLE&&wm_move(n->window)){n->pressed=0;release_cursor(n);return true;}
    n->grab=hit;SDL_GetWindowPosition(n->window,&n->grab_rect.x,&n->grab_rect.y);SDL_GetWindowSize(n->window,&n->grab_rect.w,&n->grab_rect.h);
    SDL_GetGlobalMouseState(&n->grab_mouse.x,&n->grab_mouse.y);SDL_CaptureMouse(SDL_TRUE);pso_native_window_update(n);
   }
   return true;
  }
  n->pressed=button;return button!=0;
 }
 if(n->grab!=SDL_HITTEST_NORMAL){release_grab(n);pso_native_window_update(n);return true;}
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
 if(!n->gpu_contour){
  for(int i=0;i<n->frame_width;i++){
   Uint8 a=i<2?191:i==n->frame_width-1?158:109;
   SDL_SetRenderDrawColor(r,i<2?196:115,i<2?207:136,i<2?208:140,a);
   SDL_RenderDrawRect(r,&(SDL_Rect){i,i,w-2*i,h-2*i});
  }
 }
 SDL_Color fill=p->theme.fill;SDL_SetRenderDrawColor(r,fill.r,fill.g,fill.b,fill.a);SDL_RenderFillRect(r,&(SDL_Rect){n->frame_width,n->frame_width,w-2*n->frame_width,th-n->frame_width});
 SDL_SetRenderDrawColor(r,196,207,208,235);SDL_RenderDrawLine(r,2,th,w-3,th);
 int ww,wh;SDL_Point raw,q=pointer(n,&raw,&ww,&wh);int hover=SDL_GetMouseFocus()==n->window?button_at(w,th,bw,q):0;
 float scale=p->ui_scale,ox=p->ui_offset_x,oy=p->ui_offset_y;int dx=p->dx;
 p->ui_scale=1;p->ui_offset_x=0;p->ui_offset_y=0;p->dx=0;
 pso_text_ellipsis(p,(SDL_Rect){26,21,w-3*bw-56,th-23},title?title:SDL_GetWindowTitle(n->window),PSO_TEXT_LEFT);
 const char *labels[]={"-","v","X"};if(SDL_GetWindowFlags(n->window)&SDL_WINDOW_MAXIMIZED)labels[1]="^";
 for(int i=0;i<3;i++){
  SDL_Rect b={w-3*bw-26+i*bw,21,bw-3,th-23};
  SDL_Color c=hover==i+1?p->theme.selected:p->theme.edge;
  SDL_SetRenderDrawColor(r,c.r,c.g,c.b,hover==i+1?100:35);SDL_RenderFillRect(r,&b);
  SDL_SetRenderDrawColor(r,c.r,c.g,c.b,230);SDL_RenderDrawRect(r,&b);
  pso_text_ellipsis(p,b,labels[i],PSO_TEXT_CENTER);
 }
 p->ui_scale=scale;p->ui_offset_x=ox;p->ui_offset_y=oy;p->dx=dx;
 SDL_SetRenderDrawBlendMode(r,blend);SDL_SetRenderDrawColor(r,red,green,blue,alpha);
}


SDL_Rect pso_window_memory_fit(SDL_Rect r,SDL_Rect a){
 if(a.w<1||a.h<1)return r;
 if(r.w<320)r.w=320;
 if(r.h<180)r.h=180;
 if(r.w>a.w)r.w=a.w;
 if(r.h>a.h)r.h=a.h;
 if(r.x<a.x)r.x=a.x;
 if(r.y<a.y)r.y=a.y;
 if((long long)r.x+r.w>(long long)a.x+a.w)r.x=a.x+a.w-r.w;
 if((long long)r.y+r.h>(long long)a.y+a.h)r.y=a.y+a.h-r.h;
 return r;
}
static bool memory_equal(SDL_Rect a,SDL_Rect b){return a.x==b.x&&a.y==b.y&&a.w==b.w&&a.h==b.h;}
static SDL_Rect memory_rect(SDL_Window *w){SDL_Rect r;SDL_GetWindowPosition(w,&r.x,&r.y);SDL_GetWindowSize(w,&r.w,&r.h);return r;}
static bool memory_write(PsoWindowMemory *m){
 char tmp[4110];int n=snprintf(tmp,sizeof tmp,"%s.tmp",m->path);if(n<0||(size_t)n>=sizeof tmp)return false;
 FILE *f=fopen(tmp,"wb");if(!f)return false;
 bool ok=fprintf(f,"PSO_WINDOW_V1\n%d %d %d %d %d\n",m->normal.x,m->normal.y,m->normal.w,m->normal.h,m->maximized?1:0)>0;
 if(fclose(f)!=0)ok=false;
 if(ok&&rename(tmp,m->path)==0){m->saved=m->normal;m->saved_maximized=m->maximized;m->dirty=false;return true;}
 remove(tmp);return false;
}
static bool memory_read(const char *path,SDL_Rect *r,bool *maximized){
 FILE *f=fopen(path,"rb");if(!f)return false;
 char header[64],line[160],extra;long x,y,w,h,max;
 bool ok=fgets(header,sizeof header,f)&&!strcmp(header,"PSO_WINDOW_V1\n")&&fgets(line,sizeof line,f)&&sscanf(line,"%ld %ld %ld %ld %ld %c",&x,&y,&w,&h,&max,&extra)==5&&fgetc(f)==EOF;
 fclose(f);
 if(!ok||x< -100000||x>100000||y< -100000||y>100000||w<1||w>32768||h<1||h>32768||(max!=0&&max!=1))return false;
 *r=(SDL_Rect){(int)x,(int)y,(int)w,(int)h};*maximized=max!=0;return true;
}
static SDL_Rect memory_monitor(SDL_Window *w,SDL_Rect r){
 int count=SDL_GetNumVideoDisplays(),best=-1;long long area=0;SDL_Rect bounds;
 for(int i=0;i<count;i++)if(SDL_GetDisplayUsableBounds(i,&bounds)==0){SDL_Rect overlap;if(SDL_IntersectRect(&r,&bounds,&overlap)){long long a=(long long)overlap.w*overlap.h;if(a>area){area=a;best=i;}}}
 if(best<0)best=SDL_GetWindowDisplayIndex(w);
 if(best<0)best=0;
 if(SDL_GetDisplayUsableBounds(best,&bounds)==0)return pso_window_memory_fit(r,bounds);
 return r;
}
bool pso_window_memory_open(PsoWindowMemory *m,SDL_Window *w,const char *org,const char *app){
 if(!m||!w||!org||!app)return false;
 memset(m,0,sizeof *m);m->window=w;
 char *dir=SDL_GetPrefPath(org,app);if(!dir)return false;
 int n=snprintf(m->path,sizeof m->path,"%swindow.conf",dir);SDL_free(dir);
 if(n<0||(size_t)n>=sizeof m->path)return false;
 m->normal=memory_rect(w);m->maximized=(SDL_GetWindowFlags(w)&SDL_WINDOW_MAXIMIZED)!=0;
 SDL_Rect r;bool max;
 if(memory_read(m->path,&r,&max)){
  r=memory_monitor(w,r);SDL_RestoreWindow(w);SDL_SetWindowSize(w,r.w,r.h);SDL_SetWindowPosition(w,r.x,r.y);
  m->normal=r;m->maximized=max;if(max)SDL_MaximizeWindow(w);
 }
 m->saved=m->normal;m->saved_maximized=m->maximized;m->enabled=true;return true;
}
void pso_window_memory_poll(PsoWindowMemory *m){
 if(!m||!m->enabled||!m->window)return;
 Uint32 flags=SDL_GetWindowFlags(m->window);if(flags&(SDL_WINDOW_MINIMIZED|SDL_WINDOW_FULLSCREEN))return;
 bool max=(flags&SDL_WINDOW_MAXIMIZED)!=0;SDL_Rect r=max?m->normal:memory_rect(m->window);
 if(r.w<1||r.h<1)return;
 Uint32 now=SDL_GetTicks();
 if(!memory_equal(r,m->normal)||max!=m->maximized){m->normal=r;m->maximized=max;m->changed_at=now;m->dirty=true;}
 if(m->dirty&&now-m->changed_at>=500u){if(!memory_write(m))m->changed_at=now;}
}
void pso_window_memory_close(PsoWindowMemory *m){
 if(!m||!m->enabled)return;
 pso_window_memory_poll(m);memory_write(m);m->enabled=false;m->window=NULL;
}
