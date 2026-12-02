#include "internal.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

static uint32_t utf8_next(const char **text)
{
    const unsigned char *s=(const unsigned char *)*text;
    uint32_t value=*s++;
    if(value<0x80){*text=(const char *)s;return value;}
    int extra=value>=0xf0?3:value>=0xe0?2:value>=0xc0?1:0;
    if(!extra){*text=(const char *)s;return value;}
    value&=(1u<<(6-extra))-1;
    for(int i=0;i<extra;i++){
        if((s[i]&0xc0)!=0x80){*text=(const char *)s;return *(s-1);}
        value=(value<<6)|(s[i]&0x3f);
    }
    *text=(const char *)(s+extra);return value;
}
/* Keep matching allocation-free while covering the Latin letters used by the
 * UI and common French/European list labels. */
static uint32_t fold_latin(uint32_t c)
{
    if(c>='A'&&c<='Z')return c-'A'+'a';
    switch(c){
    case 0x00c0:case 0x00c1:case 0x00c2:case 0x00c3:case 0x00c4:case 0x00c5:
    case 0x00e0:case 0x00e1:case 0x00e2:case 0x00e3:case 0x00e4:case 0x00e5:return 'a';
    case 0x00c7:case 0x00e7:return 'c';
    case 0x00c8:case 0x00c9:case 0x00ca:case 0x00cb:case 0x00e8:case 0x00e9:case 0x00ea:case 0x00eb:return 'e';
    case 0x00cc:case 0x00cd:case 0x00ce:case 0x00cf:case 0x00ec:case 0x00ed:case 0x00ee:case 0x00ef:return 'i';
    case 0x00d1:case 0x00f1:return 'n';
    case 0x00d2:case 0x00d3:case 0x00d4:case 0x00d5:case 0x00d6:case 0x00d8:
    case 0x00f2:case 0x00f3:case 0x00f4:case 0x00f5:case 0x00f6:case 0x00f8:return 'o';
    case 0x00d9:case 0x00da:case 0x00db:case 0x00dc:case 0x00f9:case 0x00fa:case 0x00fb:case 0x00fc:return 'u';
    case 0x00dd:case 0x00fd:case 0x00ff:return 'y';
    default:return c;
    }
}
static bool contains_folded(const char *text,const char *query){
    if(!text||!query)return false;
    if(!*query)return true;
    for(const char *start=text;*start;){const char *a=start,*b=query;
        while(*a&&*b&&fold_latin(utf8_next(&a))==fold_latin(utf8_next(&b))){}
        if(!*b)return true;
        utf8_next(&start);
    }return false;
}
int pso_filter_indices(const char *const *items,int count,const char *query,int *indices,int capacity){
    if(!items||!query||!indices||count<1||capacity<1)return 0;
    int n=0;for(int i=0;i<count&&n<capacity;i++)if(contains_folded(items[i],query))indices[n++]=i;return n;
}
void pso_filtered_list_init(PsoFilteredList *s){
    if(!s)return;
    memset(s,0,sizeof *s);s->highlighted=-1;
    s->initialized=pso_text_buffer_init(&s->buffer,s->query,sizeof s->query,0);
    pso_text_entry_init(&s->entry,false);
}
bool pso_filtered_list_event(PsoFilteredList *s,const SDL_Event *event){
    return s&&s->initialized&&!s->keyboard.active&&pso_text_entry_event(&s->entry,&s->buffer,event,NULL,NULL);
}
static bool filtered_list_impl(Pso *p,SDL_Rect r,const char *const *items,SDL_Texture *const *images,int count,PsoFilteredList *s,int *selected){
    if(!p||!s||!s->initialized||!selected||count<0||count>PSO_FILTER_CAPACITY||(!items&&count)||r.w<200||r.h<220)return false;
    int rh=TTF_FontHeight(p->font)+12;if(rh<40)rh=40;
    if(r.h<rh+150)return false;
    if(s->keyboard.active){int result=pso_virtual_keyboard_session(p,r,&s->keyboard);if(result)s->entry.active=false;return false;}
    pso_search_entry(p,(SDL_Rect){r.x,r.y,r.w,rh},&s->entry,&s->buffer);
    if(pso_text_entry_take_virtual_request(&s->entry))pso_virtual_keyboard_session_begin_entry(p,&s->keyboard,&s->entry,&s->buffer,pso_text_entry_keyboard_layout(&s->entry,NULL),NULL,NULL);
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
    SDL_Texture *filtered_images[PSO_FILTER_CAPACITY];
    if(images)for(int i=0;i<n;i++)filtered_images[i]=images[indices[i]];
    bool activated=images?pso_list_icons(p,list,labels,filtered_images,n,visible,&s->list):pso_list(p,list,labels,n,visible,&s->list);
    s->highlighted=indices[s->list.selected];
    if(activated){*selected=s->highlighted;return true;}return false;
}
bool pso_filtered_list(Pso *p,SDL_Rect r,const char *const *items,int count,PsoFilteredList *s,int *selected){return filtered_list_impl(p,r,items,NULL,count,s,selected);}
bool pso_filtered_icon_list(Pso *p,SDL_Rect r,const char *const *items,SDL_Texture *const *images,int count,PsoFilteredList *s,int *selected){return filtered_list_impl(p,r,items,images,count,s,selected);}
void pso_search_combo_init(PsoSearchCombo *s){if(s){memset(s,0,sizeof *s);pso_filtered_list_init(&s->filter);}}
static bool search_combo_button_impl(Pso *p,SDL_Rect r,const char *label,const char *const *items,SDL_Texture *const *images,int count,PsoSearchCombo *s,int selected){
    if(!p||!s||!s->filter.initialized||r.w<240||r.h<28)return false;
    int id;bool focus=pso_row(p,r,"",&id);
    int half=r.w/2;
    pso_text_ellipsis(p,(SDL_Rect){r.x+28,r.y,half-32,r.h},label?label:"",PSO_TEXT_LEFT);
    int icon=images&&selected>=0&&selected<count&&images[selected]?24:0;
    if(icon)pso_image(p,(SDL_Rect){r.x+half,r.y+(r.h-icon)/2,icon,icon},images[selected]);
    pso_text_ellipsis(p,(SDL_Rect){r.x+half+icon,r.y,r.w-half-38-icon,r.h},items&&selected>=0&&selected<count&&items[selected]?items[selected]:"Select...",PSO_TEXT_LEFT);
    pso_text_aligned(p,(SDL_Rect){r.x+r.w-36,r.y,32,r.h},"+",PSO_TEXT_CENTER);
    if(!s->open&&focus&&p->open<0&&pso_has(p,PSO_OK)){
        p->actions&=~(1u<<PSO_OK);pso_filtered_list_init(&s->filter);s->filter.highlighted=selected;s->filter.entry.active=true;s->images=images;s->open=true;return true;
    }return false;
}
bool pso_search_combo_button(Pso *p,SDL_Rect r,const char *label,const char *const *items,int count,PsoSearchCombo *s,int selected){return search_combo_button_impl(p,r,label,items,NULL,count,s,selected);}
bool pso_search_combo_icon_button(Pso *p,SDL_Rect r,const char *label,const char *const *items,SDL_Texture *const *images,int count,PsoSearchCombo *s,int selected){return search_combo_button_impl(p,r,label,items,images,count,s,selected);}
int pso_search_combo_popup(Pso *p,SDL_Rect r,const char *const *items,int count,PsoSearchCombo *s,int *selected){
    if(!p||!s||!s->open||!selected||r.w<300||r.h<360)return 0;
    pso_panel_light(p,r,"SELECT ITEM");
    if(filtered_list_impl(p,(SDL_Rect){r.x+24,r.y+84,r.w-48,r.h-158},items,s->images,count,&s->filter,selected)){
        s->open=false;s->filter.entry.active=false;return 1;
    }
    if(pso_button(p,(SDL_Rect){r.x+24,r.y+r.h-60,r.w-48,48},"Cancel")||pso_back(p)){
        p->actions&=~(1u<<PSO_BACK);s->open=false;s->filter.entry.active=false;return -1;
    }return 0;
}
