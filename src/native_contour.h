#ifndef PSO_NATIVE_CONTOUR_H
#define PSO_NATIVE_CONTOUR_H
#include <math.h>
/* Shared mathematical contract with the alpha CRT shaders: warped UV,
 * rounded product mask, local gradient in output pixels. */
static inline double pso_contour_clamp(double x,double lo,double hi,double fallback){return !isfinite(x)?fallback:fmax(lo,fmin(hi,x));}
static inline void pso_contour_warp(double *u,double *v,double wx,double wy){double a=2*(*u)-1,b=2*(*v)-1;*u=(a*(1+b*b*wx)+1)*.5;*v=(b*(1+a*a*wy)+1)*.5;}
static inline double pso_contour_field(double u,double v,double wx,double wy,double corner){
 pso_contour_warp(&u,&v,wx,wy);double x=fmin(u,1-u),y=fmin(v,1-v),d=fmin(x,y);
 return corner>0?fmin(d,.5*(x+y-sqrt((x-y)*(x-y)+4*corner))):d;
}
static inline double pso_contour_distance(double u,double v,double wx,double wy,double corner,double w,double h){
 double x=2*u-1,y=2*v-1,px=.5+.5*x*(1+y*y*wx),py=.5+.5*y*(1+x*x*wy);
 double ex=fmin(px,1-px),ey=fmin(py,1-py),sx=px<.5?1:-1,sy=py<.5?1:-1;
 w=fmax(w,1);h=fmax(h,1);
 double gx1=sx*(1+y*y*wx)*h/w,gx2=sx*2*x*y*wx;
 double gy1=sy*2*x*y*wy*h/w,gy2=sy*(1+x*x*wy);
 double d=fmin(ex/fmax(hypot(gx1,gx2),.000001),ey/fmax(hypot(gy1,gy2),.000001));
 if(corner>0){
  double delta=ex-ey,q=sqrt(delta*delta+4*corner);
  double a=1-delta/q,b=1+delta/q;
  d=fmin(d,(ex+ey-q)/fmax(hypot(a*gx1+b*gy1,a*gx2+b*gy2),.000001));
 }
 return d*h;
}
#endif
