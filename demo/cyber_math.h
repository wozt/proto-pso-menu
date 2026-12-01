#ifndef PSO_CYBER_MATH_H
#define PSO_CYBER_MATH_H
#include <stdint.h>
#include <stdbool.h>
#include <math.h>
/* All functions are independent of SDL, allowing headless regression tests. */
static inline uint32_t cyber_hash(uint32_t x){
    x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;return x^(x>>16);
}
typedef struct { float alpha; int next; } CyberPhase;
static inline CyberPhase cyber_phase(double f,int hold_percent,int blank_percent){
    double hold=hold_percent/100.0,blank=blank_percent/100.0;
    double fade=(1.0-hold-blank)*0.5;
    if(f<hold)return (CyberPhase){1,0};
    if(f<hold+fade)return (CyberPhase){(float)(1-(f-hold)/fade),0};
    if(f<hold+fade+blank)return (CyberPhase){0,0};
    return (CyberPhase){(float)((f-hold-fade-blank)/fade),1};
}
/* Reference projection: a view from inside a sphere.  Horizontal and vertical
 * curvature control the two angular extents; a rearward camera offset gives
 * the PSO-like inward bend without cell inversions. */
static inline float cyber_curve_amount(int curvature){
    float c=curvature/100.f;
    return c<-2.5f?-2.5f:c>2.5f?2.5f:c;
}
/* Preserve the established 0-100 response, then progressively compress the
 * extended 100-250 range so the sphere stays front-facing and well behaved. */
static inline float cyber_axis_strength(float amount){
    return amount>1.f?1.f+(amount-1.f)*.2f:amount;
}
static inline void cyber_project_sphere_250(float x,float y,int curvature,int vertical,float *px,float *py){
    float a=(x-960.f)/960.f,b=(y-540.f)/540.f;
    float c=cyber_curve_amount(curvature);
    if(c==0.f){*px=x;*py=y;return;}
    float strength=cyber_axis_strength(fabsf(c));
    float vamount=vertical<0?0.f:vertical>250?2.5f:vertical*.01f;
    float vstrength=cyber_axis_strength(vamount);
    float lon=a*.95f*strength,lat=b*.54f*strength*vstrength;
    float camera=c<0.f?-.45f*strength:.18f*strength;
    float z=cosf(lon)*cosf(lat)-camera;
    float nx=sinf(.95f*strength)/(cosf(.95f*strength)-camera);
    *px=960.f+960.f*(sinf(lon)*cosf(lat)/z)/nx;
    if(vstrength==0.f)*py=y;
    else {float ny=sinf(.54f*strength*vstrength)/(cosf(.54f*strength*vstrength)-camera);*py=540.f+540.f*(sinf(lat)/z)/ny;}
}
/* Curvature control units: one displayed percent is four internal units.
 * Preserve the old spherical projection through 250 internal units. Above
 * that, extend its projected surface without crossing a spherical pole.
 * This is a geometric continuation, not a larger literal sphere angle. */
static inline int cyber_curvature_ui(int value){
    if(value<0)value=-value;
    if(value>400)value=400;
    return (value+2)/4;
}
static inline int cyber_curvature_internal(int value){
    return (value<0?0:value>100?100:value)*4;
}
static inline float cyber_extra_strength(int value){
    float a=fabsf((float)value);
    return a<=250.f?0.f:a>=400.f?1.f:(a-250.f)/150.f;
}
static inline float cyber_extended_axis(float t,float strength){
    float k=.85f*strength;
    /* Linear continuation of the cubic outside the visible domain avoids
       huge coordinates in the overscan while retaining positive slope. */
    float a=fabsf(t),v;
    if(a<=1.f)v=a*(1.f+k*a*a)/(1.f+k);
    else v=1.f+(a-1.f)*(1.f+3.f*k)/(1.f+k);
    return copysignf(v,t);
}
static inline float cyber_extended_cross(float t,float strength){
    return 1.f-.38f*strength*(t*t/(1.f+t*t));
}
static inline void cyber_project_reference_70(float x,float y,int curvature,int vertical,float *px,float *py){
    float ex=cyber_extra_strength(curvature),ey=cyber_extra_strength(vertical);
    cyber_project_sphere_250(x,y,curvature,vertical,px,py);
    if(ex==0.f&&ey==0.f)return;
    float a=(*px-960.f)/960.f,b=(*py-540.f)/540.f;
    *px=960.f+960.f*cyber_extended_axis(a,ex)*cyber_extended_cross(b,ey);
    *py=540.f+540.f*cyber_extended_axis(b,ey)*cyber_extended_cross(a,ex);
}
/* 0952: keep the exact 70% reference, then strengthen it through a shared
 * elliptical field in normalized screen space. At equal controls the extra
 * scale is rotationally symmetric in this space (oval in physical pixels).
 * Unlike the former separable cubic/cross extension, there are no axial
 * troughs. The scale is positive, bounded and monotonically increasing with
 * radius, and stays continuous at the 70% transition. */
static inline float cyber_oval_strength(int value){
    float a=fabsf((float)value);
    return a<=280.f?0.f:a>=400.f?1.f:(a-280.f)/120.f;
}
static inline float cyber_oval_scale(float r2,float strength){
    return 1.f-.42f*strength*(1.f-r2)/(1.f+r2);
}
static inline void cyber_project_xy_v(float x,float y,int curvature,int vertical,float *px,float *py){
    float ex=cyber_oval_strength(curvature),ey=cyber_oval_strength(vertical);
    int h=curvature < -280 ? -280 : curvature > 280 ? 280 : curvature;
    int v=vertical > 280 ? 280 : vertical;
    cyber_project_reference_70(x,y,h,v,px,py);
    if(ex==0.f&&ey==0.f)return;
    float a=(*px-960.f)/960.f,b=(*py-540.f)/540.f;
    float r2=a*a+b*b;
    *px=960.f+960.f*a*cyber_oval_scale(r2,ex);
    *py=540.f+540.f*b*cyber_oval_scale(r2,ey);
    /* 0953: radial gain increases off-axis and eventually counteracts the
       inward bow of vertical lines. Anchor X at 80%, then increase its
       inward bow using a bounded, even vertical-coordinate factor.
       Y retains the 0952 mapping, including its independent control. */
    if(ex>1.f/3.f){
        float t=(ex-1.f/3.f)*1.5f;
        float x80=a*cyber_oval_scale(r2,1.f/3.f);
        float u=(y-540.f)/540.f;
        float u2=u*u;
        *px=960.f+960.f*x80*(1.f-.32f*t*u2/(1.f+u2));
    }
}
/* 0954: symmetric diagonal morph. Positive pulls the four diagonal
 * sectors inward; negative pushes them outward. Axes remain fixed.
 * The bounded radial field decays outside the screen. Along every ray,
 * w = K*r^4/(1+r^2)^3; |w+r*w'| < 2, so the 0.30 amplitude
 * keeps the radial derivative positive for both signs. */
static inline void cyber_diagonal_morph(float *px,float *py,int diagonal){
    if(diagonal==0)return;
    float a=(*px-960.f)/960.f,b=(*py-540.f)/540.f;
    float r2=a*a+b*b,den=1.f+r2;
    float w=27.f*(a*a/den)*(b*b/den)/den;
    float d=diagonal<-100?-1.f:diagonal>100?1.f:diagonal*.01f;
    float scale=1.f-.30f*d*w;
    *px=960.f+960.f*a*scale;
    *py=540.f+540.f*b*scale;
}
static inline void cyber_project_xy_d(float x,float y,int curvature,int vertical,int diagonal,float *px,float *py){
    cyber_project_xy_v(x,y,curvature,vertical,px,py);
    cyber_diagonal_morph(px,py,diagonal);
}
static inline void cyber_project_basis_d(float x,float y,int curvature,int vertical,int diagonal,
                                        float *xx,float *xy,float *yx,float *yy){
    if(diagonal==0){
        float ax,ay,bx,by;
        cyber_project_xy_v(x-.5f,y,curvature,vertical,&ax,&ay);
        cyber_project_xy_v(x+.5f,y,curvature,vertical,&bx,&by);
        *xx=bx-ax;*xy=by-ay;
        cyber_project_xy_v(x,y-.5f,curvature,vertical,&ax,&ay);
        cyber_project_xy_v(x,y+.5f,curvature,vertical,&bx,&by);
        *yx=bx-ax;*yy=by-ay;return;
    }
    float ax,ay,bx,by;
    cyber_project_xy_d(x-.5f,y,curvature,vertical,diagonal,&ax,&ay);
    cyber_project_xy_d(x+.5f,y,curvature,vertical,diagonal,&bx,&by);
    *xx=bx-ax;*xy=by-ay;
    cyber_project_xy_d(x,y-.5f,curvature,vertical,diagonal,&ax,&ay);
    cyber_project_xy_d(x,y+.5f,curvature,vertical,diagonal,&bx,&by);
    *yx=bx-ax;*yy=by-ay;
}
static inline void cyber_project_xy(float x,float y,int curvature,float *px,float *py){
    cyber_project_xy_v(x,y,curvature,100,px,py);
}
static inline void cyber_project_basis_v(float x,float y,int curvature,int vertical,
                                       float *xx,float *xy,float *yx,float *yy){
    const float d=.5f;float ax,ay,bx,by;
    cyber_project_xy_v(x-d,y,curvature,vertical,&ax,&ay);
    cyber_project_xy_v(x+d,y,curvature,vertical,&bx,&by);
    *xx=bx-ax;*xy=by-ay;
    cyber_project_xy_v(x,y-d,curvature,vertical,&ax,&ay);
    cyber_project_xy_v(x,y+d,curvature,vertical,&bx,&by);
    *yx=bx-ax;*yy=by-ay;
}
static inline void cyber_project_basis(float x,float y,int curvature,float *xx,float *xy,float *yx,float *yy){
    cyber_project_basis_v(x,y,curvature,100,xx,xy,yx,yy);
}
/* Experimental perspective surfaces.  They are intentionally separate from
 * cyber_project_xy: projection 0 remains the unchanged 0948 reference. */
typedef struct { int mode,fov,depth,radius,coverage; } CyberSurface;
static inline bool cyber_project_surface(float x,float y,const CyberSurface *s,float *px,float *py){
    if(!s||s->mode==0){cyber_project_xy(x,y,-80,px,py);return true;}
    if(s->mode==1){*px=x;*py=y;return true;}
    float u=(x-960.f)/960.f,v=(y-540.f)/540.f;
    float r=s->radius<50?50.f:s->radius>500?500.f:(float)s->radius;
    float cover=(s->coverage<30?30.f:s->coverage>170?170.f:(float)s->coverage)*.00872664626f;
    float vfov=(s->fov<15?15.f:s->fov>100?100.f:(float)s->fov)*.00872664626f;
    float lon=u*cover, lat=v*atanf(tanf(cover)/(16.f/9.f));
    float sx,sy,sz;
    if(s->mode==2){sx=r*sinf(lon)*cosf(lat);sy=r*sinf(lat);sz=r*cosf(lon)*cosf(lat);}
    else {sx=r*sinf(lon);sy=r*v*tanf(atanf(tanf(cover)/(16.f/9.f)));sz=r*cosf(lon);}
    float camera=r*(s->depth<-90?-90:s->depth>90?90:s->depth)*.01f;
    float z=sz-camera;
    if(!isfinite(z)||z<r*.02f)return false;
    float scale=540.f/tanf(vfov*.5f);
    *px=960.f+sx*scale/z;*py=540.f-sy*scale/z;
    return isfinite(*px)&&isfinite(*py);
}
/* 0955: geodesic polar chart of the interior of an ellipsoid.
 * A regular lattice is placed in the tangent plane of the forward pole.
 * Its radius is an angular distance, not latitude or longitude. The sphere
 * is then stretched into an ellipsoid and projected from an interior camera.
 * This chart has no separate horizontal/vertical polar pinches. At equal
 * controls the density contours are ellipses, not a four-lobed cross.
 * A single focal length implements a real vertical FOV. No post-projection
 * morph is used. The rear pole is outside the visible camera half-space. */
#define CYBER_ANGLE 1.15f
#define CYBER_PI 3.14159265358979323846f
static inline float cyber_ellipsoid_radius(int curvature){
    float t=fminf(1.f,fabsf((float)curvature)/400.f);
    return 2.2f-1.35f*t;
}
static inline bool cyber_project_inside(float x,float y,int horizontal,int vertical,
                                       int depth,int fov,float *px,float *py){
    float a=(x-960.f)/960.f,b=(y-540.f)/540.f;
    float r=hypotf(a,b),theta=r*CYBER_ANGLE;
    if(theta>=CYBER_PI)return false;
    float rx=cyber_ellipsoid_radius(horizontal),ry=cyber_ellipsoid_radius(vertical)*.5625f;
    float camera=fmaxf(-.90f,fminf(.90f,depth*.01f));
    float z=cosf(theta)-camera;
    if(z<=.0001f)return false;
    float radial=r>0.f?sinf(theta)/r:CYBER_ANGLE;
    float angle=fmaxf(15.f,fminf(100.f,(float)fov));
    float focal=540.f/tanf(angle*CYBER_PI/360.f);
    *px=960.f+focal*rx*a*radial/z;
    *py=540.f+focal*ry*b*radial/z;
    return isfinite(*px)&&isfinite(*py)&&fabsf(*px)<1000000.f&&fabsf(*py)<1000000.f;
}
static inline bool cyber_inside_basis(float x,float y,int h,int v,int depth,int fov,
                                      float *xx,float *xy,float *yx,float *yy){
    float ax,ay,bx,by;
    if(!cyber_project_inside(x-.5f,y,h,v,depth,fov,&ax,&ay)||
       !cyber_project_inside(x+.5f,y,h,v,depth,fov,&bx,&by))return false;
    *xx=bx-ax;*xy=by-ay;
    if(!cyber_project_inside(x,y-.5f,h,v,depth,fov,&ax,&ay)||
       !cyber_project_inside(x,y+.5f,h,v,depth,fov,&bx,&by))return false;
    *yx=bx-ax;*yy=by-ay;
    return true;
}
static inline float cyber_grid_pitch(int glyph_spacing){return glyph_spacing*.5f;}
static inline float cyber_glyph_coordinate(float grid_origin,int glyph_index,int glyph_spacing){
    return grid_origin+(glyph_index+1)*glyph_spacing;
}
/* Distance is in projected screen space, not in unwarped lattice space. */
static inline float cyber_edge_weight(float x,float y){
    float a=(x-960.f)/960.f,b=(y-540.f)/540.f;
    float d=hypotf(a,b*.78f);
    float t=(d-.28f)/.72f;
    if(t<0.f)t=0.f;
    if(t>1.f)t=1.f;
    return t*t*(3.f-2.f*t);
}
static inline float cyber_visibility(float x,float y,int center){
    float min=center/100.f;
    return min+(1.f-min)*cyber_edge_weight(x,y);
}
static inline float cyber_grid_visibility(float x,float y){
    return 1.f-.90f*cyber_edge_weight(x,y);
}
#endif
