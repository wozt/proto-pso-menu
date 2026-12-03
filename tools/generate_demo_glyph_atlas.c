/* GPL-3.0-only. Generates the repository's original 6x6 demo glyph atlas.
 * It deliberately uses only procedural line strokes: no game art or font is
 * read, embedded or required. Build manually with:
 * cc tools/generate_demo_glyph_atlas.c $(sdl2-config --cflags --libs) -o /tmp/pso-atlas
 * /tmp/pso-atlas assets/pso-glyph-demo-atlas.bmp
 */
#include <SDL.h>
#include <stdio.h>

typedef struct { int x0,y0,x1,y1; } Stroke;
static const Stroke strokes[]={
    {8,5,24,5},{24,5,24,16},{24,16,24,27},{8,27,24,27},
    {8,16,8,27},{8,5,8,16},{8,16,24,16},{8,5,24,27},
    {24,5,8,27},{16,4,16,28},{6,16,26,16},{6,8,26,24}
};
static unsigned mix(unsigned value){value^=value>>16;value*=0x7feb352dU;value^=value>>15;value*=0x846ca68bU;return value^(value>>16);}
static void dot(SDL_Surface *surface,int x,int y){
    SDL_Rect point={x-1,y-1,3,3};
    SDL_FillRect(surface,&point,SDL_MapRGBA(surface->format,255,255,255,255));
}
static void line(SDL_Surface *surface,int x0,int y0,int x1,int y1){
    int dx=abs(x1-x0),sx=x0<x1?1:-1,dy=-abs(y1-y0),sy=y0<y1?1:-1,error=dx+dy;
    for(;;){dot(surface,x0,y0);if(x0==x1&&y0==y1)break;int twice=2*error;if(twice>=dy){error+=dy;x0+=sx;}if(twice<=dx){error+=dx;y0+=sy;}}
}
static void glyph(SDL_Surface *surface,int glyph_index){
    int ox=(glyph_index%6)*32,oy=(glyph_index/6)*32;unsigned mask=mix((unsigned)glyph_index+1U);
    mask|=1U<<(glyph_index%12);mask|=1U<<((glyph_index*5+3)%12);mask|=1U<<((glyph_index*7+1)%12);
    for(int i=0;i<12;i++)if(mask&(1U<<i))line(surface,ox+strokes[i].x0,oy+strokes[i].y0,ox+strokes[i].x1,oy+strokes[i].y1);
    if(glyph_index&1)dot(surface,ox+6+(glyph_index*3)%20,oy+6+(glyph_index*7)%20);
}
int main(int argc,char **argv){
    if(argc!=2){fprintf(stderr,"Usage: %s output.bmp\\n",argv[0]);return 2;}
    if(SDL_Init(0)!=0){fprintf(stderr,"SDL: %s\\n",SDL_GetError());return 1;}
    SDL_Surface *surface=SDL_CreateRGBSurfaceWithFormat(0,192,192,32,SDL_PIXELFORMAT_RGBA32);
    if(!surface){fprintf(stderr,"Surface: %s\\n",SDL_GetError());SDL_Quit();return 1;}
    SDL_FillRect(surface,NULL,SDL_MapRGBA(surface->format,0,0,0,255));
    for(int i=0;i<36;i++)glyph(surface,i);
    int result=SDL_SaveBMP(surface,argv[1])==0?0:1;
    if(result)fprintf(stderr,"Save: %s\\n",SDL_GetError());
    SDL_FreeSurface(surface);SDL_Quit();return result;
}
