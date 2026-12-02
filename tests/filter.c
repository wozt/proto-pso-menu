#include "psomenu.h"
#include <assert.h>
int main(void){
    const char *items[]={"Video","Audio","VIDEO output",NULL,"Network","vid"};int indices[6];
    assert(pso_filter_indices(items,6,"ViD",indices,6)==3);
    assert(indices[0]==0&&indices[1]==2&&indices[2]==5);
    assert(pso_filter_indices(items,6,"",indices,6)==5);
    assert(pso_filter_indices(items,6,"missing",indices,6)==0);
    assert(pso_filter_indices(items,6,"vid",indices,1)==1&&indices[0]==0);
    assert(pso_filter_indices(items,6,"vid",NULL,6)==0);
    const char *utf[]={"Écran","ecran","Café","CAFÉ","garçon","naïve"};
    assert(pso_filter_indices(utf,6,"ecran",indices,6)==2&&indices[0]==0&&indices[1]==1);
    assert(pso_filter_indices(utf,6,"cafe",indices,6)==2&&indices[0]==2&&indices[1]==3);
    assert(pso_filter_indices(utf,6,"garcon",indices,6)==1&&indices[0]==4);
    assert(pso_filter_indices(utf,6,"NAIVE",indices,6)==1&&indices[0]==5);
    assert(SDL_Init(SDL_INIT_VIDEO)==0);
    SDL_Surface *surface=SDL_CreateRGBSurfaceWithFormat(0,800,600,32,SDL_PIXELFORMAT_RGBA32);assert(surface);
    SDL_Renderer *renderer=SDL_CreateSoftwareRenderer(surface);assert(renderer);
    Pso *p=pso_create(renderer,"/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",14);assert(p);pso_crt(p,(PsoCrt){0,0,0});SDL_Texture *icon=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_TARGET,16,16);assert(icon);SDL_Texture *images[]={icon,icon,icon,icon,icon,icon};
    PsoFilteredList state;pso_filtered_list_init(&state);assert(state.initialized);
    assert(pso_text_buffer_set(&state.buffer,"vid",NULL,NULL));int selected=4;
    pso_focus_set(p,1);pso_begin(p,0);assert(!pso_filtered_list(p,(SDL_Rect){20,20,500,360},items,6,&state,&selected));pso_end(p);assert(selected==4&&state.highlighted==0);
    pso_action(p,PSO_RIGHT);pso_begin(p,1);pso_filtered_list(p,(SDL_Rect){20,20,500,360},items,6,&state,&selected);pso_end(p);assert(state.highlighted==2&&selected==4);
    pso_action(p,PSO_OK);pso_begin(p,2);assert(pso_filtered_list(p,(SDL_Rect){20,20,500,360},items,6,&state,&selected));pso_end(p);assert(selected==2);
    assert(pso_text_buffer_set(&state.buffer,"no match",NULL,NULL));pso_begin(p,3);assert(!pso_filtered_list(p,(SDL_Rect){20,20,500,360},items,6,&state,&selected));pso_end(p);assert(selected==2);
    PsoSearchCombo combo;pso_search_combo_init(&combo);pso_focus_set(p,0);pso_action(p,PSO_OK);pso_begin(p,4);assert(pso_search_combo_icon_button(p,(SDL_Rect){20,20,500,48},"Choose",items,images,6,&combo,selected));pso_end(p);assert(combo.open);
    pso_begin(p,5);pso_modal_begin(p,&combo.modal);pso_modal_foreground(p);int result=pso_search_combo_popup(p,(SDL_Rect){20,20,700,520},items,6,&combo,&selected);assert(result==0);pso_modal_end(p,&combo.modal,false);pso_end(p);
    pso_focus_set(p,2);combo.filter.entry.active=false;pso_action(p,PSO_OK);pso_begin(p,6);pso_modal_begin(p,&combo.modal);pso_modal_foreground(p);result=pso_search_combo_popup(p,(SDL_Rect){20,20,700,520},items,6,&combo,&selected);assert(result==-1);pso_modal_end(p,&combo.modal,true);pso_end(p);assert(!combo.open&&selected==2);
    pso_filtered_list_init(&state);pso_focus_set(p,0);pso_action_from(p,PSO_OK,PSO_SOURCE_CONTROLLER);pso_begin(p,7);assert(!pso_filtered_icon_list(p,(SDL_Rect){20,20,500,360},items,images,6,&state,&selected));pso_end(p);assert(state.keyboard.active);pso_virtual_keyboard_session_dispose(&state.keyboard);
    pso_destroy(p);SDL_DestroyTexture(icon);SDL_DestroyRenderer(renderer);SDL_FreeSurface(surface);SDL_Quit();return 0;
}
