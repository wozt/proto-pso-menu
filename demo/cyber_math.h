#ifndef PSO_CYBER_MATH_H
#define PSO_CYBER_MATH_H
#include <stdint.h>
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
/*
 * A signed, radial cubic projection.  Negative values are concave: logical
 * cells are tighter in the centre and expand smoothly towards the edge.
 * Positive values are convex.  The coefficients keep the Jacobian positive
 * over the complete 1920x1080 logical canvas, including its corners.
 */
static inline float cyber_curve_amount(int curvature){
    float c=(float)curvature/100.f;
    if(c<-1.f)c=-1.f;
    if(c>1.f)c=1.f;
    return c<0.f ? -c*.42f : -c*.18f;
}
static inline void cyber_project_xy(float x,float y,int curvature,float *px,float *py){
    float a=(x-960.f)/960.f,b=(y-540.f)/540.f;
    float k=cyber_curve_amount(curvature);
    float scale=1.f-k+k*(a*a+b*b);
    *px=960.f+960.f*a*scale;
    *py=540.f+540.f*b*scale;
}
/* Local derivatives of the projected logical axes.  Glyphs use these same
 * derivatives as the grid, so their size and orientation follow the surface. */
static inline void cyber_project_basis(float x,float y,int curvature,
                                       float *xx,float *xy,float *yx,float *yy){
    const float d=.5f;float ax,ay,bx,by;
    cyber_project_xy(x-d,y,curvature,&ax,&ay);
    cyber_project_xy(x+d,y,curvature,&bx,&by);
    *xx=bx-ax;*xy=by-ay;
    cyber_project_xy(x,y-d,curvature,&ax,&ay);
    cyber_project_xy(x,y+d,curvature,&bx,&by);
    *yx=bx-ax;*yy=by-ay;
}
static inline float cyber_grid_pitch(int glyph_spacing){return glyph_spacing*.5f;}
static inline float cyber_glyph_coordinate(float grid_origin,int glyph_index,int glyph_spacing){
    return grid_origin+(glyph_index+1)*glyph_spacing;
}
static inline float cyber_visibility(float x,float y,int center){
    float a=(x-960.f)/960.f,b=(y-540.f)/540.f;
    float d=a*a+b*b;if(d>1)d=1;
    float min=center/100.f;
    return min+(1-min)*d;
}
#endif
