#version 110
// Port of wozt/miniconsole shaders/zfast_crt_geo_terminal.glsl.
#pragma parameter SCANLINE_WEIGHT "Scanline Amount" 7.0 0.0 15.0 0.5
#pragma parameter MASK_DARK "Mask Effect Amount" 0.0 0.0 1.0 0.05
#pragma parameter WARP_X "Horizontal Warp" 0.0276 0.0 0.08 0.002
#pragma parameter WARP_Y "Vertical Warp" 0.0414 0.0 0.10 0.002
#pragma parameter CHROMA "Chromatic Offset" 0.0019 0.0 0.006 0.0002
#if defined(VERTEX)
attribute vec4 VertexCoord;
attribute vec4 TexCoord;
varying mediump vec2 vTexCoord;
void main(){gl_Position=VertexCoord;vTexCoord=TexCoord.xy;}
#elif defined(FRAGMENT)
#ifdef GL_ES
#ifdef GL_FRAGMENT_PRECISION_HIGH
precision highp float;
#else
precision mediump float;
#endif
#endif
uniform sampler2D Texture;
uniform vec2 OutputSize;
uniform vec2 TextureSize;
uniform vec2 InputSize;
uniform float u_terminal_h;
uniform float SCANLINE_WEIGHT;
uniform float MASK_DARK;
uniform float WARP_X;
uniform float WARP_Y;
uniform float CHROMA;
varying mediump vec2 vTexCoord;
vec2 Warp(vec2 pos){pos=pos*2.0-1.0;pos*=vec2(1.0+pos.y*pos.y*WARP_X,1.0+pos.x*pos.x*WARP_Y);return pos*0.5+0.5;}
void main(){
 float terminal_frac=clamp(u_terminal_h/OutputSize.y,0.0,1.0);
 if(vTexCoord.y>terminal_frac||terminal_frac<=0.0){gl_FragColor=texture2D(Texture,vTexCoord);return;}
 vec2 local=vec2(vTexCoord.x,vTexCoord.y/terminal_frac);vec2 xy=Warp(local);vec2 corn=min(xy,1.0-xy);
 float corner=smoothstep(0.0,0.035,corn.x)*smoothstep(0.0,0.045,corn.y);
 xy=clamp(xy,vec2(0.001),vec2(0.999));xy.y*=terminal_frac;
 vec2 off=vec2(CHROMA,0.0);vec3 col=vec3(texture2D(Texture,xy+off).r,texture2D(Texture,xy).g,texture2D(Texture,xy-off).b);
 vec2 vigp=local*(1.0-local);float vig=clamp(sqrt(vigp.x*vigp.y*46.0),0.0,1.0);
 float line=fract(gl_FragCoord.y*0.5);float scan=mix(1.0-SCANLINE_WEIGHT*0.04,1.06,smoothstep(0.18,0.82,line));
 float mx=mod(gl_FragCoord.x,3.0);float mask=1.0-(mx<1.0?MASK_DARK*0.44:(mx<2.0?MASK_DARK*0.18:0.0));
 col*=scan*mask;col*=mix(0.78,1.08,vig)*corner;col=sqrt(max(col,0.0));gl_FragColor=vec4(col,1.0);
}
#endif
