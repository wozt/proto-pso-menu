#include "internal.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

static unsigned char fold_ascii(unsigned char c){return c>='A'&&c<='Z'?(unsigned char)(c-'A'+'a'):c;}
static bool contains_folded(const char *text,const char *query){
    if(!text||!query)return false;
    if(!*query)return true;
    for(;*text;++text){const unsigned char *a=(const unsigned char *)text,*b=(const unsigned char *)query;
        while(*a&&*b&&fold_ascii(*a)==fold_ascii(*b)){++a;++b;}
        if(!*b)return true;
    }return false;
}
int pso_filter_indices(const char *const *items,int count,const char *query,int *indices,int capacity){
    if(!items||!query||!indices||count<1||capacity<1)return 0;
    int n=0;for(int i=0;i<count&&n<capacity;i++)if(contains_folded(items[i],query))indices[n++]=i;return n;
}
void pso_filtered_list_init(PsoFilteredList *s){
    if(!s)return;memset(s,0,sizeof *s);s->highlighted=-1;
    s->initialized=pso_text_buffer_init(&s->buffer,s->query,sizeof s->query,0);
    pso_text_entry_init(&s->entry,false);
}
bool pso_filtered_list_event(PsoFilteredList *s,const SDL_Event *event){
    return s&&s->initialized&&!s->keyboard.active&&pso_text_entry_event(&s->entry,&s->buffer,event,NULL,NULL);
}
bool pso_filtered_list(Pso *p,SDL_Rect r,const char *const *items,int count,PsoFilteredList *s,int *selected){
    if(!p||!s||!s->initialized||!selected||count<0||count>PSO_FILTER_CAPACITY||(!items&&count)||r.w<200||r.h<220)return false;
    int rh=TTF_FontHeight(p->font)+12;if(rh<40)rh=40;
    if(r.h<rh+150)return false;
    if(s->keyboard.active){int result=pso_virtual_keyboard_session(p,r,&s->keyboard);if(result)s->entry.active=false;return false;}
    pso_search_entry(p,(SDL_Rect){r.x,r.y,r.w,rh},&s->entry,&s->buffer);
    if(pso_text_entry_take_virtual_request(&s->entry))pso_virtual_keyboard_session_begin(p,&s->keyboard,&s->buffer,PSO_KEYBOARD_QWERTY,NULL,NULL);
    int indices[PSO_FILTER_CAPACITY];const char *labels[PSO_FILTER_CAPACITY];
    int n=pso_filter_indices(items,count,s->query,indices,PSO_FILTER_CAPACITY);
    char info[64];snprintf(info,sizeof info,"%d / %d results",n,count);
    pso_text_ellipsis(p,(SDL_Rect){r.x+8,r.y+rh+4,r.w-16,rh},info,PSO_TEXT_LEFT);
    SDL_Rect list={r.x,r.y+2*rh+8,r.w,r.h-2*rh-8};
    if(list.h<96)return false;
    if(!n){
        s->list=(PsoList){0};
        /* Keep a disabled slot so later widgets keep their focus indices. */
        const char *empty[]={"No matching results"};bool enabled=p->enabled;
        pso_widget_enabled(p,false);pso_list(p,list,empty,1,1,&s->list);pso_widget_enabled(p,enabled);
        return false;
    }
    int wanted=s->highlighted>=0?s->highlighted:*selected,found=-1;
    for(int i=0;i<n;i++){labels[i]=items[indices[i]];if(indices[i]==wanted)found=i;}
    s->list.selected=found>=0?found:0;
    int visible=(list.h-56)/rh;if(visible<1)visible=1;if(visible>n)visible=n;
    bool activated=pso_list(p,list,labels,n,visible,&s->list);
    s->highlighted=indices[s->list.selected];
    if(activated){*selected=s->highlighted;return true;}return false;
}
void pso_search_combo_init(PsoSearchCombo *s){if(s){memset(s,0,sizeof *s);pso_filtered_list_init(&s->filter);}}
bool pso_search_combo_button(Pso *p,SDL_Rect r,const char *label,const char *const *items,int count,PsoSearchCombo *s,int selected){
    if(!p||!s||!s->filter.initialized||r.w<240||r.h<28)return false;
    int id;bool focus=pso_row(p,r,"",&id);
    int half=r.w/2;
    pso_text_ellipsis(p,(SDL_Rect){r.x+28,r.y,half-32,r.h},label?label:"",PSO_TEXT_LEFT);
    pso_text_ellipsis(p,(SDL_Rect){r.x+half,r.y,r.w-half-38,r.h},items&&selected>=0&&selected<count&&items[selected]?items[selected]:"Select...",PSO_TEXT_LEFT);
    pso_text_aligned(p,(SDL_Rect){r.x+r.w-36,r.y,32,r.h},"+",PSO_TEXT_CENTER);
    if(!s->open&&focus&&p->open<0&&pso_has(p,PSO_OK)){
        p->actions&=~(1u<<PSO_OK);pso_filtered_list_init(&s->filter);s->filter.highlighted=selected;s->filter.entry.active=true;s->open=true;return true;
    }return false;
}
int pso_search_combo_popup(Pso *p,SDL_Rect r,const char *const *items,int count,PsoSearchCombo *s,int *selected){
    if(!p||!s||!s->open||!selected||r.w<300||r.h<360)return 0;
    pso_panel_light(p,r,"SELECT ITEM");
    if(pso_filtered_list(p,(SDL_Rect){r.x+24,r.y+84,r.w-48,r.h-158},items,count,&s->filter,selected)){
        s->open=false;s->filter.entry.active=false;return 1;
    }
    if(pso_button(p,(SDL_Rect){r.x+24,r.y+r.h-60,r.w-48,48},"Cancel")||pso_back(p)){
        p->actions&=~(1u<<PSO_BACK);s->open=false;s->filter.entry.active=false;return -1;
    }return 0;
}
