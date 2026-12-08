#include "pso_gles.h"
#include <GLES2/gl2.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
typedef struct {
 GLuint program; GLint texture,output_size,texture_size,input_size,mvp,scan,mask,frame_direction,frame_count,vertex,texcoord;
 GLint warp_x,warp_y,vignette,corner,gamma,sharpness,phosphor,compensation,flicker,time,virtual_lines,cross_strength,cross_frequency,cross_softness;
} PsoGlesLocations;
struct PsoGles { SDL_Window *window; SDL_GLContext ctx; GLuint shader,copy,overlay,tex,vbo,flip_vbo,tuned,overlay_fbo,overlay_tex,cyber,cyber_vbo,cyber_fbo,cyber_tex,glyph,glyph_vbo,glyph_tex; PsoGlesLocations shader_locations,copy_locations,overlay_locations,tuned_locations; GLint overlay_color,overlay_alpha,cyber_position,cyber_color,cyber_size,glyph_position,glyph_color,glyph_uv,glyph_size,glyph_atlas; int w,h,glyph_capacity,glyph_w,glyph_h; unsigned cyber_revision,glyph_revision; int cyber_vertices; bool cyber_active,rendered,desktop_alpha,alpha_measured,previous_alpha; PsoGlesAlphaStats alpha_stats; float native_frame_width,contour_smoothing; GLuint native_contour_program;
 PsoRetroFx fx; GLuint fx_fbo,fx_tex[5],fx_blur,fx_history,fx_final;
 int fx_w,fx_h,fx_div,fx_ping,fx_jitter_sign; bool fx_history_valid,fx_failed;
 uint32_t fx_last,fx_rng,fx_next_jitter,fx_jitter_until;
};
static PsoGlesLocations locations(GLuint program){
 PsoGlesLocations l={.program=program};
 if(!program)return l;
 l.texture=glGetUniformLocation(program,"Texture");l.output_size=glGetUniformLocation(program,"OutputSize");l.texture_size=glGetUniformLocation(program,"TextureSize");l.input_size=glGetUniformLocation(program,"InputSize");l.mvp=glGetUniformLocation(program,"MVPMatrix");l.scan=glGetUniformLocation(program,"SCANLINE_WEIGHT");l.mask=glGetUniformLocation(program,"MASK_DARK");l.frame_direction=glGetUniformLocation(program,"FrameDirection");l.frame_count=glGetUniformLocation(program,"FrameCount");l.vertex=glGetAttribLocation(program,"VertexCoord");l.texcoord=glGetAttribLocation(program,"TexCoord");
 l.warp_x=glGetUniformLocation(program,"WarpX");l.warp_y=glGetUniformLocation(program,"WarpY");l.vignette=glGetUniformLocation(program,"Vignette");l.corner=glGetUniformLocation(program,"Corner");l.gamma=glGetUniformLocation(program,"Gamma");l.sharpness=glGetUniformLocation(program,"Sharpness");l.phosphor=glGetUniformLocation(program,"Phosphor");l.compensation=glGetUniformLocation(program,"Compensation");l.flicker=glGetUniformLocation(program,"Flicker");l.time=glGetUniformLocation(program,"Time");l.virtual_lines=glGetUniformLocation(program,"VirtualLines");l.cross_strength=glGetUniformLocation(program,"CrossStrength");l.cross_frequency=glGetUniformLocation(program,"CrossFrequency");l.cross_softness=glGetUniformLocation(program,"CrossSoftness");return l;
}
static void retro_release(PsoGles *g);
static void copy_string(char *out,size_t size,const GLubyte *value){if(!out||!size)return;if(!value){out[0]=0;return;}snprintf(out,size,"%s",(const char *)value);}
bool pso_gles_diagnostics(PsoGles *g,PsoGlesDiagnostics *out){
 if(!g||!out||SDL_GL_MakeCurrent(g->window,g->ctx))return false;
 memset(out,0,sizeof *out);
 copy_string(out->vendor,sizeof out->vendor,glGetString(GL_VENDOR));copy_string(out->renderer,sizeof out->renderer,glGetString(GL_RENDERER));copy_string(out->version,sizeof out->version,glGetString(GL_VERSION));copy_string(out->glsl_version,sizeof out->glsl_version,glGetString(GL_SHADING_LANGUAGE_VERSION));
 GLint high_range[2]={0},high_precision=0;glGetShaderPrecisionFormat(GL_FRAGMENT_SHADER,GL_HIGH_FLOAT,high_range,&high_precision);out->fragment_high_precision=high_precision>0||high_range[0]!=0||high_range[1]!=0;
 glGetIntegerv(GL_MAX_TEXTURE_SIZE,&out->maximum_texture_size);glGetIntegerv(GL_MAX_TEXTURE_IMAGE_UNITS,&out->texture_units);out->shader_compiled=g->shader&&g->copy;out->shader_rendered=g->rendered;out->multipass_rendered=g->fx_final&&!g->fx_failed;
 GLuint fbo=0,texture=0;GLint previous_fbo=0,previous_texture=0,active_texture=0;glGetIntegerv(GL_FRAMEBUFFER_BINDING,&previous_fbo);glGetIntegerv(GL_ACTIVE_TEXTURE,&active_texture);glActiveTexture(GL_TEXTURE0);glGetIntegerv(GL_TEXTURE_BINDING_2D,&previous_texture);glGenFramebuffers(1,&fbo);glGenTextures(1,&texture);if(fbo&&texture){glBindTexture(GL_TEXTURE_2D,texture);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);glBindFramebuffer(GL_FRAMEBUFFER,fbo);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,texture,0);out->framebuffer_complete=glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;}glBindFramebuffer(GL_FRAMEBUFFER,(GLuint)previous_fbo);if(texture)glDeleteTextures(1,&texture);if(fbo)glDeleteFramebuffers(1,&fbo);glBindTexture(GL_TEXTURE_2D,(GLuint)previous_texture);glActiveTexture((GLenum)active_texture);return glGetError()==GL_NO_ERROR;
}
static const char *copy_src =
"#if defined(VERTEX)\nattribute vec4 VertexCoord; attribute vec4 TexCoord; varying mediump vec2 vTexCoord; void main(){gl_Position=VertexCoord;vTexCoord=TexCoord.xy;}\n"
"#else\nprecision mediump float; uniform sampler2D Texture; varying mediump vec2 vTexCoord; void main(){gl_FragColor=texture2D(Texture,vTexCoord);}\n#endif\n";
/* Deliberately separate from the frozen CRT shaders: alpha from the original
 * UI layer controls the final blend over the host scene. */
static const char *overlay_src =
"#if defined(VERTEX)\nattribute vec4 VertexCoord; attribute vec4 TexCoord; varying mediump vec2 vTexCoord; void main(){gl_Position=VertexCoord;vTexCoord=TexCoord.xy;}\n"
"#else\nprecision mediump float; uniform sampler2D Color; uniform sampler2D Alpha; varying mediump vec2 vTexCoord; void main(){vec3 color=texture2D(Color,vTexCoord).rgb;float alpha=texture2D(Alpha,vTexCoord).a;gl_FragColor=vec4(color,alpha);}\n#endif\n";
/* The projected lattice is CPU-cached by PsoCyber, then rasterised in one
 * GLES draw.  A host-supplied local PSO atlas may use the adjacent glyph
 * program; neither asset is bundled or replaced by this renderer. */
static const char *cyber_src =
"#if defined(VERTEX)\nattribute vec2 Position; attribute vec4 Color; uniform vec2 ScreenSize; varying lowp vec4 vColor; void main(){vec2 p=Position/ScreenSize*2.0-1.0;gl_Position=vec4(p.x,-p.y,0.0,1.0);vColor=Color;}\n"
"#else\nprecision mediump float; varying lowp vec4 vColor; void main(){gl_FragColor=vColor;}\n#endif\n";
static const char *glyph_src =
"#if defined(VERTEX)\nattribute vec2 Position; attribute vec4 Color; attribute vec2 UV; uniform vec2 ScreenSize; varying lowp vec4 vColor; varying mediump vec2 vUV; void main(){vec2 p=Position/ScreenSize*2.0-1.0;gl_Position=vec4(p.x,-p.y,0.0,1.0);vColor=Color;vUV=UV;}\n"
"#else\nprecision mediump float; uniform sampler2D Atlas; varying lowp vec4 vColor; varying mediump vec2 vUV; void main(){float a=texture2D(Atlas,vUV).a;gl_FragColor=vec4(vColor.rgb,vColor.a*a);}\n#endif\n";
static char *read_source(const char *path){
 FILE *f=fopen(path,"rb"); if(!f)return NULL;
 if(fseek(f,0,SEEK_END)){fclose(f);return NULL;} long n=ftell(f);
 if(n<=0||n>1048576||fseek(f,0,SEEK_SET)){fclose(f);return NULL;}
 char *s=malloc((size_t)n+1); if(!s){fclose(f);return NULL;}
 if(fread(s,1,(size_t)n,f)!=(size_t)n){free(s);fclose(f);return NULL;} fclose(f);s[n]=0;return s;
}
static GLuint stage(const char *src, GLenum type){
 size_t n=strlen(src);char *s=malloc(n+128);if(!s)return 0;
 size_t used=(size_t)sprintf(s,"#version 100\n#define %s 1\n#define PARAMETER_UNIFORM 1\n",type==GL_VERTEX_SHADER?"VERTEX":"FRAGMENT");
 for(const char *p=src;*p;){const char *e=strchr(p,'\n');size_t len=e?(size_t)(e-p):strlen(p);
 const char *q=p;while(q<p+len&&(*q==' '||*q=='\t'))q++;
 if(strncmp(q,"#version",8)&&strncmp(q,"#pragma",7)){memcpy(s+used,p,len);used+=len;s[used++]='\n';}p=e?e+1:p+len;}
 s[used]=0;GLuint sh=glCreateShader(type);if(!sh){free(s);return 0;}const GLchar *ss=s;glShaderSource(sh,1,&ss,NULL);glCompileShader(sh);free(s);
 GLint ok=0;glGetShaderiv(sh,GL_COMPILE_STATUS,&ok);if(!ok){char log[2048]={0};glGetShaderInfoLog(sh,sizeof log,NULL,log);fprintf(stderr,"GLSL compile: %s\n",log);glDeleteShader(sh);return 0;}return sh;
}
static GLuint program(const char *src){GLuint v=stage(src,GL_VERTEX_SHADER),f=stage(src,GL_FRAGMENT_SHADER),p=0;if(v&&f){p=glCreateProgram();glAttachShader(p,v);glAttachShader(p,f);glLinkProgram(p);GLint ok=0;glGetProgramiv(p,GL_LINK_STATUS,&ok);if(!ok){char log[2048]={0};glGetProgramInfoLog(p,sizeof log,NULL,log);fprintf(stderr,"GLSL link: %s\n",log);glDeleteProgram(p);p=0;}}if(v)glDeleteShader(v);if(f)glDeleteShader(f);return p;}
static void view(PsoGles *g,int *x,int *y,int *w,int *h){int dw,dh;SDL_GL_GetDrawableSize(g->window,&dw,&dh);*w=dw;*h=(int)((double)dw*g->h/g->w);if(*h>dh){*h=dh;*w=(int)((double)dh*g->w/g->h);}if(g->native_frame_width>0.f){double f=1.0+2.0*(g->native_frame_width+4.0/1080.0);*w=(int)(*w/f);*h=(int)(*h/f);}*x=(dw-*w)/2;*y=(dh-*h)/2;}
void pso_gles_destroy(PsoGles *g){if(!g)return;if(g->ctx){SDL_GL_MakeCurrent(g->window,g->ctx);if(g->fx_fbo||g->fx_final||g->fx_blur||g->fx_history)retro_release(g);if(g->native_contour_program)glDeleteProgram(g->native_contour_program);if(g->shader)glDeleteProgram(g->shader);if(g->tuned)glDeleteProgram(g->tuned);if(g->copy)glDeleteProgram(g->copy);if(g->overlay)glDeleteProgram(g->overlay);if(g->cyber)glDeleteProgram(g->cyber);if(g->glyph)glDeleteProgram(g->glyph);if(g->overlay_fbo)glDeleteFramebuffers(1,&g->overlay_fbo);if(g->overlay_tex)glDeleteTextures(1,&g->overlay_tex);if(g->cyber_fbo)glDeleteFramebuffers(1,&g->cyber_fbo);if(g->cyber_tex)glDeleteTextures(1,&g->cyber_tex);if(g->glyph_tex)glDeleteTextures(1,&g->glyph_tex);if(g->tex)glDeleteTextures(1,&g->tex);if(g->vbo)glDeleteBuffers(1,&g->vbo);if(g->flip_vbo)glDeleteBuffers(1,&g->flip_vbo);if(g->cyber_vbo)glDeleteBuffers(1,&g->cyber_vbo);if(g->glyph_vbo)glDeleteBuffers(1,&g->glyph_vbo);SDL_GL_DeleteContext(g->ctx);}free(g);}
PsoGles *pso_gles_create(SDL_Window *window,const char *path,int w,int h){
 PsoGles *g=calloc(1,sizeof *g);if(!g)return NULL;g->window=window;g->w=w;g->h=h;g->contour_smoothing=2.f;g->ctx=SDL_GL_CreateContext(window);if(!g->ctx){fprintf(stderr,"GLES context: %s\n",SDL_GetError());goto fail;}
 char *src=read_source(path);if(!src){fprintf(stderr,"Cannot read shader: %s\n",path);goto fail;}g->shader=program(src);free(src);g->copy=program(copy_src);g->overlay=program(overlay_src);g->cyber=program(cyber_src);g->glyph=program(glyph_src);if(!g->shader||!g->copy||!g->overlay||!g->cyber||!g->glyph)goto fail;
 g->shader_locations=locations(g->shader);g->copy_locations=locations(g->copy);g->overlay_locations=locations(g->overlay);g->overlay_color=glGetUniformLocation(g->overlay,"Color");g->overlay_alpha=glGetUniformLocation(g->overlay,"Alpha");
 if(g->shader_locations.mvp<0||g->shader_locations.scan<0||g->shader_locations.mask<0){fprintf(stderr,"Dogway shader missing required uniforms\n");goto fail;}
 if(g->overlay_locations.vertex<0||g->overlay_locations.texcoord<0||g->overlay_color<0||g->overlay_alpha<0){fprintf(stderr,"Overlay shader missing required interface\n");goto fail;}
 g->cyber_position=glGetAttribLocation(g->cyber,"Position");g->cyber_color=glGetAttribLocation(g->cyber,"Color");g->cyber_size=glGetUniformLocation(g->cyber,"ScreenSize");
 if(g->cyber_position<0||g->cyber_color<0||g->cyber_size<0)goto fail;
 g->glyph_position=glGetAttribLocation(g->glyph,"Position");g->glyph_color=glGetAttribLocation(g->glyph,"Color");g->glyph_uv=glGetAttribLocation(g->glyph,"UV");g->glyph_size=glGetUniformLocation(g->glyph,"ScreenSize");g->glyph_atlas=glGetUniformLocation(g->glyph,"Atlas");
 if(g->glyph_position<0||g->glyph_color<0||g->glyph_uv<0||g->glyph_size<0||g->glyph_atlas<0)goto fail;
 fprintf(stderr,"[CRT] Compiled and linked: %s\n",path);
 static const GLfloat verts[]={-1,1,0,0,-1,-1,0,1,1,1,1,0,1,-1,1,1};
 glGenBuffers(1,&g->vbo);glBindBuffer(GL_ARRAY_BUFFER,g->vbo);glBufferData(GL_ARRAY_BUFFER,sizeof verts,verts,GL_STATIC_DRAW);
 static const GLfloat flipped_verts[]={-1,1,0,1,-1,-1,0,0,1,1,1,1,1,-1,1,0};
 glGenBuffers(1,&g->flip_vbo);glBindBuffer(GL_ARRAY_BUFFER,g->flip_vbo);glBufferData(GL_ARRAY_BUFFER,sizeof flipped_verts,flipped_verts,GL_STATIC_DRAW);
 glGenTextures(1,&g->tex);glBindTexture(GL_TEXTURE_2D,g->tex);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);if(glGetError()!=GL_NO_ERROR)goto fail;
 glGenBuffers(1,&g->cyber_vbo);if(!g->cyber_vbo)goto fail;
 glGenBuffers(1,&g->glyph_vbo);if(!g->glyph_vbo)goto fail;
 SDL_GL_SetSwapInterval(1);fprintf(stderr,"GLES CRT active: %s\n",(const char*)glGetString(GL_VERSION));return g;
 fail:pso_gles_destroy(g);return NULL;
}
static void loc_f1(GLint location,float v){if(location>=0)glUniform1f(location,v);}
static void loc_f2(GLint location,float x,float y){if(location>=0)glUniform2f(location,x,y);}
/* Retro FX owns several optional programs; retain its name-based helpers until
 * those program interfaces are consolidated. The main presenter is cached. */
static void f1(GLuint p,const char *n,float v){glUniform1f(glGetUniformLocation(p,n),v);}
static void f2(GLuint p,const char *n,float x,float y){glUniform2f(glGetUniformLocation(p,n),x,y);}
#include "retro_fx.inc.c"
#include "native_contour_glsl.h"
static float bounded(float v,float lo,float hi,float fallback){
 return !isfinite(v)?fallback:v<lo?lo:v>hi?hi:v;
}
static PsoGlesTuning normalized(PsoGlesTuning q){
 q.warp_x=bounded(q.warp_x,0,.08f,.0276f);q.warp_y=bounded(q.warp_y,0,.10f,.0414f);
 q.vignette=bounded(q.vignette,0,1,1);q.corner=bounded(q.corner,0,.02f,.0001f);
 q.gamma=bounded(q.gamma,.5f,2,1);q.sharpness=bounded(q.sharpness,0,1,1);
 q.phosphor=bounded(q.phosphor,0,1,0);q.compensation=bounded(q.compensation,0,1,1);
 q.flicker=bounded(q.flicker,0,.03f,0);q.virtual_lines=bounded(q.virtual_lines,120,540,270);
 q.cross_strength=bounded(q.cross_strength,0,1,1);q.cross_frequency=bounded(q.cross_frequency,.25f,2,1);
 q.cross_softness=bounded(q.cross_softness,0,1,0);return q;
}
static bool native_contour_final(PsoGles *g,int x,int y,int w,int h,const PsoGlesTuning *tuning){
 if(!g->native_contour_program){
  g->native_contour_program=program(pso_native_contour_glsl);
  if(!g->native_contour_program){fprintf(stderr,"[0981c] Native contour shader failed\n");return false;}
  fprintf(stderr,"[0981c] Native CRT contour shader ready (final pass)\n");
 }
 GLuint p=g->native_contour_program;
 PsoGlesTuning q={.warp_x=.0276f,.warp_y=.0414f,.corner=.0001f};if(tuning)q=normalized(*tuning);
 /* Draw over the reserved outer area as well as the content viewport. */
 int dw,dh;SDL_GL_GetDrawableSize(g->window,&dw,&dh);
 glBindFramebuffer(GL_FRAMEBUFFER,0);glViewport(0,0,dw,dh);
 glDisable(GL_DEPTH_TEST);glDisable(GL_SCISSOR_TEST);glUseProgram(p);
 f2(p,"Size",(float)w,(float)h);f2(p,"Origin",(float)x,(float)y);f2(p,"WarpAmount",q.warp_x,q.warp_y);f1(p,"Corner",q.corner);
 f1(p,"FrameWidth",g->native_frame_width*h);f1(p,"SmoothWidth",g->contour_smoothing);
 GLint vertex=glGetAttribLocation(p,"VertexCoord");
 if(vertex<0)return false;
 glBindBuffer(GL_ARRAY_BUFFER,g->vbo);glEnableVertexAttribArray(vertex);
 glVertexAttribPointer(vertex,2,GL_FLOAT,GL_FALSE,4*sizeof(GLfloat),0);
 glEnable(GL_BLEND);glBlendEquation(GL_FUNC_ADD);
 if(g->desktop_alpha){
  /* Destination RGB and alpha are both multiplied by geometric coverage. */
  f1(p,"MaskPass",1.f);glBlendFunc(GL_ZERO,GL_SRC_ALPHA);glDrawArrays(GL_TRIANGLE_STRIP,0,4);
 }
 /* Premultiplied Silver rim over the completed scene. */
 f1(p,"MaskPass",0.f);glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA);glDrawArrays(GL_TRIANGLE_STRIP,0,4);
 glDisableVertexAttribArray(vertex);glDisable(GL_BLEND);
 return glGetError()==GL_NO_ERROR;
}
static void measure_desktop_alpha(PsoGles *g,int x,int y,int w,int h){
 if(w<=0||h<=0||w>16384||h>16384)return;
 size_t count=(size_t)w*(size_t)h; if(count>SIZE_MAX/4)return;
 unsigned char *pixels=malloc(count*4);if(!pixels)return;
 glReadPixels(x,y,w,h,GL_RGBA,GL_UNSIGNED_BYTE,pixels);
 if(glGetError()==GL_NO_ERROR){
  PsoGlesAlphaStats stats={.min_alpha=255};
  for(size_t i=0;i<count;i++){const unsigned char *p=pixels+4*i;unsigned a=p[3];
   if(a<stats.min_alpha)stats.min_alpha=a;
   if(a>stats.max_alpha)stats.max_alpha=a;
   if(a==0)stats.transparent++;else if(a==255)stats.opaque++;else stats.partial++;
   if(p[0]>a+1||p[1]>a+1||p[2]>a+1)stats.invalid_rgb++;
  }
  g->alpha_stats=stats;g->alpha_measured=true;GLint bits=0;glGetIntegerv(GL_ALPHA_BITS,&bits);
  fprintf(stderr,"[Desktop alpha] GL_ALPHA_BITS=%d alpha=%u..%u transparent=%zu partial=%zu opaque=%zu invalid_rgb=%zu\n",bits,stats.min_alpha,stats.max_alpha,stats.transparent,stats.partial,stats.opaque,stats.invalid_rgb);
  if(!stats.transparent&&!stats.partial)fprintf(stderr,"[Desktop alpha] GPU output is opaque; inspect EGL surface/visual\n");
 }
 free(pixels);
}
bool pso_gles_alpha_stats(PsoGles *g,PsoGlesAlphaStats *out){if(!g||!out||!g->alpha_measured)return false;*out=g->alpha_stats;return true;}
static bool present_texture(PsoGles *g,GLuint texture,GLuint p,const PsoGlesLocations *l,float scan,float mask,const PsoGlesTuning *tuning,bool flip_y){
 if(!g||!texture||SDL_GL_MakeCurrent(g->window,g->ctx))return false;
 int x,y,w,h;view(g,&x,&y,&w,&h);if(w<=0||h<=0)return true;
 glBindFramebuffer(GL_FRAMEBUFFER,0);glDisable(GL_BLEND);glDisable(GL_DEPTH_TEST);glDisable(GL_SCISSOR_TEST);glClearColor(0,0,0,g->desktop_alpha?0:1);glClear(GL_COLOR_BUFFER_BIT);glViewport(x,y,w,h);
 glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,texture);
 glUseProgram(p);if(l->texture>=0)glUniform1i(l->texture,0);
 loc_f1(glGetUniformLocation(p,"DesktopAlpha"),g->desktop_alpha?1.f:0.f);
 loc_f1(glGetUniformLocation(p,"NativeFrameWidth"),0.f); /* 0981c: frame is composed after Retro FX */
 loc_f1(glGetUniformLocation(p,"ContourSmoothing"),g->contour_smoothing);
 loc_f2(l->output_size,w,h);loc_f2(l->texture_size,g->w,g->h);loc_f2(l->input_size,g->w,g->h);loc_f1(l->scan,scan);loc_f1(l->mask,mask);
 /* The original/copy path passes NULL and executes no additional GL calls. */
 if(tuning){
  PsoGlesTuning q=normalized(*tuning);
  loc_f1(l->warp_x,q.warp_x);loc_f1(l->warp_y,q.warp_y);loc_f1(l->vignette,q.vignette);loc_f1(l->corner,q.corner);
  loc_f1(l->gamma,q.gamma);loc_f1(l->sharpness,q.sharpness);loc_f1(l->phosphor,q.phosphor);
  loc_f1(l->compensation,q.compensation);loc_f1(l->flicker,q.flicker);loc_f1(l->time,SDL_GetTicks()/1000.f);
  loc_f1(l->virtual_lines,q.virtual_lines);loc_f1(l->cross_strength,q.cross_strength);
  loc_f1(l->cross_frequency,q.cross_frequency);loc_f1(l->cross_softness,q.cross_softness);
 }
 static const GLfloat identity[]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};if(l->mvp>=0)glUniformMatrix4fv(l->mvp,1,GL_FALSE,identity);if(l->frame_direction>=0)glUniform1i(l->frame_direction,1);if(l->frame_count>=0)glUniform1i(l->frame_count,SDL_GetTicks()/16);
 glBindBuffer(GL_ARRAY_BUFFER,flip_y?g->flip_vbo:g->vbo);GLint a=l->vertex,b=l->texcoord;if(a<0||b<0)return false;glEnableVertexAttribArray(a);glEnableVertexAttribArray(b);glVertexAttribPointer(a,2,GL_FLOAT,GL_FALSE,4*sizeof(GLfloat),0);glVertexAttribPointer(b,2,GL_FLOAT,GL_FALSE,4*sizeof(GLfloat),(void*)(2*sizeof(GLfloat)));glDrawArrays(GL_TRIANGLE_STRIP,0,4);glDisableVertexAttribArray(a);glDisableVertexAttribArray(b);GLenum err=glGetError();if(err!=GL_NO_ERROR){fprintf(stderr,"[CRT] draw GL error 0x%x\n",(unsigned)err);return false;}if(tuning){if(!retro_process(g,x,y,w,h))return false;}else{g->fx_history_valid=false;g->fx_next_jitter=0;}g->rendered=true;
 if(g->native_frame_width>0.f&&p!=g->copy&&!native_contour_final(g,x,y,w,h,tuning))return false;
 if(g->desktop_alpha!=g->previous_alpha){g->alpha_measured=false;g->previous_alpha=g->desktop_alpha;g->fx_history_valid=false;}
 if(g->desktop_alpha&&!g->alpha_measured)measure_desktop_alpha(g,x,y,w,h);
 SDL_GL_SwapWindow(g->window);return true;
}
static bool present_program(PsoGles *g,SDL_Surface *s,GLuint p,const PsoGlesLocations *l,float scan,float mask,const PsoGlesTuning *tuning){
 if(!g||!s||s->w!=g->w||s->h!=g->h||s->pitch!=g->w*4||s->format->format!=SDL_PIXELFORMAT_RGBA32)return false;
 if(SDL_GL_MakeCurrent(g->window,g->ctx))return false;
 glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,g->tex);glPixelStorei(GL_UNPACK_ALIGNMENT,4);
 if(SDL_MUSTLOCK(s)&&SDL_LockSurface(s))return false;
 glTexSubImage2D(GL_TEXTURE_2D,0,0,0,g->w,g->h,GL_RGBA,GL_UNSIGNED_BYTE,s->pixels);
 if(SDL_MUSTLOCK(s))SDL_UnlockSurface(s);
 return glGetError()==GL_NO_ERROR&&present_texture(g,g->tex,p,l,scan,mask,tuning,false);
}
void pso_gles_native_frame(PsoGles *g,float width){if(g)g->native_frame_width=isfinite(width)?fmaxf(0.f,fminf(.05f,width)):0.f;}
void pso_gles_contour_smoothing(PsoGles *g,float pixels){if(g)g->contour_smoothing=isfinite(pixels)?fmaxf(0.f,fminf(5.f,pixels)):2.f;}
bool pso_gles_present_alpha(PsoGles *g,SDL_Surface *s){if(!g)return false;g->desktop_alpha=true;bool ok=present_program(g,s,g->copy,&g->copy_locations,0,0,NULL);g->desktop_alpha=false;return ok;}
bool pso_gles_present_alpha_fx(PsoGles *g,SDL_Surface *s,bool enabled,float scan,float mask,const PsoGlesTuning *tuning){
 if(!g)return false;
 GLuint program_id=enabled?(tuning?g->tuned:g->shader):g->copy;
 if(!program_id)return false;
 if(enabled&&glGetUniformLocation(program_id,"DesktopAlpha")<0){fprintf(stderr,"[Desktop alpha] Alpha-aware CRT asset required\n");return false;}
 g->desktop_alpha=true;
 bool ok=enabled?(tuning?pso_gles_present_tuned(g,s,scan,mask,tuning):pso_gles_present(g,s,true,scan,mask)):pso_gles_present(g,s,false,scan,mask);
 g->desktop_alpha=false;return ok;
}
static bool upload_overlay(PsoGles *g,SDL_Surface *s){
 glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,g->tex);glPixelStorei(GL_UNPACK_ALIGNMENT,4);
 if(SDL_MUSTLOCK(s)&&SDL_LockSurface(s))return false;
 glTexSubImage2D(GL_TEXTURE_2D,0,0,0,g->w,g->h,GL_RGBA,GL_UNSIGNED_BYTE,s->pixels);
 if(SDL_MUSTLOCK(s))SDL_UnlockSurface(s);
 return glGetError()==GL_NO_ERROR;
}
typedef struct { GLfloat x,y,r,g,b,a; } CyberVertex;
static float cyber_grid_alpha(float x,float y,int intensity){
 float a=(x-960.f)/960.f,b=(y-540.f)/540.f,d=hypotf(a,b*.78f);
 float t=(d-.28f)/.72f;if(t<0)t=0;if(t>1)t=1;t=t*t*(3.f-2.f*t);
 return intensity*.01f*(1.f-.90f*t);
}
static bool cyber_upload(PsoGles *g,const PsoCyberGrid *grid){
 if(!g||!grid||!grid->horizontal||!grid->vertical)return false;
 if(g->cyber_revision==grid->revision)return true;
 size_t capacity=(size_t)(grid->horizontal_rows*((grid->horizontal_points+3)/5)+
     grid->vertical_columns*((grid->vertical_points+3)/5))*2;
 CyberVertex *vertices=malloc(capacity*sizeof *vertices);if(!vertices)return false;
 size_t n=0;const SDL_Point *sets[2]={grid->horizontal,grid->vertical};
 int lines[2]={grid->horizontal_rows,grid->vertical_columns};
 int points[2]={grid->horizontal_points,grid->vertical_points};
 for(int set=0;set<2;set++)for(int line=0;line<lines[set];line++){
  const SDL_Point *p=sets[set]+(size_t)line*points[set];
  for(int i=0;i<points[set]-1;i+=5){int end=i+5;if(end>=points[set])end=points[set]-1;
   if(abs(p[i].x)>5000||abs(p[i].y)>5000||abs(p[end].x)>5000||abs(p[end].y)>5000)continue;
   float alpha=cyber_grid_alpha((p[i].x+p[end].x)*.5f,(p[i].y+p[end].y)*.5f,grid->intensity);
   if(alpha<=0)continue;
   CyberVertex v={0,0,grid->color.r/255.f,grid->color.g/255.f,grid->color.b/255.f,alpha};
   v.x=p[i].x;v.y=p[i].y;vertices[n++]=v;v.x=p[end].x;v.y=p[end].y;vertices[n++]=v;
  }
 }
 glBindBuffer(GL_ARRAY_BUFFER,g->cyber_vbo);glBufferData(GL_ARRAY_BUFFER,n*sizeof *vertices,vertices,GL_STATIC_DRAW);free(vertices);
 if(glGetError()!=GL_NO_ERROR)return false;
 g->cyber_vertices=(int)n;g->cyber_revision=grid->revision;return true;
}
static bool ensure_cyber_target(PsoGles *g){
 if(g->cyber_fbo&&g->cyber_tex)return true;
 glGenTextures(1,&g->cyber_tex);glGenFramebuffers(1,&g->cyber_fbo);if(!g->cyber_tex||!g->cyber_fbo)return false;
 glBindTexture(GL_TEXTURE_2D,g->cyber_tex);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,g->w,g->h,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
 glBindFramebuffer(GL_FRAMEBUFFER,g->cyber_fbo);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,g->cyber_tex,0);
 return glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;
}
bool pso_gles_cyber_begin_layers(PsoGles *g,const PsoCyberGrid *grid,SDL_Color background,bool draw_grid){
 if(!g)return false;
 g->cyber_active=false;
 if((draw_grid&&!grid)||SDL_GL_MakeCurrent(g->window,g->ctx))return false;
 if(!ensure_cyber_target(g)||(draw_grid&&!cyber_upload(g,grid)))return false;
 glBindFramebuffer(GL_FRAMEBUFFER,g->cyber_fbo);glViewport(0,0,g->w,g->h);glDisable(GL_BLEND);glDisable(GL_DEPTH_TEST);glDisable(GL_SCISSOR_TEST);
 float alpha=background.a/255.f;
 glClearColor(background.r/255.f*alpha,background.g/255.f*alpha,background.b/255.f*alpha,alpha);glClear(GL_COLOR_BUFFER_BIT);
 glBlendEquation(GL_FUNC_ADD);
 if(draw_grid&&g->cyber_vertices){
  glUseProgram(g->cyber);glUniform2f(g->cyber_size,(float)grid->logical_width,(float)grid->logical_height);glBindBuffer(GL_ARRAY_BUFFER,g->cyber_vbo);
  glEnableVertexAttribArray(g->cyber_position);glEnableVertexAttribArray(g->cyber_color);
  glVertexAttribPointer(g->cyber_position,2,GL_FLOAT,GL_FALSE,sizeof(CyberVertex),0);
  glVertexAttribPointer(g->cyber_color,4,GL_FLOAT,GL_FALSE,sizeof(CyberVertex),(void *)(2*sizeof(GLfloat)));
  glEnable(GL_BLEND);glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);glDrawArrays(GL_LINES,0,g->cyber_vertices);
  glDisableVertexAttribArray(g->cyber_position);glDisableVertexAttribArray(g->cyber_color);
 }
 g->cyber_active=glGetError()==GL_NO_ERROR;return g->cyber_active;
}
bool pso_gles_cyber_begin(PsoGles *g,const PsoCyberGrid *grid,SDL_Color background){background.a=255;return pso_gles_cyber_begin_layers(g,grid,background,true);}
typedef struct { GLfloat x,y,r,g,b,a,u,v; } GlyphVertex;
bool pso_gles_cyber_glyphs(PsoGles *g,const PsoCyberGlyphBatch *batch){
 if(!g||!g->cyber_active||!batch||!batch->atlas||!batch->vertices||!batch->indices||batch->index_count<=0||batch->logical_width<=0||batch->logical_height<=0)return false;
 SDL_Surface *atlas=(SDL_Surface *)batch->atlas;
 if(atlas->format->format!=SDL_PIXELFORMAT_RGBA32||atlas->pitch!=atlas->w*4)return false;
 if(SDL_GL_MakeCurrent(g->window,g->ctx))return false;
 if(!g->glyph_tex||g->glyph_revision!=batch->atlas_revision||g->glyph_w!=atlas->w||g->glyph_h!=atlas->h){
  if(!g->glyph_tex)glGenTextures(1,&g->glyph_tex);
  if(!g->glyph_tex)return false;
  glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,g->glyph_tex);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
  if(SDL_MUSTLOCK(atlas)&&SDL_LockSurface(atlas))return false;
  glPixelStorei(GL_UNPACK_ALIGNMENT,4);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,atlas->w,atlas->h,0,GL_RGBA,GL_UNSIGNED_BYTE,atlas->pixels);
  if(SDL_MUSTLOCK(atlas))SDL_UnlockSurface(atlas);
  if(glGetError()!=GL_NO_ERROR)return false;
  g->glyph_revision=batch->atlas_revision;g->glyph_w=atlas->w;g->glyph_h=atlas->h;
 }
 size_t count=(size_t)batch->index_count;GlyphVertex *vertices=malloc(count*sizeof *vertices);if(!vertices)return false;
 for(size_t i=0;i<count;i++){int index=batch->indices[i];if(index<0||index>=batch->vertex_count){free(vertices);return false;}const SDL_Vertex *in=&batch->vertices[index];vertices[i]=(GlyphVertex){in->position.x,in->position.y,in->color.r/255.f,in->color.g/255.f,in->color.b/255.f,in->color.a/255.f,in->tex_coord.x,in->tex_coord.y};}
 glBindFramebuffer(GL_FRAMEBUFFER,g->cyber_fbo);glViewport(0,0,g->w,g->h);glUseProgram(g->glyph);glUniform2f(g->glyph_size,(float)batch->logical_width,(float)batch->logical_height);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,g->glyph_tex);glUniform1i(g->glyph_atlas,0);glBindBuffer(GL_ARRAY_BUFFER,g->glyph_vbo);glBufferData(GL_ARRAY_BUFFER,count*sizeof *vertices,vertices,GL_STREAM_DRAW);free(vertices);
 glEnable(GL_BLEND);glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);glEnableVertexAttribArray(g->glyph_position);glEnableVertexAttribArray(g->glyph_color);glEnableVertexAttribArray(g->glyph_uv);glVertexAttribPointer(g->glyph_position,2,GL_FLOAT,GL_FALSE,sizeof(GlyphVertex),0);glVertexAttribPointer(g->glyph_color,4,GL_FLOAT,GL_FALSE,sizeof(GlyphVertex),(void *)(2*sizeof(GLfloat)));glVertexAttribPointer(g->glyph_uv,2,GL_FLOAT,GL_FALSE,sizeof(GlyphVertex),(void *)(6*sizeof(GLfloat)));glDrawArrays(GL_TRIANGLES,0,(GLsizei)count);glDisableVertexAttribArray(g->glyph_position);glDisableVertexAttribArray(g->glyph_color);glDisableVertexAttribArray(g->glyph_uv);
 return glGetError()==GL_NO_ERROR;
}
static bool copy_to_cyber(PsoGles *g){
 const PsoGlesLocations *l=&g->copy_locations;
 glBindFramebuffer(GL_FRAMEBUFFER,g->cyber_fbo);glViewport(0,0,g->w,g->h);glUseProgram(g->copy);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,g->tex);glUniform1i(l->texture,0);
 glEnable(GL_BLEND);
 /* The RGBA software surface is already premultiplied in desktop-alpha mode. */
 if(g->desktop_alpha)glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA);else glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
 glBindBuffer(GL_ARRAY_BUFFER,g->vbo);glEnableVertexAttribArray(l->vertex);glEnableVertexAttribArray(l->texcoord);glVertexAttribPointer(l->vertex,2,GL_FLOAT,GL_FALSE,4*sizeof(GLfloat),0);glVertexAttribPointer(l->texcoord,2,GL_FLOAT,GL_FALSE,4*sizeof(GLfloat),(void *)(2*sizeof(GLfloat)));glDrawArrays(GL_TRIANGLE_STRIP,0,4);glDisableVertexAttribArray(l->vertex);glDisableVertexAttribArray(l->texcoord);return glGetError()==GL_NO_ERROR;
}
bool pso_gles_cyber_present(PsoGles *g,SDL_Surface *overlay,bool enabled,float scan,float mask,const PsoGlesTuning *tuning){
 if(!g||!g->cyber_active||!overlay||overlay->w!=g->w||overlay->h!=g->h||overlay->pitch!=g->w*4||overlay->format->format!=SDL_PIXELFORMAT_RGBA32)return false;
 if(SDL_GL_MakeCurrent(g->window,g->ctx)||!upload_overlay(g,overlay)||!copy_to_cyber(g))return false;
 g->cyber_active=false;
 if(tuning)return g->tuned&&present_texture(g,g->cyber_tex,g->tuned,&g->tuned_locations,bounded(scan,0,15,7),bounded(mask,0,1,0),tuning,true);
 return present_texture(g,g->cyber_tex,enabled?g->shader:g->copy,enabled?&g->shader_locations:&g->copy_locations,scan,mask,NULL,true);
}
bool pso_gles_cyber_present_alpha(PsoGles *g,SDL_Surface *overlay,bool enabled,float scan,float mask,const PsoGlesTuning *tuning){
 if(!g||SDL_GL_MakeCurrent(g->window,g->ctx))return false;
 GLuint p=enabled?(tuning?g->tuned:g->shader):g->copy;
 if(!p||(enabled&&glGetUniformLocation(p,"DesktopAlpha")<0))return false;
 g->desktop_alpha=true;
 bool ok=pso_gles_cyber_present(g,overlay,enabled,scan,mask,enabled?tuning:NULL);
 g->desktop_alpha=false;return ok;
}
static bool ensure_overlay_target(PsoGles *g){
 if(g->overlay_fbo&&g->overlay_tex)return true;
 glGenTextures(1,&g->overlay_tex);glGenFramebuffers(1,&g->overlay_fbo);
 if(!g->overlay_tex||!g->overlay_fbo)return false;
 glBindTexture(GL_TEXTURE_2D,g->overlay_tex);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,g->w,g->h,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
 glBindFramebuffer(GL_FRAMEBUFFER,g->overlay_fbo);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,g->overlay_tex,0);
 return glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;
}
static bool draw_crt_layer(PsoGles *g,float scan,float mask){
 static const GLfloat identity[]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
 const PsoGlesLocations *l=&g->shader_locations;
 glUseProgram(g->shader);glUniform1i(l->texture,0);loc_f2(l->output_size,g->w,g->h);loc_f2(l->texture_size,g->w,g->h);loc_f2(l->input_size,g->w,g->h);loc_f1(l->scan,scan);loc_f1(l->mask,mask);glUniformMatrix4fv(l->mvp,1,GL_FALSE,identity);if(l->frame_direction>=0)glUniform1i(l->frame_direction,1);if(l->frame_count>=0)glUniform1i(l->frame_count,SDL_GetTicks()/16);
 glBindBuffer(GL_ARRAY_BUFFER,g->vbo);glEnableVertexAttribArray(l->vertex);glEnableVertexAttribArray(l->texcoord);glVertexAttribPointer(l->vertex,2,GL_FLOAT,GL_FALSE,4*sizeof(GLfloat),0);glVertexAttribPointer(l->texcoord,2,GL_FLOAT,GL_FALSE,4*sizeof(GLfloat),(void *)(2*sizeof(GLfloat)));glDrawArrays(GL_TRIANGLE_STRIP,0,4);glDisableVertexAttribArray(l->vertex);glDisableVertexAttribArray(l->texcoord);
 return glGetError()==GL_NO_ERROR;
}
typedef struct { GLint enabled,size,stride,type,normalized,buffer; void *pointer; } PsoGlesAttribState;
static void save_attribute(GLint index,PsoGlesAttribState *state){
 memset(state,0,sizeof *state);if(index<0)return;
 glGetVertexAttribiv((GLuint)index,GL_VERTEX_ATTRIB_ARRAY_ENABLED,&state->enabled);glGetVertexAttribiv((GLuint)index,GL_VERTEX_ATTRIB_ARRAY_SIZE,&state->size);glGetVertexAttribiv((GLuint)index,GL_VERTEX_ATTRIB_ARRAY_STRIDE,&state->stride);glGetVertexAttribiv((GLuint)index,GL_VERTEX_ATTRIB_ARRAY_TYPE,&state->type);glGetVertexAttribiv((GLuint)index,GL_VERTEX_ATTRIB_ARRAY_NORMALIZED,&state->normalized);glGetVertexAttribiv((GLuint)index,GL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING,&state->buffer);glGetVertexAttribPointerv((GLuint)index,GL_VERTEX_ATTRIB_ARRAY_POINTER,&state->pointer);
}
static void restore_attribute(GLint index,const PsoGlesAttribState *state){
 if(index<0)return;
 glBindBuffer(GL_ARRAY_BUFFER,(GLuint)state->buffer);glVertexAttribPointer((GLuint)index,state->size,(GLenum)state->type,(GLboolean)state->normalized,state->stride,state->pointer);if(state->enabled)glEnableVertexAttribArray((GLuint)index);else glDisableVertexAttribArray((GLuint)index);
}
bool pso_gles_composite_overlay(PsoGles *g,SDL_Surface *s,bool enabled,float scan,float mask){
 if(!g||!s||s->w!=g->w||s->h!=g->h||s->pitch!=g->w*4||s->format->format!=SDL_PIXELFORMAT_RGBA32)return false;
 if(SDL_GL_MakeCurrent(g->window,g->ctx))return false;
 GLint framebuffer=0,viewport[4],program_id=0,array_buffer=0,active_texture=0,texture0=0,texture1=0,unpack=0;
 GLint blend_src_rgb=0,blend_dst_rgb=0,blend_src_alpha=0,blend_dst_alpha=0,blend_eq_rgb=0,blend_eq_alpha=0;
 GLboolean blend=glIsEnabled(GL_BLEND),depth=glIsEnabled(GL_DEPTH_TEST),scissor=glIsEnabled(GL_SCISSOR_TEST);
 PsoGlesAttribState vertex_state,texcoord_state;
 glGetIntegerv(GL_FRAMEBUFFER_BINDING,&framebuffer);glGetIntegerv(GL_VIEWPORT,viewport);glGetIntegerv(GL_CURRENT_PROGRAM,&program_id);glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&array_buffer);glGetIntegerv(GL_ACTIVE_TEXTURE,&active_texture);glGetIntegerv(GL_UNPACK_ALIGNMENT,&unpack);glGetIntegerv(GL_BLEND_SRC_RGB,&blend_src_rgb);glGetIntegerv(GL_BLEND_DST_RGB,&blend_dst_rgb);glGetIntegerv(GL_BLEND_SRC_ALPHA,&blend_src_alpha);glGetIntegerv(GL_BLEND_DST_ALPHA,&blend_dst_alpha);glGetIntegerv(GL_BLEND_EQUATION_RGB,&blend_eq_rgb);glGetIntegerv(GL_BLEND_EQUATION_ALPHA,&blend_eq_alpha);
 glActiveTexture(GL_TEXTURE0);glGetIntegerv(GL_TEXTURE_BINDING_2D,&texture0);glActiveTexture(GL_TEXTURE1);glGetIntegerv(GL_TEXTURE_BINDING_2D,&texture1);
 save_attribute(g->overlay_locations.vertex,&vertex_state);save_attribute(g->overlay_locations.texcoord,&texcoord_state);
 bool ok=upload_overlay(g,s);GLuint color=g->tex;
 if(ok&&enabled){
  ok=ensure_overlay_target(g);if(ok){glBindFramebuffer(GL_FRAMEBUFFER,g->overlay_fbo);glViewport(0,0,g->w,g->h);glDisable(GL_BLEND);glDisable(GL_DEPTH_TEST);glDisable(GL_SCISSOR_TEST);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,g->tex);ok=draw_crt_layer(g,scan,mask);color=g->overlay_tex;}
 }
 if(ok){
  const PsoGlesLocations *l=&g->overlay_locations;glBindFramebuffer(GL_FRAMEBUFFER,(GLuint)framebuffer);glViewport(viewport[0],viewport[1],viewport[2],viewport[3]);glUseProgram(g->overlay);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,color);glUniform1i(g->overlay_color,0);glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,g->tex);glUniform1i(g->overlay_alpha,1);glDisable(GL_DEPTH_TEST);glDisable(GL_SCISSOR_TEST);glEnable(GL_BLEND);glBlendEquationSeparate(GL_FUNC_ADD,GL_FUNC_ADD);glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);glBindBuffer(GL_ARRAY_BUFFER,g->vbo);glEnableVertexAttribArray(l->vertex);glEnableVertexAttribArray(l->texcoord);glVertexAttribPointer(l->vertex,2,GL_FLOAT,GL_FALSE,4*sizeof(GLfloat),0);glVertexAttribPointer(l->texcoord,2,GL_FLOAT,GL_FALSE,4*sizeof(GLfloat),(void *)(2*sizeof(GLfloat)));glDrawArrays(GL_TRIANGLE_STRIP,0,4);glDisableVertexAttribArray(l->vertex);glDisableVertexAttribArray(l->texcoord);ok=glGetError()==GL_NO_ERROR;
 }
 glBindFramebuffer(GL_FRAMEBUFFER,(GLuint)framebuffer);glViewport(viewport[0],viewport[1],viewport[2],viewport[3]);glUseProgram((GLuint)program_id);restore_attribute(g->overlay_locations.vertex,&vertex_state);restore_attribute(g->overlay_locations.texcoord,&texcoord_state);glBindBuffer(GL_ARRAY_BUFFER,(GLuint)array_buffer);glPixelStorei(GL_UNPACK_ALIGNMENT,unpack);glBlendEquationSeparate((GLenum)blend_eq_rgb,(GLenum)blend_eq_alpha);glBlendFuncSeparate((GLenum)blend_src_rgb,(GLenum)blend_dst_rgb,(GLenum)blend_src_alpha,(GLenum)blend_dst_alpha);if(blend)glEnable(GL_BLEND);else glDisable(GL_BLEND);if(depth)glEnable(GL_DEPTH_TEST);else glDisable(GL_DEPTH_TEST);if(scissor)glEnable(GL_SCISSOR_TEST);else glDisable(GL_SCISSOR_TEST);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,(GLuint)texture0);glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,(GLuint)texture1);glActiveTexture((GLenum)active_texture);
 if(ok)g->rendered=true;
 return ok;
}
void pso_gles_pointer(PsoGles *g,int x,int y,bool enabled,int *lx,int *ly){int dw,dh,ww,wh,vx,vy,vw,vh;SDL_GetWindowSize(g->window,&ww,&wh);SDL_GL_GetDrawableSize(g->window,&dw,&dh);view(g,&vx,&vy,&vw,&vh);if(!ww||!wh||!vw||!vh){*lx=*ly=-1;return;}float u=(x*(float)dw/ww-vx)/vw,v=(y*(float)dh/wh-(dh-vy-vh))/vh;if(enabled){float a=2*u-1,b=2*v-1;u=(a*(1+b*b*.0276f)+1)*.5f;v=(b*(1+a*a*.0414f)+1)*.5f;}*lx=(int)(u*g->w);*ly=(int)(v*g->h);}

bool pso_gles_present(PsoGles *g,SDL_Surface *s,bool enabled,float scan,float mask){
 return g&&present_program(g,s,enabled?g->shader:g->copy,enabled?&g->shader_locations:&g->copy_locations,scan,mask,NULL);
}
bool pso_gles_load_tuned(PsoGles *g,const char *path){
 if(!g||!path)return false;
 if(g->tuned)return true;
 if(SDL_GL_MakeCurrent(g->window,g->ctx))return false;
 char *src=read_source(path);
 if(!src){fprintf(stderr,"[CRT] Cannot read optional shader: %s\n",path);return false;}
 GLuint p=program(src);free(src);if(!p)return false;
 PsoGlesLocations l=locations(p);
 GLint required[]={l.texture,l.texture_size,l.input_size,l.output_size,l.mvp,l.scan,l.mask,l.warp_x,l.warp_y,l.vignette,l.corner,l.gamma,l.sharpness,l.phosphor,l.compensation,l.flicker,l.time,l.virtual_lines,l.cross_strength,l.cross_frequency,l.cross_softness,l.vertex,l.texcoord};
 for(size_t i=0;i<sizeof required/sizeof required[0];++i)if(required[i]<0){fprintf(stderr,"[CRT] Optional shader missing required interface\n");glDeleteProgram(p);return false;}
 g->tuned_locations=l;
 g->tuned=p;fprintf(stderr,"[CRT] Optional tuned profile compiled: %s\n",path);return true;
}
bool pso_gles_present_tuned(PsoGles *g,SDL_Surface *s,float scan,float mask,const PsoGlesTuning *tuning){
 return g&&g->tuned&&tuning&&present_program(g,s,g->tuned,&g->tuned_locations,bounded(scan,0,15,7),bounded(mask,0,1,0),tuning);
}
void pso_gles_pointer_tuned(PsoGles *g,int x,int y,const PsoGlesTuning *tuning,int *lx,int *ly){
 if(!lx||!ly)return;
 if(!g||!tuning){*lx=*ly=-1;return;}
 int dw,dh,ww,wh,vx,vy,vw,vh;
 SDL_GetWindowSize(g->window,&ww,&wh);SDL_GL_GetDrawableSize(g->window,&dw,&dh);view(g,&vx,&vy,&vw,&vh);
 if(!ww||!wh||!vw||!vh){*lx=*ly=-1;return;}
 PsoGlesTuning q=normalized(*tuning);
 float u=(x*(float)dw/ww-vx)/vw,v=(y*(float)dh/wh-(dh-vy-vh))/vh;
 float a=2*u-1,b=2*v-1;
 u=(a*(1+b*b*q.warp_x)+1)*.5f;v=(b*(1+a*a*q.warp_y)+1)*.5f;
 if(u<0||u>=1||v<0||v>=1){*lx=*ly=-1;return;}
 *lx=(int)(u*g->w);*ly=(int)(v*g->h);
}
