#include "pso_gles.h"
#ifdef PSO_DESKTOP_X11_ALPHA
#include <SDL_syswm.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/extensions/Xrender.h>
#include <stdio.h>
bool pso_desktop_alpha_prepare(void){
 const char *driver=SDL_GetCurrentVideoDriver();if(!driver||SDL_strcmp(driver,"x11"))return false;
 Display *d=XOpenDisplay(NULL);if(!d)return false;int screen=DefaultScreen(d);char selection[48];snprintf(selection,sizeof selection,"_NET_WM_CM_S%d",screen);
 if(!XGetSelectionOwner(d,XInternAtom(d,selection,False))){XCloseDisplay(d);return false;}
 XVisualInfo query={.screen=screen,.depth=32,.class=TrueColor};int n=0;XVisualInfo *v=XGetVisualInfo(d,VisualScreenMask|VisualDepthMask|VisualClassMask,&query,&n);bool ok=false;
 for(int i=0;i<n&&!ok;i++){XRenderPictFormat *f=XRenderFindVisualFormat(d,v[i].visual);if(f&&f->type==PictTypeDirect&&f->direct.alphaMask){char id[32];snprintf(id,sizeof id,"%lu",v[i].visualid);ok=SDL_SetHint("SDL_VIDEO_X11_WINDOW_VISUALID",id)==SDL_TRUE;}}
 if(v) XFree(v);
 XCloseDisplay(d);
 return ok;
}
bool pso_desktop_alpha_check(SDL_Window *w){
 SDL_SysWMinfo info;SDL_VERSION(&info.version);if(!SDL_GetWindowWMInfo(w,&info)||info.subsystem!=SDL_SYSWM_X11)return false;
 Display *d=info.info.x11.display;Window win=info.info.x11.window;XWindowAttributes a;
 if(!XGetWindowAttributes(d,win,&a))return false;
 XRenderPictFormat *f=XRenderFindVisualFormat(d,a.visual);int bits=0;SDL_GL_GetAttribute(SDL_GL_ALPHA_SIZE,&bits);
 bool ok=a.depth==32&&f&&f->type==PictTypeDirect&&f->direct.alphaMask&&bits>=8;
 fprintf(stderr,"[Desktop alpha] X11 visual=0x%lx depth=%d alphaMask=0x%x EGL/GL alpha=%d supported=%s window=0x%lx\n",XVisualIDFromVisual(a.visual),a.depth,f?(unsigned)f->direct.alphaMask:0u,bits,ok?"yes":"no",win);
 if(ok){unsigned long zero=0;XDeleteProperty(d,win,XInternAtom(d,"_NET_WM_OPAQUE_REGION",False));XDeleteProperty(d,win,XInternAtom(d,"_NET_WM_WINDOW_OPACITY",False));XChangeProperty(d,win,XInternAtom(d,"_NET_WM_BYPASS_COMPOSITOR",False),XInternAtom(d,"CARDINAL",False),32,PropModeReplace,(unsigned char *)&zero,1);XSync(d,False);}
 return ok;
}
#else
bool pso_desktop_alpha_prepare(void){return false;}
bool pso_desktop_alpha_check(SDL_Window *w){(void)w;return false;}
#endif
void pso_desktop_alpha_reset(void){SDL_ResetHint("SDL_VIDEO_X11_WINDOW_VISUALID");SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE,0);}

void pso_desktop_alpha_init_hints(void){
 SDL_SetHintWithPriority("SDL_VIDEO_EGL_ALLOW_TRANSPARENCY","1",SDL_HINT_OVERRIDE);
 SDL_SetHintWithPriority("SDL_VIDEO_X11_NET_WM_BYPASS_COMPOSITOR","0",SDL_HINT_OVERRIDE);
 const char *driver=SDL_getenv("SDL_VIDEODRIVER"),*session=SDL_getenv("XDG_SESSION_TYPE");
 if((driver&&!SDL_strcmp(driver,"x11"))||(!driver&&session&&!SDL_strcmp(session,"x11")))SDL_SetHint("SDL_VIDEO_X11_FORCE_EGL","1");
}
