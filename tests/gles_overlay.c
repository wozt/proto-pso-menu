#include <SDL.h>
#include <GLES2/gl2.h>
#include <pso_gles.h>
#include <stdio.h>

static int read_pixel(int x,int y,GLubyte pixel[4]){
    glReadPixels(x,y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
    return glGetError()==GL_NO_ERROR;
}
static int equal(const GLubyte a[4],const GLubyte b[4]){
    for(int i=0;i<4;i++)if(a[i]!=b[i])return 0;
    return 1;
}
static int state_preserved(GLuint fbo){
    GLint bound=0,viewport[4],src=0,dst=0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING,&bound);glGetIntegerv(GL_VIEWPORT,viewport);
    glGetIntegerv(GL_BLEND_SRC_RGB,&src);glGetIntegerv(GL_BLEND_DST_RGB,&dst);
    return bound==(GLint)fbo&&viewport[2]==64&&viewport[3]==64&&
           glIsEnabled(GL_BLEND)&&glIsEnabled(GL_DEPTH_TEST)&&glIsEnabled(GL_SCISSOR_TEST)&&
           src==GL_ONE&&dst==GL_ONE_MINUS_SRC_ALPHA;
}
int main(int argc,char **argv){
    if(argc!=2||SDL_Init(SDL_INIT_VIDEO)!=0)return 1;
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,0);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER,1);
    SDL_Window *window=SDL_CreateWindow("overlay",0,0,64,64,SDL_WINDOW_HIDDEN|SDL_WINDOW_OPENGL);
    PsoGles *gles=window?pso_gles_create(window,argv[1],64,64):NULL;
    SDL_Surface *ui=SDL_CreateRGBSurfaceWithFormat(0,64,64,32,SDL_PIXELFORMAT_RGBA32);
    GLuint texture=0,fbo=0;int result=1;
    if(!gles||!ui)goto done;
    glGenTextures(1,&texture);glBindTexture(GL_TEXTURE_2D,texture);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,64,64,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
    glGenFramebuffers(1,&fbo);glBindFramebuffer(GL_FRAMEBUFFER,fbo);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,texture,0);
    if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)goto done;
    SDL_FillRect(ui,NULL,SDL_MapRGBA(ui->format,0,0,0,0));
    SDL_Rect center={16,16,32,32};SDL_FillRect(ui,&center,SDL_MapRGBA(ui->format,240,20,10,128));
    glViewport(0,0,64,64);glClearColor(10/255.f,20/255.f,30/255.f,40/255.f);glClear(GL_COLOR_BUFFER_BIT);
    glEnable(GL_BLEND);glEnable(GL_DEPTH_TEST);glEnable(GL_SCISSOR_TEST);glScissor(0,0,64,64);glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
    GLubyte outside_before[4],inside_before[4],outside_after[4],inside_after[4];
    if(!read_pixel(4,4,outside_before)||!read_pixel(32,32,inside_before))goto done;
    if(!pso_gles_composite_overlay(gles,ui,false,0,0))goto done;
    if(!state_preserved(fbo))goto done;
    if(!read_pixel(4,4,outside_after)||!read_pixel(32,32,inside_after))goto done;
    if(!equal(outside_before,outside_after)||equal(inside_before,inside_after))goto done;
    int expected_alpha=128+(inside_before[3]*(255-128)+127)/255;
    if(inside_after[3]<expected_alpha-1||inside_after[3]>expected_alpha+1)goto done;
    glClear(GL_COLOR_BUFFER_BIT);if(!read_pixel(4,4,outside_before))goto done;
    if(!pso_gles_composite_overlay(gles,ui,true,7,0))goto done;
    if(!state_preserved(fbo))goto done;
    if(!read_pixel(4,4,outside_after)||!equal(outside_before,outside_after))goto done;
    result=0;
done:
    if(fbo)glDeleteFramebuffers(1,&fbo);
    if(texture)glDeleteTextures(1,&texture);
    SDL_FreeSurface(ui);pso_gles_destroy(gles);if(window)SDL_DestroyWindow(window);SDL_Quit();
    if(result)fprintf(stderr,"GLES overlay pixel preservation test failed\n");
    return result;
}
