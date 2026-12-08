#ifndef PSO_NATIVE_CONTOUR_GLSL_H
#define PSO_NATIVE_CONTOUR_GLSL_H
/* 0981c: signed distances in output pixels. Mirror native_contour.h. */
static const char *pso_native_contour_glsl =
"#if defined(VERTEX)\n"
"attribute vec4 VertexCoord;\n"
"void main(){gl_Position=VertexCoord;}\n"
"#else\n"
"#ifdef GL_FRAGMENT_PRECISION_HIGH\nprecision highp float;\n#else\nprecision mediump float;\n#endif\n"
"uniform vec2 Size,Origin,WarpAmount; uniform float Corner,FrameWidth,SmoothWidth,MaskPass;\n"
"float distance_px(vec2 v){\n"
" vec2 a=v*2.0-1.0;float x=a.x,y=a.y;float wx=WarpAmount.x,wy=WarpAmount.y;\n"
" vec2 p=0.5+0.5*vec2(x*(1.0+y*y*wx),y*(1.0+x*x*wy));\n"
" vec2 e=min(p,1.0-p),s=mix(vec2(1.0),vec2(-1.0),step(vec2(0.5),p));\n"
" vec2 gx=s.x*vec2((1.0+y*y*wx)*Size.y/Size.x,2.0*x*y*wx);\n"
" vec2 gy=s.y*vec2(2.0*x*y*wy*Size.y/Size.x,1.0+x*x*wy);\n"
" float dx=e.x/max(length(gx),0.000001),dy=e.y/max(length(gy),0.000001);\n"
" float d=min(dx,dy);\n"
" if(Corner>0.0){float c=(e.x*e.y-Corner)/max(length(e.y*gx+e.x*gy),0.000001);d=min(d,c);}\n"
" return d*Size.y;}\n"
"void main(){\n"
" vec2 uv=(gl_FragCoord.xy-Origin)/Size;uv.y=1.0-uv.y;\n"
" float d=distance_px(uv);float halfAA=0.5*SmoothWidth;\n"
" float cover=halfAA>0.0?smoothstep(-halfAA,halfAA,d):step(0.0,d);\n"
" if(MaskPass>0.5){gl_FragColor=vec4(cover);return;}\n"
" float width=max(2.0,FrameWidth);float band=1.0-smoothstep(width-1.0,width+0.5,d);\n"
" float rim=1.0-smoothstep(1.0,2.5,d);float inner=1.0-smoothstep(0.0,1.5,abs(d-width+1.0));\n"
" float a=cover*band*max(0.80,max(rim,0.92*inner));\n"
" vec3 silver=mix(vec3(0.50,0.62,0.65),vec3(0.86,0.93,0.95),max(rim,inner));\n"
" gl_FragColor=vec4(silver*a,a);}\n"
"#endif\n";
#endif
