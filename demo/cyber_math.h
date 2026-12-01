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
static inline void cyber_project_xy_v(float x,float y,int curvature,int vertical,float *px,float *py){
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
