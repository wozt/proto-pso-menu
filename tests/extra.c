#define _XOPEN_SOURCE 700
#include "psomenu.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/stat.h>
int main(void){
    const float samples_0937[]={-1,0,0.25f,0.5f,0.75f,1,2};int bins_0937[4];
    assert(pso_histogram_bins(samples_0937,7,0,1,bins_0937,4)==5);
    assert(bins_0937[0]==1&&bins_0937[1]==1&&bins_0937[2]==1&&bins_0937[3]==2);

    SDL_Color color;assert(pso_color_parse_hex("#12345678",&color));assert(color.r==0x12&&color.g==0x34&&color.b==0x56&&color.a==0x78);
    assert(!pso_color_parse_hex("12345g",&color));assert(pso_color_parse_hex("FF0000",&color)&&color.a==255);
    int h,s,v;pso_rgb_to_hsv(color,&h,&s,&v);assert(h==0&&s==100&&v==100);color=pso_hsv_to_rgb(120,100,100,99);assert(color.r==0&&color.g==255&&color.b==0&&color.a==99);
    char path[]="/tmp/pso-file-test-XXXXXX";assert(mkdtemp(path));char file[PSO_PATH_CAPACITY],dir[PSO_PATH_CAPACITY];snprintf(file,sizeof file,"%s/test.txt",path);snprintf(dir,sizeof dir,"%s/folder",path);assert(mkdir(dir,0700)==0);FILE *fp=fopen(file,"w");assert(fp);fclose(fp);PsoFileBrowser *browser=calloc(1,sizeof *browser);assert(browser);assert(pso_file_browser_open(browser,path,false)&&browser->count==3);assert(pso_file_browser_open(browser,path,true)&&browser->count==2);assert(!pso_file_browser_open(browser,file,true));assert(!strcmp(browser->path,path));free(browser);assert(unlink(file)==0);assert(rmdir(dir)==0);assert(rmdir(path)==0);
    assert(SDL_Init(SDL_INIT_VIDEO)==0);SDL_Surface *surface=SDL_CreateRGBSurfaceWithFormat(0,640,480,32,SDL_PIXELFORMAT_RGBA32);assert(surface);SDL_Renderer *renderer=SDL_CreateSoftwareRenderer(surface);assert(renderer);Pso *ui=pso_create(renderer,"/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",14);assert(ui);pso_crt(ui,(PsoCrt){0,0,0});SDL_Texture *icon=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_TARGET,16,16);assert(icon);SDL_Texture *images[]={icon,icon,icon,icon,icon};
    const char *headers[]={"Name","Value"};const char *cells[]={"One","1","Two","2","Three","3"};PsoList table={0};pso_focus_set(ui,0);pso_action(ui,PSO_RIGHT);pso_begin(ui,0);pso_table_icons(ui,(SDL_Rect){8,8,300,120},headers,2,cells,images,3,&table);pso_end(ui);assert(table.selected==1);
    PsoTreeNode nodes[]={{"Root",0,true,false},{"Child",1,false,false},{"Other",0,false,false}};PsoList tree={0};pso_focus_set(ui,0);pso_action(ui,PSO_OK);pso_begin(ui,1);assert(pso_tree_icons(ui,(SDL_Rect){8,8,300,120},nodes,images,3,&tree));pso_end(ui);assert(nodes[0].expanded);
    const char *labels[]={"A","B","C","D","E"};PsoList grid={4,0};pso_focus_set(ui,0);pso_begin(ui,2);pso_icon_grid(ui,(SDL_Rect){8,8,200,100},labels,images,5,2,&grid);pso_end(ui);assert(grid.first==4);PsoList list={0};pso_focus_set(ui,0);pso_begin(ui,2.5);pso_list_icons(ui,(SDL_Rect){8,8,200,120},labels,images,5,2,&list);pso_end(ui);
    PsoToastQueue q={0};pso_toast_push(&q,"hello",2,1);assert(q.count==1);pso_begin(ui,4);pso_toasts(ui,(SDL_Rect){8,8,300,48},&q,4);pso_end(ui);assert(q.count==0);
    char storage[80]="ab\ncd";PsoTextBuffer text;PsoTextArea area;assert(pso_text_buffer_init(&text,storage,sizeof storage,0));pso_text_area_init(&area);pso_focus_set(ui,0);pso_action(ui,PSO_OK);pso_begin(ui,5);assert(pso_text_area(ui,(SDL_Rect){8,8,300,120},&area,&text));pso_end(ui);SDL_Event event={0};event.type=SDL_KEYDOWN;event.key.keysym.sym=SDLK_UP;assert(pso_text_area_event(&area,&text,&event));assert(text.cursor==2);event.key.keysym.sym=SDLK_RETURN;assert(pso_text_area_event(&area,&text,&event));assert(!strcmp(storage,"ab\n\ncd"));
    area.entry.active=false;pso_focus_set(ui,0);pso_action_from(ui,PSO_OK,PSO_SOURCE_CONTROLLER);pso_begin(ui,5.5);assert(!pso_text_area(ui,(SDL_Rect){8,8,300,120},&area,&text));assert(pso_text_entry_take_virtual_request(&area.entry));pso_end(ui);
    float samples[]={0,.25f,.75f,1};pso_begin(ui,6);pso_graph(ui,(SDL_Rect){8,8,300,120},samples,4,0,1,false,color);pso_graph(ui,(SDL_Rect){8,140,300,120},samples,4,0,1,true,color);pso_gauge(ui,(SDL_Rect){330,8,100,100},.5f,color);pso_vu_meter(ui,(SDL_Rect){330,140,160,20},.75f);pso_end(ui);
    PsoModal modal={0};pso_focus_set(ui,1);pso_begin(ui,7);
    pso_button(ui,(SDL_Rect){8,8,120,32},"One");pso_button(ui,(SDL_Rect){8,48,120,32},"Two");pso_end(ui);
    pso_action(ui,PSO_OK);pso_begin(ui,8);pso_modal_begin(ui,&modal);
    assert(!pso_button(ui,(SDL_Rect){8,48,120,32},"Background"));pso_modal_foreground(ui);
    assert(!pso_button(ui,(SDL_Rect){8,100,120,32},"Modal"));pso_modal_end(ui,&modal,false);pso_end(ui);
    pso_action(ui,PSO_OK);pso_begin(ui,9);pso_modal_begin(ui,&modal);
    assert(!pso_button(ui,(SDL_Rect){8,48,120,32},"Background"));pso_modal_foreground(ui);
    assert(pso_button(ui,(SDL_Rect){8,100,120,32},"Modal"));pso_modal_end(ui,&modal,true);pso_end(ui);assert(pso_focus_index(ui)==1);
    PsoModal outer={0},inner={0};pso_focus_set(ui,1);pso_begin(ui,10);pso_modal_begin(ui,&outer);pso_modal_foreground(ui);
    pso_button(ui,(SDL_Rect){8,100,120,32},"Outer");pso_modal_begin(ui,&inner);assert(!pso_button(ui,(SDL_Rect){8,148,120,32},"Blocked outer"));pso_modal_foreground(ui);
    pso_button(ui,(SDL_Rect){8,196,120,32},"Inner");pso_modal_end(ui,&inner,true);assert(!inner.active&&outer.active&&pso_focus_index(ui)==0);pso_modal_end(ui,&outer,true);pso_end(ui);assert(pso_focus_index(ui)==1);
    pso_destroy(ui);SDL_DestroyTexture(icon);SDL_DestroyRenderer(renderer);SDL_FreeSurface(surface);SDL_Quit();return 0;
}
