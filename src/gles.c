#include "pso_gles.h"
#include <GLES2/gl2.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
struct PsoGles { SDL_Window *window; SDL_GLContext ctx; GLuint shader,copy,tex,vbo; int w,h; };
static const char *copy_src =
"#if defined(VERTEX)\nattribute vec4 VertexCoord; attribute vec4 TexCoord; varying mediump vec2 vTexCoord; void main(){gl_Position=VertexCoord;vTexCoord=TexCoord.xy;}\n"
"#else\nprecision mediump float; uniform sampler2D Texture; varying mediump vec2 vTexCoord; void main(){gl_FragColor=texture2D(Texture,vTexCoord);}\n#endif\n";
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
static void view(PsoGles *g,int *x,int *y,int *w,int *h){int dw,dh;SDL_GL_GetDrawableSize(g->window,&dw,&dh);*w=dw;*h=(int)((double)dw*g->h/g->w);if(*h>dh){*h=dh;*w=(int)((double)dh*g->w/g->h);}*x=(dw-*w)/2;*y=(dh-*h)/2;}
void pso_gles_destroy(PsoGles *g){if(!g)return;if(g->ctx){SDL_GL_MakeCurrent(g->window,g->ctx);if(g->shader)glDeleteProgram(g->shader);if(g->copy)glDeleteProgram(g->copy);if(g->tex)glDeleteTextures(1,&g->tex);if(g->vbo)glDeleteBuffers(1,&g->vbo);SDL_GL_DeleteContext(g->ctx);}free(g);}
PsoGles *pso_gles_create(SDL_Window *window,const char *path,int w,int h){
 PsoGles *g=calloc(1,sizeof *g);if(!g)return NULL;g->window=window;g->w=w;g->h=h;g->ctx=SDL_GL_CreateContext(window);if(!g->ctx){fprintf(stderr,"GLES context: %s\n",SDL_GetError());goto fail;}
 char *src=read_source(path);if(!src){fprintf(stderr,"Cannot read shader: %s\n",path);goto fail;}g->shader=program(src);free(src);g->copy=program(copy_src);if(!g->shader||!g->copy)goto fail;
 if(glGetUniformLocation(g->shader,"MVPMatrix")<0||glGetUniformLocation(g->shader,"SCANLINE_WEIGHT")<0||glGetUniformLocation(g->shader,"MASK_DARK")<0){fprintf(stderr,"Dogway shader missing required uniforms\n");goto fail;}
 fprintf(stderr,"[CRT] Compiled and linked: %s\n",path);
 static const GLfloat verts[]={-1,1,0,0,-1,-1,0,1,1,1,1,0,1,-1,1,1};
 glGenBuffers(1,&g->vbo);glBindBuffer(GL_ARRAY_BUFFER,g->vbo);glBufferData(GL_ARRAY_BUFFER,sizeof verts,verts,GL_STATIC_DRAW);
 glGenTextures(1,&g->tex);glBindTexture(GL_TEXTURE_2D,g->tex);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);if(glGetError()!=GL_NO_ERROR)goto fail;
 SDL_GL_SetSwapInterval(1);fprintf(stderr,"GLES CRT active: %s\n",(const char*)glGetString(GL_VERSION));return g;
 fail:pso_gles_destroy(g);return NULL;
}
static void f1(GLuint p,const char *n,float v){glUniform1f(glGetUniformLocation(p,n),v);}
static void f2(GLuint p,const char *n,float x,float y){glUniform2f(glGetUniformLocation(p,n),x,y);}
bool pso_gles_present(PsoGles *g,SDL_Surface *s,bool enabled,float scan,float mask){
 if(!g||!s||s->w!=g->w||s->h!=g->h||s->pitch!=g->w*4||s->format->format!=SDL_PIXELFORMAT_RGBA32)return false;
 if(SDL_GL_MakeCurrent(g->window,g->ctx))return false;
 int x,y,w,h;view(g,&x,&y,&w,&h);if(w<=0||h<=0)return true;
 glDisable(GL_BLEND);glDisable(GL_DEPTH_TEST);glDisable(GL_SCISSOR_TEST);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);glViewport(x,y,w,h);
 glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,g->tex);glPixelStorei(GL_UNPACK_ALIGNMENT,4);
 if(SDL_MUSTLOCK(s)&&SDL_LockSurface(s))return false;glTexSubImage2D(GL_TEXTURE_2D,0,0,0,g->w,g->h,GL_RGBA,GL_UNSIGNED_BYTE,s->pixels);if(SDL_MUSTLOCK(s))SDL_UnlockSurface(s);
 GLuint p=enabled?g->shader:g->copy;glUseProgram(p);glUniform1i(glGetUniformLocation(p,"Texture"),0);
 f2(p,"OutputSize",w,h);f2(p,"TextureSize",g->w,g->h);f2(p,"InputSize",g->w,g->h);f1(p,"SCANLINE_WEIGHT",scan);f1(p,"MASK_DARK",mask);
 static const GLfloat identity[]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};glUniformMatrix4fv(glGetUniformLocation(p,"MVPMatrix"),1,GL_FALSE,identity);glUniform1i(glGetUniformLocation(p,"FrameDirection"),1);glUniform1i(glGetUniformLocation(p,"FrameCount"),SDL_GetTicks()/16);
 glBindBuffer(GL_ARRAY_BUFFER,g->vbo);GLint a=glGetAttribLocation(p,"VertexCoord"),b=glGetAttribLocation(p,"TexCoord");if(a<0||b<0)return false;glEnableVertexAttribArray(a);glEnableVertexAttribArray(b);glVertexAttribPointer(a,2,GL_FLOAT,GL_FALSE,4*sizeof(GLfloat),0);glVertexAttribPointer(b,2,GL_FLOAT,GL_FALSE,4*sizeof(GLfloat),(void*)(2*sizeof(GLfloat)));glDrawArrays(GL_TRIANGLE_STRIP,0,4);glDisableVertexAttribArray(a);glDisableVertexAttribArray(b);GLenum err=glGetError();if(err!=GL_NO_ERROR){fprintf(stderr,"[CRT] draw GL error 0x%x\n",(unsigned)err);return false;}SDL_GL_SwapWindow(g->window);return true;
}
void pso_gles_pointer(PsoGles *g,int x,int y,bool enabled,int *lx,int *ly){int dw,dh,ww,wh,vx,vy,vw,vh;SDL_GetWindowSize(g->window,&ww,&wh);SDL_GL_GetDrawableSize(g->window,&dw,&dh);view(g,&vx,&vy,&vw,&vh);if(!ww||!wh||!vw||!vh){*lx=*ly=-1;return;}float u=(x*(float)dw/ww-vx)/vw,v=(y*(float)dh/wh-(dh-vy-vh))/vh;if(enabled){float a=2*u-1,b=2*v-1;u=(a*(1+b*b*.0276f)+1)*.5f;v=(b*(1+a*a*.0414f)+1)*.5f;}*lx=(int)(u*g->w);*ly=(int)(v*g->h);}
