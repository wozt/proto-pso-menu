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
static inline void cyber_project_xy(float x,float y,int curvature,float *px,float *py){
    float a=(x-960.f)/960.f,b=(y-540.f)/540.f,k=curvature/100.f;
    *px=960.f+960.f*a*(1.f+k*b*b);
    *py=540.f+540.f*b*(1.f+k*a*a);
}
static inline float cyber_visibility(float x,float y,int center){
    float a=(x-960.f)/960.f,b=(y-540.f)/540.f;
    float d=a*a+b*b;if(d>1)d=1;
    float min=center/100.f;
    return min+(1-min)*d;
}
#endif
