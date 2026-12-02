#include "internal.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>
void pso_color(Pso *p,SDL_Color c){SDL_SetRenderDrawColor(p->r,c.r,c.g,c.b,c.a);}
void pso_fill(Pso *p,SDL_Rect r,SDL_Color c){r.x+=p->dx;r=pso_ui_rect(p,r);pso_color(p,c);SDL_RenderFillRect(p->r,&r);}
static int inset(int y,int h,int radius){
 int d=y<radius?radius-y-1:y>=h-radius?y-(h-radius):0;
 return radius-(int)sqrt((double)(radius*radius-d*d));
}
static void outline(Pso *p,SDL_Rect r,int k,SDL_Color c){
 r.x+=p->dx;r=pso_ui_rect(p,r);k=(int)lroundf(k*p->ui_scale);if(k<1)k=1;
 if(r.w<2*k||r.h<2*k)return;
 pso_color(p,c);int x=r.x;
 for(int y=0;y<r.h;y++){int a=inset(y,r.h,k);if(y==0||y==r.h-1)SDL_RenderDrawLine(p->r,x+a,r.y+y,x+r.w-1-a,r.y+y);else{SDL_RenderDrawPoint(p->r,x+a,r.y+y);SDL_RenderDrawPoint(p->r,x+r.w-1-a,r.y+y);}}
}
static int frame_clamp(int n,int lo,int hi){return n<lo?lo:n>hi?hi:n;}
PsoFrameMaterial pso_frame_material_default(void){return (PsoFrameMaterial){PSO_FRAME_DOUBLE_CYAN,6,0,0,100};}
static PsoFrameMaterial frame_normalize(PsoFrameMaterial m){
 m.style=(PsoFrameStyle)frame_clamp((int)m.style,PSO_FRAME_DOUBLE_CYAN,PSO_FRAME_NONE);
 m.thickness=frame_clamp(m.thickness,2,24);
 m.shadow_depth=frame_clamp(m.shadow_depth,0,64);
 m.shadow_percent=frame_clamp(m.shadow_percent,0,100);
 m.highlight_percent=frame_clamp(m.highlight_percent,0,100);return m;
}
void pso_frame_material(Pso *p,PsoFrameMaterial m){if(p){p->frame_material=frame_normalize(m);p->frame_material_set=true;}}
void pso_frame_material_reset(Pso *p){if(p)p->frame_material_set=false;}
void pso_get_frame_material(Pso *p,PsoFrameMaterial *out){if(out)*out=p&&p->frame_material_set?p->frame_material:pso_frame_material_default();}
static SDL_Color frame_highlight(SDL_Color c,int percent){c.a=(Uint8)((int)c.a*percent/100);return c;}
static void frame_ring(Pso *p,SDL_Rect r,int radius,int i,SDL_Color c){
 if(i<0||r.w<=2*i||r.h<=2*i||!c.a)return;
 outline(p,(SDL_Rect){r.x+i,r.y+i,r.w-2*i,r.h-2*i},radius>i?radius-i:0,c);
}
/* Draw one non-overlapping rounded ring per pixel: the darkening fades inward,
 * and remains clipped to the panel. No texture, shader or alpha-mode change. */
static void frame_shadow(Pso *p,SDL_Rect r,int radius,int start,int depth,int strength){
 int limit=(r.w<r.h?r.w:r.h)/2-1;
 if(depth>limit-start)depth=limit-start;
 if(depth<=0||strength<=0)return;
 for(int j=0;j<depth;j++){
  float t=1.f-(float)j/depth;
  Uint8 a=(Uint8)(255.f*strength/100.f*t*t);
  frame_ring(p,r,radius,start+j,(SDL_Color){0,0,0,a});
 }
}
static void panel_impl(Pso *p,SDL_Rect r,const char *title,PsoFrameMaterial frame){
 if(r.w<48||r.h<48)return;
 int k=p->material_set?p->material.radius:24;
 if(k>r.w/2)k=r.w/2;
 if(k>r.h/2)k=r.h/2;
 int thickness=p->material_set?p->material.thickness:1+(int)(p->crt.scanlines*3);
 int pitch=p->material_set?pso_material_pitch(p->material):6;
 float contrast=p->material_set?p->material.contrast_percent/100.f:.45f*p->crt.scanlines;
 float gradient=p->material_set?p->material.gradient_percent/100.f:1.f;
 if(frame.style!=PSO_FRAME_NONE)outline(p,(SDL_Rect){r.x+2,r.y+3,r.w,r.h},k,(SDL_Color){0,0,0,110});
 for(int y=0;y<r.h;y++){
  int cut=inset(y,r.h,k);float f=1.f-(float)y/r.h;float light=.72f+.72f*f;
  light=1.f+(light-1.f)*gradient;
  if(y%pitch < thickness)light*=1.f-contrast; /* horizontal PSO material */
  SDL_Color c=p->theme.fill;c.r=(Uint8)(c.r*light>255?255:c.r*light);c.g=(Uint8)(c.g*light>255?255:c.g*light);c.b=(Uint8)(c.b*light>255?255:c.b*light);
  pso_fill(p,(SDL_Rect){r.x+cut,r.y+y,r.w-2*cut,1},c);
 }
 /* Standard double cyan remains byte-for-byte equivalent at default settings. */
 int width=frame.thickness,limit=(r.w<r.h?r.w:r.h)/2-2;
 if(width>limit)width=limit;
 if(frame.style==PSO_FRAME_DOUBLE_CYAN||frame.style==PSO_FRAME_SILVER){
  bool silver=frame.style==PSO_FRAME_SILVER;
  frame_ring(p,r,k,0,frame_highlight(silver?(SDL_Color){196,207,208,235}:p->theme.edge,frame.highlight_percent));
  frame_ring(p,r,k,1,frame_highlight(silver?(SDL_Color){115,136,140,235}:(SDL_Color){69,152,163,220},frame.highlight_percent));
  for(int i=2;i<width;i++)frame_ring(p,r,k,i,(SDL_Color){6,24,30,225});
  frame_ring(p,r,k,width,frame_highlight(silver?(SDL_Color){124,150,151,240}:p->theme.inner,frame.highlight_percent));
  frame_ring(p,r,k,width+1,frame_highlight(silver?(SDL_Color){50,86,91,200}:(SDL_Color){69,152,163,205},frame.highlight_percent));
  frame_shadow(p,r,k,width+2,frame.shadow_depth,frame.shadow_percent);
 }else if(frame.style==PSO_FRAME_DARK){
  frame_ring(p,r,k,0,frame_highlight((SDL_Color){145,156,158,235},frame.highlight_percent));
  frame_ring(p,r,k,1,(SDL_Color){7,13,16,245});
  for(int i=2;i<=width;i++)frame_ring(p,r,k,i,(SDL_Color){3,10,14,235});
  frame_shadow(p,r,k,width+1,frame.shadow_depth,frame.shadow_percent);
 }else frame_shadow(p,r,k,0,frame.shadow_depth,frame.shadow_percent);
 if(title&&*title)pso_label(p,r.x+26,r.y+18,title,p->theme.edge);
}
void pso_panel_styled(Pso *p,SDL_Rect r,const char *title,PsoFrameMaterial m){if(p)panel_impl(p,r,title,frame_normalize(m));}
void pso_panel(Pso *p,SDL_Rect r,const char *title){PsoFrameMaterial m;pso_get_frame_material(p,&m);pso_panel_styled(p,r,title,m);}
void pso_panel_light(Pso *p,SDL_Rect r,const char *title){PsoFrameMaterial m;pso_get_frame_material(p,&m);m.style=PSO_FRAME_SILVER;pso_panel_styled(p,r,title,m);}
static void label_impl(Pso *p,int x,int y,const char *s,SDL_Color c,const SDL_Rect *fit){if(!s||!*s)return;unsigned i;for(i=0;i<128;i++)if(p->cache[i].key&&!strcmp(p->cache[i].key,s))break;
 if(i==128){i=p->next++%128;free(p->cache[i].key);SDL_DestroyTexture(p->cache[i].texture);p->cache[i].key=NULL;p->cache[i].texture=NULL;SDL_Surface *surface=TTF_RenderUTF8_Blended(p->font,s,(SDL_Color){255,255,255,255});if(!surface)return;p->cache[i].texture=SDL_CreateTextureFromSurface(p->r,surface);p->cache[i].w=surface->w;p->cache[i].h=surface->h;SDL_FreeSurface(surface);if(!p->cache[i].texture)return;p->cache[i].key=malloc(strlen(s)+1);if(p->cache[i].key)strcpy(p->cache[i].key,s);SDL_SetTextureBlendMode(p->cache[i].texture,SDL_BLENDMODE_BLEND);}
 SDL_Texture *t=p->cache[i].texture;SDL_Rect r={x+p->dx+1,y+1,p->cache[i].w,p->cache[i].h};
 if(fit){SDL_Rect target=pso_ui_rect(p,*fit);int w=target.w-4,h=target.h-4;if(w<=0||h<=0||r.w<=0||r.h<=0)return;float scale=fminf(1.f,fminf((float)w/r.w,(float)h/r.h));r.w=(int)(r.w*scale);r.h=(int)(r.h*scale);r.x=target.x+(target.w-r.w)/2+1;r.y=target.y+(target.h-r.h)/2+1;}else{int px,py;pso_ui_point(p,r.x,r.y,&px,&py);r.x=px;r.y=py;}SDL_SetTextureColorMod(t,0,0,0);SDL_SetTextureAlphaMod(t,190);SDL_RenderCopy(p->r,t,NULL,&r);r.x--;r.y--;SDL_SetTextureColorMod(t,c.r,c.g,c.b);SDL_SetTextureAlphaMod(t,c.a);SDL_RenderCopy(p->r,t,NULL,&r);}
void pso_label(Pso *p,int x,int y,const char *s,SDL_Color c){label_impl(p,x,y,s,c,NULL);}
void pso_key_label(Pso *p,SDL_Rect r,const char *s,SDL_Color c){label_impl(p,r.x,r.y,s,c,&r);}
void pso_text(Pso *p,int x,int y,const char *s){pso_label(p,x,y,s,p->theme.text);}
void pso_bar(Pso *p,SDL_Rect r,float f,SDL_Color c){if(r.w<8||r.h<8)return;if(!isfinite(f)||f<0)f=0;if(f>1)f=1;pso_fill(p,r,p->theme.track);int w=(int)((r.w-8)*f);for(int y=0;y<r.h-8;y++){float a=y<(r.h-8)/2?1.f:.65f;SDL_Color shade={(Uint8)(c.r*a),(Uint8)(c.g*a),(Uint8)(c.b*a),c.a};pso_fill(p,(SDL_Rect){r.x+4,r.y+4+y,w,1},shade);}if(w>0)pso_fill(p,(SDL_Rect){r.x+4,r.y+4,w,2},(SDL_Color){220,255,235,180});outline(p,r,1,p->theme.inner);}
void pso_tooltip(Pso *p,SDL_Rect r,const char *s){pso_panel(p,r,NULL);pso_text(p,r.x+24,r.y+24,s);}
