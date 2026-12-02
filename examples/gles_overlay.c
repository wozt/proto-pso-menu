#include <SDL.h>
#include <GLES2/gl2.h>
#include <pso_gles.h>
#include <string.h>

/* A host-owned scene: the library only composites the translucent UI layer. */
int main(int argc,char **argv){
    int smoke=argc>1&&!strcmp(argv[1],"--smoke");
    if(SDL_Init(SDL_INIT_VIDEO)!=0)return 1;
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,0);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER,1);
    SDL_Window *window=SDL_CreateWindow("PSO GLES overlay",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,640,360,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
    PsoGles *gles=window?pso_gles_create(window,"shaders/zfast_crt_geo.glsl",640,360):NULL;
    SDL_Surface *ui=gles?SDL_CreateRGBSurfaceWithFormat(0,640,360,32,SDL_PIXELFORMAT_RGBA32):NULL;
    if(!ui){pso_gles_destroy(gles);if(window)SDL_DestroyWindow(window);SDL_Quit();return 1;}
    SDL_FillRect(ui,NULL,SDL_MapRGBA(ui->format,0,0,0,0));
    SDL_Rect panel={72,64,496,232},accent={92,92,456,4};
    SDL_FillRect(ui,&panel,SDL_MapRGBA(ui->format,8,38,60,180));
    SDL_FillRect(ui,&accent,SDL_MapRGBA(ui->format,64,210,255,230));
    int frames=smoke?1:180;
    for(int frame=0;frame<frames;frame++){
        glViewport(0,0,640,360);glClearColor(.025f,.055f,.09f,1);glClear(GL_COLOR_BUFFER_BIT);
        if(!pso_gles_composite_overlay(gles,ui,true,7,0))break;
        SDL_GL_SwapWindow(window);
        SDL_Event event;while(SDL_PollEvent(&event))if(event.type==SDL_QUIT)frame=frames;
    }
    SDL_FreeSurface(ui);pso_gles_destroy(gles);SDL_DestroyWindow(window);SDL_Quit();return 0;
}
