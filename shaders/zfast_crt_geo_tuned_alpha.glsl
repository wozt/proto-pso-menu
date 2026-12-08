#version 110

/*
    zfast_crt_geo - A simple, fast CRT shader.
    PSO Menu optional tuned derivative, 2026: runtime controls.
    Original file is retained unmodified as the default profile.

    Copyright (C) 2017 Greg Hogan (SoltanGris42)
    Copyright (C) 2023 Jose Linares (Dogway)

    This program is free software; you can redistribute it and/or modify it
    under the terms of the GNU General Public License as published by the Free
    Software Foundation; either version 2 of the License, or (at your option)
    any later version.


Notes:  This shader does scaling with a weighted linear filter
        based on the algorithm by Iñigo Quilez here:
        https://iquilezles.org/articles/texture/
        but modified to be somewhat sharper. Then a scanline effect that varies
        based on pixel brightness is applied along with a monochrome aperture mask.
        This shader runs at ~60fps on the Chromecast HD (10GFlops) on a 1080p display.
        (https://forums.libretro.com/t/android-googletv-compatible-shaders-nitpicky)

Dogway: I modified zfast_crt.glsl shader to include screen curvature,
        vignetting, round corners and phosphor*temperature. Horizontal pixel is left out
        from the Quilez' algo (read above) to provide a more S-Video like horizontal blur.
        The scanlines and mask are also now performed in the recommended linear light.
        For this to run smoothly on GPU deprived platforms like the Chromecast and
        older consoles, I had to remove several parameters and hardcode them into the shader.
        Another POV is to run the shader on handhelds like the Switch or SteamDeck so they consume less battery.

*/


// Parameter lines go here:
#pragma parameter SCANLINE_WEIGHT "Scanline Amount"     7.0 0.0 15.0 0.5
#pragma parameter MASK_DARK       "Mask Effect Amount"  0.5 0.0 1.0 0.05

#if defined(VERTEX)

#if __VERSION__ >= 130
#define COMPAT_VARYING out
#define COMPAT_ATTRIBUTE in
#define COMPAT_TEXTURE texture
#else
#define COMPAT_VARYING varying
#define COMPAT_ATTRIBUTE attribute
#define COMPAT_TEXTURE texture2D
#endif

#ifdef GL_ES
#define COMPAT_PRECISION mediump
#else
#define COMPAT_PRECISION
#endif

COMPAT_ATTRIBUTE vec4 VertexCoord;
COMPAT_ATTRIBUTE vec4 COLOR;
COMPAT_ATTRIBUTE vec4 TexCoord;
COMPAT_VARYING vec4 COL0;
COMPAT_VARYING vec4 TEX0;
COMPAT_VARYING vec2 invDims;
COMPAT_VARYING vec2 scale;

vec4 _oPosition1;
uniform mat4 MVPMatrix;
uniform COMPAT_PRECISION int FrameDirection;
uniform COMPAT_PRECISION int FrameCount;
uniform COMPAT_PRECISION vec2 OutputSize;
uniform COMPAT_PRECISION vec2 TextureSize;
uniform COMPAT_PRECISION vec2 InputSize;

// compatibility #defines
#define vTexCoord TEX0.xy

#ifdef PARAMETER_UNIFORM
// All parameter floats need to have COMPAT_PRECISION in front of them
uniform COMPAT_PRECISION float SCANLINE_WEIGHT;
uniform COMPAT_PRECISION float MASK_DARK;
#else
#define SCANLINE_WEIGHT 7.0
#define MASK_DARK 0.5
#endif

void main()
{
    gl_Position = MVPMatrix * VertexCoord;

    TEX0.xy = TexCoord.xy*1.00001;
    invDims = 1.0/TextureSize.xy;
}

#elif defined(FRAGMENT)

#ifdef GL_ES
#ifdef GL_FRAGMENT_PRECISION_HIGH
precision highp float;
#else
precision mediump float;
#endif
#define COMPAT_PRECISION mediump
#else
#define COMPAT_PRECISION
#endif

#if __VERSION__ >= 130
#define COMPAT_VARYING in
#define COMPAT_TEXTURE texture
out COMPAT_PRECISION vec4 FragColor;
#else
#define COMPAT_VARYING varying
#define FragColor gl_FragColor
#define COMPAT_TEXTURE texture2D
#endif

uniform COMPAT_PRECISION int FrameDirection;
uniform COMPAT_PRECISION int FrameCount;
uniform COMPAT_PRECISION vec2 OutputSize;
uniform COMPAT_PRECISION vec2 TextureSize;
uniform COMPAT_PRECISION vec2 InputSize;
uniform sampler2D Texture;
COMPAT_VARYING vec4 TEX0;
COMPAT_VARYING vec2 invDims;

// compatibility #defines
#define Source Texture
#define vTexCoord TEX0.xy
#define scale vec2(TextureSize.xy/InputSize.xy)

#ifdef PARAMETER_UNIFORM
// All parameter floats need to have COMPAT_PRECISION in front of them
uniform COMPAT_PRECISION float SCANLINE_WEIGHT;
uniform COMPAT_PRECISION float MASK_DARK;
#else
#define SCANLINE_WEIGHT 7.0
#define MASK_DARK 0.5
#endif

// NTSC Consumer CRTs usually had ~330 TVL (in the 300-350 range while for PVMs were 450 and above)
#define MSCL (OutputSize.y > 1499.0 ? 0.30 : 0.5)
// This compensates the scanline+mask embedded gamma from the beam dynamics
#define pwr vec3(1.0/((-0.0325*SCANLINE_WEIGHT+1.0)*(-0.311*MASK_DARK+1.0))-1.2)



// NTSC-J (D93) -> Rec709 D65 Joint Matrix (with D93 simulation)
// This is compensated for a linearization hack (RGB*RGB and then sqrt())
const mat3 P22D93 = mat3(
     1.00000, 0.00000, -0.06173,
     0.07111, 0.96887, -0.01136,
     0.00000, 0.08197,  1.07280);


// Returns gamma corrected output, compensated for scanline+mask embedded gamma
vec3 inv_gamma(vec3 col, vec3 power)
{
    vec3 cir  = col-1.0;
         cir *= cir;
         col  = mix(sqrt(col),sqrt(1.0-cir),power);
    return col;
}

uniform COMPAT_PRECISION float WarpX, WarpY, Vignette, Corner, Gamma, Sharpness;
uniform COMPAT_PRECISION float Phosphor, Compensation, Flicker, Time, VirtualLines;
uniform COMPAT_PRECISION float CrossStrength, CrossFrequency, CrossSoftness;

vec2 Warp(vec2 pos)
{
    pos = pos*2.0-1.0;
    pos *= vec2(1.0+(pos.y*pos.y)*WarpX,1.0+(pos.x*pos.x)*WarpY);
    return pos*0.5+0.5;
}

// Original Dogway polynomial beam: keep the warped, native source phase.
float dogway_beam(float phase)
{
    float f = fract(phase)-0.5;
    float Y = f*f;
    return max(0.0,1.5-SCANLINE_WEIGHT*(Y-Y*Y));
}

uniform float DesktopAlpha;
uniform float NativeFrameWidth, ContourSmoothing;
// 0981b: signed contour in warped UV, normalized by the local pixel gradient.
// This uses the same corner predicate as the original/tuned CRT mask.
float contour_field(vec2 uv, float corner) {
    vec2 p = Warp(uv);
    vec2 e = min(p, 1.0-p);
    float d = min(e.x,e.y);
    return corner>0.0 ? min(d,(e.x*e.y-corner)/max(max(e.x,e.y),0.0001)) : d;
}
float contour_distance(vec2 uv,float corner) {
    vec2 step_uv=0.5/max(OutputSize,vec2(1.0));
    float d=contour_field(uv,corner);
    // The expensive gradient is needed only near the visible silhouette.
    if(abs(d)>0.08) return d*max(OutputSize.x,OutputSize.y);
    float gx=contour_field(uv+vec2(step_uv.x,0.0),corner)-contour_field(uv-vec2(step_uv.x,0.0),corner);
    float gy=contour_field(uv+vec2(0.0,step_uv.y),corner)-contour_field(uv-vec2(0.0,step_uv.y),corner);
    return d/max(length(vec2(gx,gy)),0.00000001);
}
vec4 contour_finish(vec3 rgb,float alpha,vec2 uv,float corner) {
    float dist=contour_distance(uv,corner);
    float half_width=0.5*ContourSmoothing;
    if(dist < -half_width) return vec4(0.0);
    float coverage=half_width>0.0?smoothstep(-half_width,half_width,dist):step(0.0,dist);
    rgb=clamp(rgb,0.0,alpha);
    if(NativeFrameWidth>0.0) {
        float width=max(2.0,NativeFrameWidth*OutputSize.y);
        float band=1.0-smoothstep(width-1.0,width+0.5,dist);
        float rim=1.0-smoothstep(1.0,2.5,dist);
        float inner=1.0-smoothstep(0.0,1.5,abs(dist-width+1.0));
        float a=band*max(0.80,max(1.0*rim,0.92*inner));
        vec3 silver=mix(vec3(0.50,0.62,0.65),vec3(0.86,0.93,0.95),max(rim,inner));
        rgb=silver*a+rgb*(1.0-a);
        alpha=a+alpha*(1.0-a);
    }
    return vec4(min(rgb,vec3(alpha)),alpha)*coverage;
}

void main()
{
    vec2 uv = vTexCoord*scale;
    vec2 warped = Warp(uv);
    vec2 edge = min(warped,1.0-warped);
    float inside = step(0.0,min(edge.x,edge.y));
    float rounded = Corner<=0.0?inside:inside*step(Corner,edge.x*edge.y);
    vec2 xy = clamp(warped,0.0,1.0)/scale;

    // Original Quilez sampling is retained at CrossStrength=1.
    float ratio_scale = xy.y*TextureSize.y-0.5;
    float i = floor(ratio_scale)+0.5;
    float f = ratio_scale-i;
    float Y = f*f;
    float p = (i+4.0*Y*f)*invDims.y;
    vec2 sample_uv = vec2(xy.x,mix(xy.y,p,CrossStrength));
    vec3 raw = COMPAT_TEXTURE(Source,sample_uv).rgb;
    if(Sharpness<0.999){
        vec2 d = invDims*(3.0*(1.0-Sharpness));
        vec3 soft = (COMPAT_TEXTURE(Source,sample_uv-vec2(d.x,0.0)).rgb+
                     COMPAT_TEXTURE(Source,sample_uv+vec2(d.x,0.0)).rgb+
                     COMPAT_TEXTURE(Source,sample_uv-vec2(0.0,d.y)).rgb+
                     COMPAT_TEXTURE(Source,sample_uv+vec2(0.0,d.y)).rgb)*0.25;
        raw = mix(soft,raw,Sharpness);
    }

    float native_phase = xy.y*TextureSize.y*CrossFrequency-0.5;
    float warped_beam = dogway_beam(native_phase);
    // The average of Y-Y*Y over f in [-0.5,0.5] is 17/240.
    warped_beam = mix(warped_beam,max(0.0,1.5-SCANLINE_WEIGHT*(17.0/240.0)),CrossSoftness);
    float count = min(VirtualLines,max(1.0,OutputSize.y/3.0));
    float flat_beam = dogway_beam(uv.y*count-0.5);
    float beam = mix(flat_beam,warped_beam,CrossStrength);
    float whichmask = floor(vTexCoord.x*4.0*OutputSize.x)*-MSCL;
    float mask = 1.0+float(fract(whichmask)<MSCL)*-MASK_DARK;

    vec2 v = uv*(1.0-uv);
    float vig = clamp(sqrt(max(v.x*v.y*46.0,0.0)),0.0,1.0);
    vec3 linearRGB = raw*raw;
    vec3 colour = max(mix(linearRGB,linearRGB*P22D93,Phosphor),0.0);
    colour *= mix(1.0,vig,Vignette);
    colour *= mix(beam*mask,1.0,dot(clamp(colour,0.0,1.0),vec3(0.26667)));
    // Clamp only in the optional profile to avoid invalid sqrt at high gain.
    colour = clamp(colour,0.0,1.0);
    colour = mix(sqrt(colour),inv_gamma(colour,pwr),Compensation);
    colour = pow(max(colour,0.0),vec3(1.0/Gamma));
    colour *= 1.0-Flicker*(0.5+0.5*sin(Time*1.73+sin(Time*0.63)));
    vec3 out_rgb = clamp(colour*rounded,0.0,1.0);
    float out_alpha = 1.0;
    if (DesktopAlpha > 0.5) {
        out_alpha = COMPAT_TEXTURE(Source,sample_uv).a;
        if (Sharpness < 0.999) {
            vec2 d = invDims*(3.0*(1.0-Sharpness));
            float soft_alpha = (COMPAT_TEXTURE(Source,sample_uv-vec2(d.x,0.0)).a+
                                COMPAT_TEXTURE(Source,sample_uv+vec2(d.x,0.0)).a+
                                COMPAT_TEXTURE(Source,sample_uv-vec2(0.0,d.y)).a+
                                COMPAT_TEXTURE(Source,sample_uv+vec2(0.0,d.y)).a)*0.25;
            out_alpha = mix(soft_alpha,out_alpha,Sharpness);
        }
        FragColor = contour_finish(clamp(colour,0.0,1.0),clamp(out_alpha,0.0,1.0),uv,Corner);
        return;
    }
    FragColor = vec4(out_rgb,out_alpha);
}
#endif
