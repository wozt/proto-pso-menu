/* 0935: bounded text and explicit pointer focus */
#include "internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
static bool hit(Pso *p,SDL_Rect r,int x,int y){return pso_input_contains(p,r,x,y);}
static int wheel(Pso *p,SDL_Rect r){if(p->enabled&&p->open<0&&p->wheel&&hit(p,r,p->wheel_x,p->wheel_y)){int n=p->wheel;p->wheel=0;return n;}return 0;}
void pso_register_focusable(Pso *p,int id){if(p&&id>=0&&id<128)p->focusable[id]=p->enabled;}
bool pso_row(Pso *p,SDL_Rect r,const char *s,int *id){*id=p->count++;pso_register_focusable(p,*id);pso_register_widget(p,*id,r);if(p->enabled&&p->pointer_click&&p->open<0&&hit(p,r,p->pointer_x,p->pointer_y)){pso_focus_widget(p,*id);if(p->pointer_click){p->actions|=1u<<PSO_OK;p->pointer_click=false;}}bool focused=p->enabled&&*id==p->focus;if(focused){pso_fill(p,r,(SDL_Color){34,107,117,65});pso_fill(p,(SDL_Rect){r.x,r.y+r.h-2,r.w,1},p->theme.inner);for(int i=0;i<12;i++)pso_fill(p,(SDL_Rect){r.x+4+i,r.y+r.h/2-(12-i),1,2*(12-i)+1},p->theme.selected);}pso_label(p,r.x+28,r.y+6,s,p->enabled?(focused?p->theme.selected:p->theme.text):(SDL_Color){p->theme.text.r,p->theme.text.g,p->theme.text.b,110});return focused;}
bool pso_button(Pso *p,SDL_Rect r,const char *s){int id;bool ok=pso_row(p,r,s,&id)&&p->open<0&&pso_has(p,PSO_OK);if(ok)p->actions&=~(1u<<PSO_OK);return ok;}
bool pso_toggle(Pso *p,SDL_Rect r,const char *s,bool *v){bool changed=pso_button(p,r,s);if(changed)*v=!*v;pso_text(p,r.x+r.w-130,r.y+6,*v?"ON":"OFF");return changed;}
bool pso_checkbox(Pso *p,SDL_Rect r,const char *s,bool *v){
 if(!p||!v)return false;
 int id;bool focus=pso_row(p,r,s,&id);bool changed=focus&&p->open<0&&pso_has(p,PSO_OK);
 if(changed){*v=!*v;p->actions&=~(1u<<PSO_OK);}
 SDL_Rect box={r.x+r.w-42,r.y+r.h/2-13,26,26};
 pso_fill(p,box,p->theme.track);
 if(*v){pso_fill(p,(SDL_Rect){box.x+5,box.y+5,16,16},p->theme.edge);pso_fill(p,(SDL_Rect){box.x+9,box.y+9,8,8},p->theme.selected);}
 pso_separator(p,(SDL_Rect){box.x,box.y,box.w,2});return changed;
}
bool pso_radio(Pso *p,SDL_Rect r,const char *s,int value,int *selected){
 if(!p||!selected)return false;
 int id;bool focus=pso_row(p,r,s,&id);bool changed=focus&&p->open<0&&pso_has(p,PSO_OK);
 if(changed){*selected=value;p->actions&=~(1u<<PSO_OK);}
 SDL_Rect dot={r.x+r.w-38,r.y+r.h/2-11,22,22};pso_fill(p,dot,p->theme.track);
 if(*selected==value){pso_fill(p,(SDL_Rect){dot.x+4,dot.y+4,14,14},p->theme.edge);pso_fill(p,(SDL_Rect){dot.x+8,dot.y+8,6,6},p->theme.selected);}
 return changed;
}
bool pso_radio_group(Pso *p,SDL_Rect r,const char *const *items,int count,int *selected){
 if(!p||!items||count<=0||r.h<=0)return false;
 bool changed=false;int height=r.h/count;
 if(height<=0)return false;
 for(int i=0;i<count;++i){SDL_Rect item={r.x,r.y+i*height,r.w,i==count-1?r.h-i*height:height};if(pso_radio(p,item,items[i],i,selected))changed=true;}
 return changed;
}
bool pso_collapsible(Pso *p,SDL_Rect r,const char *label,bool *expanded){
 if(!expanded)return false;
 bool changed=pso_button(p,r,label);if(changed)*expanded=!*expanded;pso_text(p,r.x+r.w-42,r.y+6,*expanded?"-":"+");return changed;
}
bool pso_icon_button(Pso *p,SDL_Rect r,const char *icon,const char *tooltip){
 bool clicked=pso_button(p,r,icon);if(tooltip&&p&&p->pointer_hover_valid&&hit(p,r,p->pointer_x,p->pointer_y))pso_tooltip(p,(SDL_Rect){r.x,r.y+r.h+8,r.w>220?r.w:220,54},tooltip);return clicked;
}
void pso_image(Pso *p,SDL_Rect r,SDL_Texture *texture){if(!p||!texture||r.w<=0||r.h<=0)return;r.x+=p->dx;r=pso_ui_rect(p,r);SDL_RenderCopy(p->r,texture,NULL,&r);}
static void text_size(Pso *p,const char *text,int *w,int *h){pso_ui_text_size(p,text,w,h);}
static bool bounded_clip(Pso *p,SDL_Rect r,SDL_Rect *old,SDL_bool *had){
 *had=SDL_RenderIsClipEnabled(p->r);SDL_RenderGetClipRect(p->r,old);
 r.x+=p->dx;r=pso_ui_rect(p,r);if(r.w<=0||r.h<=0)return false;
 if(*had){SDL_Rect intersection;if(!SDL_IntersectRect(old,&r,&intersection))return false;r=intersection;}
 return SDL_RenderSetClipRect(p->r,&r)==0;
}
void pso_text_aligned(Pso *p,SDL_Rect r,const char *text,PsoTextAlign alignment){
 if(!p||!text||r.w<=0||r.h<=0)return;
 SDL_Rect old;SDL_bool had;if(!bounded_clip(p,r,&old,&had))return;
 int w=0;text_size(p,text,&w,NULL);int x=r.x;
 if(alignment==PSO_TEXT_CENTER)x+=(r.w-w)/2;else if(alignment==PSO_TEXT_RIGHT)x+=r.w-w;
 pso_text(p,x,r.y+(r.h-pso_ui_font_height(p))/2,text);
 SDL_RenderSetClipRect(p->r,had?&old:NULL);
}
/* A clipped, single-line marquee; uses the existing UTF-8 texture cache. */
void pso_text_marquee(Pso *p,SDL_Rect r,const char *text,double seconds,float speed){
 if(!p||!text||!*text||r.w<=0||r.h<=0)return;
 int w=0,h=0;text_size(p,text,&w,&h);
 if(w<=r.w||!isfinite(speed)||speed<=0||!isfinite(seconds)||seconds<0){pso_text_aligned(p,r,text,PSO_TEXT_LEFT);return;}
 SDL_Rect old;SDL_bool had;if(!bounded_clip(p,r,&old,&had))return;
 int gap=r.w/5;if(gap<24)gap=24;
 double period=(double)w+gap;
 int offset=(int)fmod(fmod(seconds,period/speed)*speed,period);
 int y=r.y+(r.h-h)/2;
 pso_label(p,r.x-offset,y,text,p->theme.text);
 pso_label(p,r.x-offset+w+gap,y,text,p->theme.text);
 SDL_RenderSetClipRect(p->r,had?&old:NULL);
}

void pso_controls_marquee(Pso *p,SDL_Rect r,const PsoControlHint *items,int count,double seconds,float speed){
 if(!p||!items||count<1||count>64||r.w<=0||r.h<12)return;
 int widths[64],keys[64],total=0;int kh=pso_ui_font_height(p)+8;if(kh>r.h-4)kh=r.h-4;
 for(int i=0;i<count;i++){int kw=0,dw=0;pso_ui_text_size(p,items[i].key?items[i].key:"",&kw,NULL);pso_ui_text_size(p,items[i].description?items[i].description:"",&dw,NULL);keys[i]=items[i].icon?kh:kw+20;widths[i]=keys[i]+12+dw+32;total+=widths[i];}
 SDL_Rect old;SDL_bool had;if(!bounded_clip(p,r,&old,&had))return;
 int period=total+32,offset=0;bool scroll=total>r.w&&isfinite(seconds)&&seconds>=0&&isfinite(speed)&&speed>0;
 if(scroll)offset=(int)fmod(fmod(seconds,period/speed)*speed,period);
 for(int pass=0;pass<(scroll?2:1);pass++){int x=r.x-offset+pass*period;
 for(int i=0;i<count;i++){SDL_Rect key={x,r.y+(r.h-kh)/2,keys[i],kh};
 if(items[i].icon)pso_image_fit(p,key,items[i].icon);else{pso_fill(p,key,p->theme.track);pso_fill(p,(SDL_Rect){key.x,key.y,key.w,1},p->theme.edge);pso_fill(p,(SDL_Rect){key.x,key.y+key.h-1,key.w,1},p->theme.edge);pso_fill(p,(SDL_Rect){key.x,key.y,1,key.h},p->theme.edge);pso_fill(p,(SDL_Rect){key.x+key.w-1,key.y,1,key.h},p->theme.edge);pso_text_aligned(p,key,items[i].key?items[i].key:"",PSO_TEXT_CENTER);}
 if(items[i].description)pso_text_aligned(p,(SDL_Rect){x+keys[i]+12,r.y,widths[i]-keys[i]-44,r.h},items[i].description,PSO_TEXT_LEFT);
 /* The nested text helpers restore the outer clip. */
 x+=widths[i];}}
 SDL_RenderSetClipRect(p->r,had?&old:NULL);
}

void pso_text_ellipsis(Pso *p,SDL_Rect r,const char *text,PsoTextAlign alignment){
 if(!p||!text||r.w<=0)return;
 int width=0;text_size(p,text,&width,NULL);if(width<=r.w){pso_text_aligned(p,r,text,alignment);return;}
 const char *ellipsis="...";int ellipsis_w=0;text_size(p,ellipsis,&ellipsis_w,NULL);if(ellipsis_w>=r.w){pso_text_aligned(p,r,ellipsis,alignment);return;}
 size_t n=strlen(text),cut=0;char *line=malloc(n+4);if(!line)return;
 for(size_t i=0;i<n;){size_t next=i+1;while(next<n&&((unsigned char)text[next]&0xc0)==0x80)++next;memcpy(line,text,next);memcpy(line+next,ellipsis,4);text_size(p,line,&width,NULL);if(width>r.w)break;cut=next;i=next;}
 if(cut){memcpy(line,text,cut);memcpy(line+cut,ellipsis,4);}else memcpy(line,ellipsis,4);pso_text_aligned(p,r,line,alignment);free(line);
}
void pso_text_wrapped(Pso *p,SDL_Rect r,const char *text,int line_height,int max_lines){
 if(!p||!text||r.w<=0||r.h<=0||max_lines==0)return;
 int font_height=pso_ui_font_height(p),skip=pso_ui_font_line_skip(p);
 if(line_height<font_height)line_height=font_height;
 if(line_height<skip)line_height=skip;
 if(line_height<=0||r.h<font_height)return;
 int capacity=1+(r.h-font_height)/line_height;if(max_lines<0||max_lines>capacity)max_lines=capacity;
 SDL_Rect old;SDL_bool had;if(!bounded_clip(p,r,&old,&had))return;
 size_t n=strlen(text),pos=0;char *line=malloc(n+1);
 if(line){for(int row=0;row<max_lines&&pos<n;row++){
  while(pos<n&&(text[pos]==' '||text[pos]=='\t'))++pos;
  if(pos==n)break;
  if(text[pos]=='\n'){++pos;continue;}
  size_t end=pos,best=pos,space=pos;
  while(end<n&&text[end]!='\n'){
   size_t next=end+1;while(next<n&&((unsigned char)text[next]&0xc0)==0x80)++next;
   memcpy(line,text+pos,next-pos);line[next-pos]=0;int width=0;text_size(p,line,&width,NULL);
   if(width>r.w-2)break;
   if(text[end]==' '||text[end]=='\t')space=end;
   best=next;end=next;
  }
  if(best==pos){best=pos+1;while(best<n&&((unsigned char)text[best]&0xc0)==0x80)++best;}
  else if(best<n&&text[best]!='\n'&&text[best]!=' '&&text[best]!='\t'&&space>pos)best=space;
  size_t len=best-pos;memcpy(line,text+pos,len);while(len&&(line[len-1]==' '||line[len-1]=='\t'))--len;line[len]=0;
  pso_text(p,r.x,r.y+row*line_height,line);pos=best;if(pos<n&&text[pos]=='\n')++pos;
 }free(line);}
 SDL_RenderSetClipRect(p->r,had?&old:NULL);
}
void pso_readonly(Pso *p,SDL_Rect r,const char *text){pso_text_ellipsis(p,r,text,PSO_TEXT_LEFT);}
void pso_progress_indeterminate(Pso *p,SDL_Rect r,double seconds,SDL_Color color){
 if(!p||r.w<12||r.h<8)return;
 pso_fill(p,r,p->theme.track);int width=r.w/3;if(width<8)width=8;double phase=seconds==seconds?seconds:0;int travel=r.w-width;int x=r.x+(int)(travel*(.5+.5*sin(phase*3.0)));pso_bar(p,(SDL_Rect){x,r.y,width,r.h},1,color);
}
void pso_status(Pso *p,SDL_Rect r,const char *text,SDL_Color color){if(!p)return;int dot=r.h<16?r.h:r.h/2;if(dot<4)dot=4;pso_fill(p,(SDL_Rect){r.x,r.y+(r.h-dot)/2,dot,dot},color);pso_text_ellipsis(p,(SDL_Rect){r.x+dot+10,r.y,r.w-dot-10,r.h},text,PSO_TEXT_LEFT);}
void pso_scroll_view_init(PsoScrollView *view){if(view){memset(view,0,sizeof *view);pso_scroll_init(&view->scroll,0);}}
bool pso_scroll_view_begin(Pso *p,PsoScrollView *view,SDL_Rect viewport,int content_height,SDL_Rect *content){
 if(!p||!view||view->active||viewport.w<20||viewport.h<20||content_height<0)return false;
 view->viewport=viewport;view->scroll.content_extent=content_height;pso_scroll_viewport(&view->scroll,viewport.h);view->bar=(SDL_Rect){viewport.x+viewport.w-14,viewport.y+8,8,viewport.h-16};
 if(p->enabled&&p->wheel&&hit(p,viewport,p->wheel_x,p->wheel_y)){pso_scroll_by(&view->scroll,-p->wheel*48);p->wheel=0;}
 if(p->enabled&&p->pointer_click&&hit(p,view->bar,p->pointer_x,p->pointer_y)){view->dragging=true;p->pointer_click=false;}
 if(view->dragging){int maximum=pso_scroll_maximum(&view->scroll);int thumb=content_height?view->bar.h*viewport.h/content_height:view->bar.h;if(thumb<12)thumb=12;if(thumb>view->bar.h)thumb=view->bar.h;int range=view->bar.h-thumb;if(maximum&&range){int position=p->pointer_y-view->bar.y-thumb/2;if(position<0)position=0;if(position>range)position=range;view->scroll.offset=(int)((long long)position*maximum/range);}if(!p->pointer_down&&!p->pointer_click)view->dragging=false;}
 if(view->follow_focus&&p->focus_navigated&&!view->dragging&&p->focus>=view->first_widget&&p->focus<view->last_widget&&p->focus<p->previous_count){
  SDL_Rect target=p->previous_rects[p->focus];pso_scroll_reveal(&view->scroll,target.y-viewport.y+view->previous_offset,target.h);
 }
 view->first_widget=p->count;view->previous_offset=view->scroll.offset;
 view->content=pso_scroll_content_rect(viewport,&view->scroll,false);if(content)*content=view->content;
 view->had_clip=SDL_RenderIsClipEnabled(p->r);SDL_RenderGetClipRect(p->r,&view->old_clip);SDL_Rect draw_clip={viewport.x+p->dx,viewport.y,viewport.w,viewport.h};draw_clip=pso_ui_rect(p,draw_clip);if(view->had_clip&&!SDL_IntersectRect(&view->old_clip,&draw_clip,&draw_clip))draw_clip=(SDL_Rect){0,0,0,0};SDL_RenderSetClipRect(p->r,&draw_clip);
 view->had_input_clip=p->input_clip_enabled;view->old_input_clip=p->input_clip;SDL_Rect input_clip=viewport;if(view->had_input_clip&&!SDL_IntersectRect(&view->old_input_clip,&input_clip,&input_clip))input_clip=(SDL_Rect){0,0,0,0};p->input_clip_enabled=true;p->input_clip=input_clip;view->active=true;return true;
}
void pso_scroll_view_end(Pso *p,PsoScrollView *view){
 if(!p||!view||!view->active)return;
 SDL_RenderSetClipRect(p->r,view->had_clip?&view->old_clip:NULL);p->input_clip_enabled=view->had_input_clip;p->input_clip=view->old_input_clip;view->active=false;view->last_widget=p->count;pso_scrollbar(p,view->bar,view->scroll.offset,view->scroll.viewport_extent,view->scroll.content_extent);
}
void pso_text_entry_init(PsoTextEntry *entry,bool password){if(entry)*entry=(PsoTextEntry){.password=password};}
bool pso_text_entry_event(PsoTextEntry *entry,PsoTextBuffer *buffer,const SDL_Event *event,PsoTextValidator validator,void *userdata)
{
    if(!entry||!entry->active||!buffer||!event)return false;
    if(event->type==SDL_TEXTINPUT||event->type==SDL_TEXTEDITING){pso_text_input_event(buffer,&entry->composition,event,validator,userdata);return true;}
    if(event->type!=SDL_KEYDOWN)return false;
    SDL_Keycode key=event->key.keysym.sym;SDL_Keymod mod=event->key.keysym.mod;
    if(entry->password&&(mod&KMOD_CTRL)&&(key==SDLK_c||key==SDLK_x))return true;
    if(key==SDLK_BACKSPACE||key==SDLK_DELETE||key==SDLK_LEFT||key==SDLK_RIGHT||key==SDLK_HOME||key==SDLK_END||((mod&KMOD_CTRL)&&(key==SDLK_a||key==SDLK_c||key==SDLK_x||key==SDLK_v))){pso_text_input_event(buffer,&entry->composition,event,validator,userdata);return true;}
    return false;
}
bool pso_text_entry_take_virtual_request(PsoTextEntry *entry){if(!entry||!entry->virtual_requested)return false;entry->virtual_requested=false;return true;}
PsoKeyboardLayout pso_text_entry_keyboard_layout(const PsoTextEntry *entry,PsoTextValidator validator)
{
    (void)entry;
    return validator==pso_text_validate_number?PSO_KEYBOARD_NUMERIC:PSO_KEYBOARD_QWERTY;
}
static size_t next_character(const char *text,size_t n,size_t i){if(i<n)++i;while(i<n&&((unsigned char)text[i]&0xc0)==0x80)++i;return i;}
static int prefix_width(Pso *p,const char *text,size_t end)
{ char *prefix=malloc(end+1);if(!prefix)return 0;memcpy(prefix,text,end);prefix[end]=0;int width=0;pso_ui_text_size(p,prefix,&width,NULL);free(prefix);return width; }
static int entry_width(Pso *p,const PsoTextEntry *entry,const char *text,size_t end)
{ if(!entry->password)return prefix_width(p,text,end);int n=0,w=0;pso_ui_text_size(p,"*",&w,NULL);for(size_t i=0;i<end;i=next_character(text,end,i))++n;return n*w; }
static char *entry_text(const PsoTextEntry *entry,const PsoTextBuffer *buffer)
{
    if(!entry->password){char *copy=malloc(buffer->length+1);if(copy)memcpy(copy,buffer->data,buffer->length+1);return copy;}
    char *copy=malloc(buffer->length+1);if(!copy)return NULL;size_t used=0;for(size_t i=0;i<buffer->length;i=next_character(buffer->data,buffer->length,i))copy[used++]='*';copy[used]=0;return copy;
}
static size_t offset_at(Pso *p,const PsoTextEntry *entry,const char *data,size_t length,int x){int prev=0;for(size_t i=0;i<length;){size_t next=next_character(data,length,i);int width=entry_width(p,entry,data,next);if(x<(prev+width)/2)return i;prev=width;i=next;}return length;}
static void text_clip(Pso *p,SDL_Rect r,SDL_Rect *old,SDL_bool *had){*had=SDL_RenderIsClipEnabled(p->r);SDL_RenderGetClipRect(p->r,old);r.x+=p->dx;r=pso_ui_rect(p,r);if(*had&&!SDL_IntersectRect(old,&r,&r))r=(SDL_Rect){0,0,0,0};SDL_RenderSetClipRect(p->r,&r);}
static void edit_line(Pso *p,SDL_Rect field,PsoTextEntry *entry,PsoTextBuffer *buffer,int offset,bool cursor){
    char *shown=entry_text(entry,buffer);if(!shown)return;int a=entry_width(p,entry,buffer->data,buffer->anchor),b=entry_width(p,entry,buffer->data,buffer->cursor);
    SDL_Rect old;SDL_bool had;text_clip(p,field,&old,&had);
    if(entry->active&&a!=b)pso_fill(p,(SDL_Rect){field.x+(a<b?a:b)-offset,field.y,abs(a-b),field.h},p->theme.inner);
    int y=field.y+(field.h-pso_ui_font_height(p))/2;
    pso_label(p,field.x-offset,y,shown,p->theme.text);
    if(entry->active&&entry->composition.active&&!entry->password){int w=0;pso_ui_text_size(p,entry->composition.text,&w,NULL);pso_fill(p,(SDL_Rect){field.x+b-offset,field.y,w,field.h},p->theme.track);pso_label(p,field.x+b-offset,y,entry->composition.text,p->theme.edge);pso_fill(p,(SDL_Rect){field.x+b-offset,field.y+field.h-2,w,2},p->theme.edge);}
    if(cursor&&fmod(p->time,1.0)<.65)pso_fill(p,(SDL_Rect){field.x+b-offset,field.y+2,2,field.h-4},p->theme.selected);
    SDL_RenderSetClipRect(p->r,had?&old:NULL);free(shown);
}
bool pso_text_entry(Pso *p,SDL_Rect r,const char *label,PsoTextEntry *entry,PsoTextBuffer *buffer)
{
    if(!p||!entry||!buffer||!buffer->data||r.w<80||r.h<24)return false;
    int id=p->count++;pso_register_focusable(p,id);pso_register_widget(p,id,r);bool focus=p->enabled&&p->focus==id;
    int field_x=r.x+14;if(label&&*label)field_x+=r.w/3;
    SDL_Rect field={field_x,r.y+4,r.x+r.w-field_x-12,r.h-8};
    int caret=entry_width(p,entry,buffer->data,buffer->cursor),offset=entry->active&&caret>=field.w?caret-field.w+4:0;
    bool click=p->enabled&&p->open<0&&p->pointer_click&&hit(p,r,p->pointer_x,p->pointer_y);
    if(click){pso_focus_widget(p,id);focus=true;entry->active=true;p->pointer_click=false;if(hit(p,field,p->pointer_x,p->pointer_y)){buffer->cursor=buffer->anchor=offset_at(p,entry,buffer->data,buffer->length,p->pointer_x-field.x-p->dx+offset);if(p->pointer_down)p->pointer_capture=id;}}
    else if(p->enabled&&p->pointer_down&&p->pointer_capture==id&&focus)buffer->cursor=offset_at(p,entry,buffer->data,buffer->length,p->pointer_x-field.x-p->dx+offset);
    if(entry->active&&!focus){entry->active=false;entry->composition.active=false;}
    if(focus&&p->open<0&&pso_has(p,PSO_OK)){if(pso_action_source(p,PSO_OK)==PSO_SOURCE_CONTROLLER||pso_action_source(p,PSO_OK)==PSO_SOURCE_REMOTE){entry->active=false;entry->virtual_requested=true;}else entry->active=!entry->active;p->actions&=~(1u<<PSO_OK);}
    if(entry->active&&focus&&pso_has(p,PSO_BACK)){entry->active=false;entry->composition.active=false;p->actions&=~(1u<<PSO_BACK);}
    if(entry->active&&focus){pso_reserve_navigation(p,id,PSO_NAV_HORIZONTAL);if(pso_has(p,PSO_LEFT)){pso_text_move(buffer,-1,false);p->actions&=~(1u<<PSO_LEFT);}if(pso_has(p,PSO_RIGHT)){pso_text_move(buffer,1,false);p->actions&=~(1u<<PSO_RIGHT);}}
    caret=entry_width(p,entry,buffer->data,buffer->cursor);offset=entry->active&&caret>=field.w?caret-field.w+4:0;
    pso_fill(p,r,p->theme.track);pso_separator(p,(SDL_Rect){r.x,r.y,r.w,2});pso_separator(p,(SDL_Rect){r.x,r.y+r.h-2,r.w,2});
    if(label&&*label)pso_label(p,r.x+14,r.y+6,label,focus?p->theme.selected:p->theme.text);
    edit_line(p,field,entry,buffer,offset,entry->active&&focus);
    return entry->active&&focus;
}
bool pso_search_entry(Pso *p,SDL_Rect r,PsoTextEntry *entry,PsoTextBuffer *buffer){return pso_text_entry(p,r,"Search",entry,buffer);}
bool pso_numeric_entry(Pso *p,SDL_Rect r,const char *label,PsoTextEntry *entry,PsoTextBuffer *buffer){return pso_text_entry(p,r,label,entry,buffer);}
/* A multiline buffer uses explicit newlines; horizontal overflow is clipped. */
static size_t line_start(const char *data,size_t offset){while(offset&&data[offset-1]!='\n')--offset;return offset;}
static size_t line_end(const char *data,size_t n,size_t offset){while(offset<n&&data[offset]!='\n')++offset;return offset;}
static void move_line(PsoTextBuffer *b,int direction,bool extend){size_t start=line_start(b->data,b->cursor),column=0;for(size_t i=start;i<b->cursor;i=next_character(b->data,b->length,i))++column;size_t target;if(direction<0){if(!start)return;target=line_start(b->data,start-1);}else{target=line_end(b->data,b->length,b->cursor);if(target==b->length)return;++target;}size_t end=line_end(b->data,b->length,target);while(column--&&target<end)target=next_character(b->data,end,target);b->cursor=target;if(!extend)b->anchor=target;}
void pso_text_area_init(PsoTextArea *area){if(area)*area=(PsoTextArea){0};}
bool pso_text_area_event(PsoTextArea *area,PsoTextBuffer *b,const SDL_Event *event){if(!area||!area->entry.active||!b||!event)return false;if(event->type==SDL_KEYDOWN){SDL_Keycode key=event->key.keysym.sym;bool shift=(event->key.keysym.mod&KMOD_SHIFT)!=0;if(key==SDLK_RETURN||key==SDLK_KP_ENTER){pso_text_insert(b,"\n",NULL,NULL);return true;}if(key==SDLK_UP||key==SDLK_DOWN){move_line(b,key==SDLK_UP?-1:1,shift);return true;}if(key==SDLK_HOME||key==SDLK_END){b->cursor=key==SDLK_HOME?line_start(b->data,b->cursor):line_end(b->data,b->length,b->cursor);if(!shift)b->anchor=b->cursor;return true;}}return pso_text_entry_event(&area->entry,b,event,NULL,NULL);}
bool pso_text_area(Pso *p,SDL_Rect r,PsoTextArea *area,PsoTextBuffer *b){
 if(!p||!area||!b||!b->data||r.w<80||r.h<48)return false;
 PsoTextEntry *e=&area->entry;int id=p->count++;pso_register_focusable(p,id);pso_register_widget(p,id,r);bool focus=p->enabled&&p->focus==id;
 int rh=pso_ui_font_height(p)+6;if(rh<12)rh=12;int visible=(r.h-8)/rh;if(visible<1)return false;int lines=1,cursor_line=0;for(size_t i=0;i<b->length;i++)if(b->data[i]=='\n'){++lines;if(i<b->cursor)++cursor_line;}
 bool click=p->enabled&&p->open<0&&p->pointer_click&&hit(p,r,p->pointer_x,p->pointer_y);if(click){pso_focus_widget(p,id);focus=true;e->active=true;p->pointer_click=false;if(p->pointer_down)p->pointer_capture=id;}
 if(e->active&&!focus)e->active=false;
 if(focus&&p->open<0&&pso_has(p,PSO_OK)){if(pso_action_source(p,PSO_OK)==PSO_SOURCE_CONTROLLER||pso_action_source(p,PSO_OK)==PSO_SOURCE_REMOTE){e->active=false;e->virtual_requested=true;}else e->active=!e->active;p->actions&=~(1u<<PSO_OK);}if(focus&&e->active&&pso_has(p,PSO_BACK)){e->active=false;p->actions&=~(1u<<PSO_BACK);}
 if(e->active&&focus){pso_reserve_navigation(p,id,PSO_NAV_HORIZONTAL|PSO_NAV_VERTICAL);if(pso_has(p,PSO_LEFT))pso_text_move(b,-1,false);if(pso_has(p,PSO_RIGHT))pso_text_move(b,1,false);if(pso_has(p,PSO_UP))move_line(b,-1,false);if(pso_has(p,PSO_DOWN))move_line(b,1,false);}
 cursor_line=0;for(size_t i=0;i<b->cursor;i++)if(b->data[i]=='\n')++cursor_line;
 int max=lines>visible?lines-visible:0;if(p->enabled&&p->open<0&&p->wheel&&hit(p,r,p->wheel_x,p->wheel_y)){area->first_line-=p->wheel;p->wheel=0;}else if(e->active&&!click&&!(p->pointer_down&&p->pointer_capture==id)){if(cursor_line<area->first_line)area->first_line=cursor_line;if(cursor_line>=area->first_line+visible)area->first_line=cursor_line-visible+1;}
 if(area->first_line<0)area->first_line=0;
 if(area->first_line>max)area->first_line=max;
 size_t start=line_start(b->data,b->cursor);int caret=prefix_width(p,b->data+start,b->cursor-start);area->horizontal=e->active&&caret>=r.w-28?caret-r.w+32:0;
 if(click||(focus&&p->pointer_down&&p->pointer_capture==id)){int target=area->first_line+(p->pointer_y-r.y-4)/rh;if(target<0)target=0;if(target>=lines)target=lines-1;size_t a=0;for(int i=0;i<target;i++)a=line_end(b->data,b->length,a)+1;size_t z=line_end(b->data,b->length,a);b->cursor=a+offset_at(p,e,b->data+a,z-a,p->pointer_x-r.x-p->dx-8+area->horizontal);if(click)b->anchor=b->cursor;}
 pso_panel(p,r,NULL);SDL_Rect old;SDL_bool had;text_clip(p,(SDL_Rect){r.x+8,r.y+8,r.w-16,r.h-16},&old,&had);size_t pos=0;for(int i=0;i<area->first_line;i++)pos=line_end(b->data,b->length,pos)+1;
 for(int i=0;i<visible&&pos<=b->length;i++){size_t z=line_end(b->data,b->length,pos),n=z-pos;char *linebuf=malloc(n+1);if(!linebuf)break;memcpy(linebuf,b->data+pos,n);linebuf[n]=0;PsoTextBuffer lineb={linebuf,n+1,n,b->cursor<pos?0:b->cursor>z?n:b->cursor-pos,b->anchor<pos?0:b->anchor>z?n:b->anchor-pos,n};PsoTextEntry linee=*e;bool on_line=b->cursor>=pos&&b->cursor<=z;linee.composition.active&=on_line;edit_line(p,(SDL_Rect){r.x+8,r.y+4+i*rh,r.w-28,rh},&linee,&lineb,area->horizontal,e->active&&focus&&on_line);free(linebuf);if(z==b->length)break;pos=z+1;}
 SDL_RenderSetClipRect(p->r,had?&old:NULL);pso_scrollbar(p,(SDL_Rect){r.x+r.w-12,r.y+4,8,r.h-8},area->first_line,visible,lines);return e->active&&focus;
}
/* PSO-style 16-unit grid with actual QWERTY/AZERTY rows.
 * Alphabet and symbols are separate pages; case is controlled by Shift. */
static const char *const alpha_keys[5][14] = {
 {"1","2","3","4","5","6","7","8","9","0","-","=","[","]"},
 {"q","w","e","r","t","y","u","i","o","p","","","",""},
 {"a","s","d","f","g","h","j","k","l",";","'","","",""},
 {"z","x","c","v","b","n","m",",",".","/","","","",""},
 {"","","","","","","","","","","","","",""}
};
static const char *const azerty_keys[5][14] = {
 {"1","2","3","4","5","6","7","8","9","0","-","+","(",")"},
 {"a","z","e","r","t","y","u","i","o","p","","","",""},
 {"q","s","d","f","g","h","j","k","l","m","","","",""},
 {"w","x","c","v","b","n",",",";",":","!","","","",""},
 {"é","è","à","ù","ç","","","","","","","","",""}
};
static const char *const symbols[5][14] = {
 {"1","2","3","4","5","6","7","8","9","0",".",",","'","\""},
 {"!","?","\"","#","$","%","&","(",")","*","/","","",""},
 {"é","è","à","ù","ç","ô","ê","{","}","=","_",";",":",""},
 {"€","â","î","û","ë","ï","ü","[","]","\\","|","~","^",""},
 {"","","","","","","","<",">","","@","+","-","`"}
};
static const char *const numeric[10]={"1","2","3","4","5","6","7","8","9","0"};
typedef enum { K_CHAR,K_ESC,K_OK,K_SPACE,K_BS,K_DEL,K_LEFT,K_RIGHT,K_HOME,K_END,K_ALPHA,K_SHIFT,K_SYMBOL,K_PREV,K_NEXT,K_INERT } KeyKind;
typedef struct { SDL_Rect r; const char *label; KeyKind kind; SDL_Color color; } KeyCell;
static void key_add_grid(KeyCell *a,int *n,SDL_Rect g,int cols,int rows,int x,int y,int w,const char *label,KeyKind kind,SDL_Color color){
 int l=g.x+x*g.w/cols,rr=g.x+(x+w)*g.w/cols,t=g.y+y*g.h/rows,b=g.y+(y+1)*g.h/rows;
 if(*n>=100||rr-l<=1||b-t<=1)return;
 a[(*n)++]=(KeyCell){{l,t,rr-l-1,b-t-1},label,kind,color};
}
static void key_add(KeyCell *a,int *n,SDL_Rect g,int x,int y,int w,const char *label,KeyKind kind,SDL_Color color){
 key_add_grid(a,n,g,16,8,x,y,w,label,kind,color);
}
/* Reference letter cell: about 37x41, or 0.90 width/height.
 * Treat r as available bounds, never stretch the grid to fill them. */
static SDL_Rect keyboard_bounds(SDL_Rect r,bool numeric_mode){
 int cols=numeric_mode?4:16,rows=numeric_mode?5:8;
 int h=(r.h-8)/rows,limit=((r.w-8)/cols)*10/9;
 if(h>limit)h=limit;
 if(numeric_mode&&h>54)h=54;
 int w=(h*9+5)/10;
 return (SDL_Rect){r.x,r.y,cols*w+8,rows*h+8};
}
int pso_opacity_level(int base,int ratio,unsigned depth){
 if(base<0)base=0;
 if(base>100)base=100;
 if(ratio<20)ratio=20;
 if(ratio>50)ratio=50;
 if(!base)return 0;
 /* At base >= 1 and ratio >= 20, 500 levels always saturate. */
 if(depth>=500)return 100;
 int value=base+(int)((depth*(unsigned)base*(unsigned)ratio+50)/100);
 return value>100?100:value;
}
PsoTheme pso_theme_opacity(PsoTheme theme,int percent){
 if(percent<0)percent=0;
 if(percent>100)percent=100;
 theme.fill.a=(Uint8)(percent*255/100);
 theme.track.a=(Uint8)(percent*theme.track.a/100);
 theme.inner.a=(Uint8)(percent*theme.inner.a/100);
 return theme;
}
PsoTheme pso_theme_depth(PsoTheme theme,unsigned depth){
 if(depth>32)depth=32;
 for(unsigned i=0;i<depth;i++){
  theme.fill.a=(Uint8)(255-((255-theme.fill.a)*4)/5);
  theme.track.a=(Uint8)(255-((255-theme.track.a)*4)/5);
  theme.inner.a=(Uint8)(255-((255-theme.inner.a)*4)/5);
 }
 return theme;
}
bool pso_keyboard_should_open(int mode,bool controller_request,bool editing,bool manual){
 return manual||(mode==1&&(editing||controller_request))||(mode==0&&controller_request);
}
bool pso_keyboard_place(SDL_Rect canvas,SDL_Rect field,int width,int height,int gap,PsoKeyboardLayout layout,SDL_Rect *out){
 if(!out||canvas.w<200||canvas.h<120||width<200||height<120||gap<0||field.w<1||field.h<1)return false;
 int right=canvas.x+canvas.w,bottom=canvas.y+canvas.h;
 if(field.x<canvas.x||field.y<canvas.y||field.x+field.w>right||field.y+field.h>bottom)return false;
 SDL_Rect areas[4]={{canvas.x,field.y+field.h+gap,canvas.w,bottom-field.y-field.h-gap},
  {canvas.x,canvas.y,canvas.w,field.y-canvas.y-gap},
  {field.x+field.w+gap,canvas.y,right-field.x-field.w-gap,canvas.h},
  {canvas.x,canvas.y,field.x-canvas.x-gap,canvas.h}};
 int best=0;SDL_Rect result={0};
 for(int i=0;i<4;i++){
  SDL_Rect a=areas[i];int w=a.w<width?a.w:width,h=a.h<height?a.h:height;
  if(w<200||h<120)continue;
  SDL_Rect b=keyboard_bounds((SDL_Rect){0,0,w,h},layout==PSO_KEYBOARD_NUMERIC);
  if(b.w<200||b.h<120)continue;
  int score=b.w*b.h;if(score<=best)continue;
  int x=field.x+(field.w-b.w)/2,y=field.y+(field.h-b.h)/2;
  if(i==0)y=a.y;else if(i==1)y=a.y+a.h-b.h;else if(i==2)x=a.x;else x=a.x+a.w-b.w;
  if(x<a.x)x=a.x;
  if(x+b.w>a.x+a.w)x=a.x+a.w-b.w;
  if(y<a.y)y=a.y;
  if(y+b.h>a.y+a.h)y=a.y+a.h-b.h;
  b.x=x;b.y=y;result=b;best=score;
 }
 if(!best)return false;
 *out=result;return true;
}
void pso_virtual_keyboard_init(PsoVirtualKeyboard *keyboard,PsoKeyboardLayout layout){if(keyboard)*keyboard=(PsoVirtualKeyboard){.layout=layout,.open=true};}
static int key_apply(PsoVirtualKeyboard *k,KeyCell *c,PsoTextBuffer *b,PsoTextValidator v,void *u){
 switch(c->kind){case K_CHAR:pso_text_insert(b,c->label,v,u);break;case K_SPACE:pso_text_insert(b," ",v,u);break;case K_BS:pso_text_backspace(b);break;case K_DEL:pso_text_delete(b);break;case K_LEFT:pso_text_move(b,-1,false);break;case K_RIGHT:pso_text_move(b,1,false);break;case K_HOME:pso_text_home(b,false);break;case K_END:pso_text_end(b,false);break;case K_ALPHA:k->symbols=false;break;case K_SHIFT:k->uppercase=!k->uppercase;k->symbols=false;break;case K_SYMBOL:k->symbols=true;break;case K_PREV:k->layout=(PsoKeyboardLayout)((k->layout+2)%3);k->symbols=false;k->selected=0;break;case K_NEXT:k->layout=(PsoKeyboardLayout)((k->layout+1)%3);k->symbols=false;k->selected=0;break;case K_OK:k->open=false;return 1;case K_ESC:k->open=false;return -1;default:break;}return 0;
}
static bool key_selectable(const KeyCell *c){return c->kind!=K_INERT;}
static int key_move(KeyCell *a,int n,int from,int dx,int dy){
 int x=a[from].r.x+a[from].r.w/2,y=a[from].r.y+a[from].r.h/2,best=from;long score=0x7fffffffL;
 for(int i=0;i<n;i++){if(!key_selectable(&a[i]))continue;int xx=a[i].r.x+a[i].r.w/2-x,yy=a[i].r.y+a[i].r.h/2-y;int along=dx?xx*dx:yy*dy,across=dx?abs(yy):abs(xx);if(along<=0)continue;long s=(long)along+4L*across;if(s<score){score=s;best=i;}}return best;
}
int pso_virtual_keyboard(Pso *p,SDL_Rect r,PsoVirtualKeyboard *k,PsoTextBuffer *b,PsoTextValidator v,void *u){
 if(!p||!k||!b||!k->open||r.w<200||r.h<120)return 0;
 bool numeric_mode=k->layout==PSO_KEYBOARD_NUMERIC;
 r=keyboard_bounds(r,numeric_mode);
 int id=p->count++;pso_register_focusable(p,id);pso_register_widget(p,id,r);pso_reserve_navigation(p,id,PSO_NAV_HORIZONTAL|PSO_NAV_VERTICAL);bool focus=p->enabled&&p->focus==id&&p->open<0;
 SDL_Rect g={r.x+4,r.y+4,r.w-8,r.h-8};KeyCell a[100];int n=0;
 SDL_Color blue={23,57,108,205},green={71,89,29,220},purple={71,34,101,220},red={116,43,30,220},cyan={20,80,87,220};
 /* Keep digit 1 at index zero for existing callers and smoke tests. */
 char labels[5][14][8];
 if(numeric_mode){
   /* Compact digit-only keypad. No empty letter rows or fake functions. */
   for(int i=0;i<9;i++)key_add_grid(a,&n,g,4,5,i%3,1+i/3,1,numeric[i],K_CHAR,blue);
   key_add_grid(a,&n,g,4,5,0,4,2,numeric[9],K_CHAR,blue);
   key_add_grid(a,&n,g,4,5,2,4,2,"OK",K_OK,green);
   key_add_grid(a,&n,g,4,5,3,1,1,"DEL",K_DEL,green);
   key_add_grid(a,&n,g,4,5,3,2,1,"BS",K_BS,green);
   key_add_grid(a,&n,g,4,5,3,3,1,"ESC",K_ESC,green);
   key_add_grid(a,&n,g,4,5,0,0,1,"L",K_PREV,cyan);
   key_add_grid(a,&n,g,4,5,1,0,2,"123",K_INERT,cyan);
   key_add_grid(a,&n,g,4,5,3,0,1,"R",K_NEXT,cyan);
 }else{
   for(int y=0;y<5;y++)for(int x=0;x<14;x++){
     /* Last two units of the final character row are Shift on the alphabet page. */
     if(!k->symbols&&y==4&&x>=12)continue;
     const char *src=k->symbols?symbols[y][x]:k->layout==PSO_KEYBOARD_AZERTY?azerty_keys[y][x]:alpha_keys[y][x];
     SDL_strlcpy(labels[y][x],src,sizeof labels[y][x]);
     if(!k->symbols&&k->uppercase&&labels[y][x][0]>='a'&&labels[y][x][0]<='z'&&!labels[y][x][1])labels[y][x][0]=(char)(labels[y][x][0]-'a'+'A');
     const char *label=labels[y][x];
     key_add(a,&n,g,2+x,2+y,1,label,*label?K_CHAR:K_INERT,blue);
   }
   if(!k->symbols)key_add(a,&n,g,14,6,2,k->uppercase?"SHIFT*":"SHIFT",K_SHIFT,k->uppercase?green:cyan);
   key_add(a,&n,g,0,1,2,"ESC",K_ESC,green);
   static const char *const f[]={"F1","F2","F3","F4","F5","F6","F7","F8","F9","F10","F11","F12"};
   for(int i=0;i<12;i++)key_add(a,&n,g,2+i,1,1,f[i],K_INERT,purple);
   key_add(a,&n,g,14,1,2,"EXIT",K_ESC,green);
   key_add(a,&n,g,0,2,2,"↑",K_HOME,green);key_add(a,&n,g,0,3,2,"↓",K_END,green);
   key_add(a,&n,g,0,4,2,"→",K_RIGHT,green);key_add(a,&n,g,0,5,2,"←",K_LEFT,green);
   key_add(a,&n,g,0,6,2,"DEL",K_DEL,green);key_add(a,&n,g,0,7,2,"BS",K_BS,green);
   key_add(a,&n,g,2,7,10,"SPACE",K_SPACE,red);key_add(a,&n,g,12,7,4,"OK",K_OK,green);
   key_add(a,&n,g,0,0,2,"L",K_PREV,cyan);
   key_add(a,&n,g,2,0,6,"A a",K_ALPHA,k->symbols?cyan:green);
   key_add(a,&n,g,8,0,6,"* !",K_SYMBOL,k->symbols?green:cyan);
   key_add(a,&n,g,14,0,2,"R",K_NEXT,cyan);
 }
 if(k->selected<0||k->selected>=n||!key_selectable(&a[k->selected]))k->selected=0;
 int result=0;if(focus){if(pso_has(p,PSO_LEFT))k->selected=key_move(a,n,k->selected,-1,0);if(pso_has(p,PSO_RIGHT))k->selected=key_move(a,n,k->selected,1,0);if(pso_has(p,PSO_UP))k->selected=key_move(a,n,k->selected,0,-1);if(pso_has(p,PSO_DOWN))k->selected=key_move(a,n,k->selected,0,1);p->actions&=~((1u<<PSO_LEFT)|(1u<<PSO_RIGHT)|(1u<<PSO_UP)|(1u<<PSO_DOWN));if(pso_has(p,PSO_BACK)){k->open=false;p->actions&=~(1u<<PSO_BACK);return -1;}}
 pso_fill(p,r,(SDL_Color){45,174,186,230});pso_fill(p,(SDL_Rect){r.x+3,r.y+3,r.w-6,r.h-6},(SDL_Color){3,18,24,245});
 for(int i=0;i<n;i++){KeyCell *c=&a[i];bool hover=p->enabled&&p->open<0&&p->pointer_hover_valid&&hit(p,c->r,p->pointer_x,p->pointer_y)&&key_selectable(c);if(hover&&p->pointer_click){k->selected=i;pso_focus_widget(p,id);focus=true;p->pointer_click=false;p->actions&=~(1u<<PSO_OK);result=key_apply(k,c,b,v,u);}bool active=(focus&&k->selected==i)||hover;SDL_Color color=active?(SDL_Color){207,96,23,245}:c->color;pso_fill(p,c->r,color);pso_fill(p,(SDL_Rect){c->r.x,c->r.y,c->r.w,1},(SDL_Color){155,213,218,95});pso_key_label(p,c->r,c->label,active?(SDL_Color){22,15,8,255}:p->theme.text);}
 if(focus&&pso_has(p,PSO_OK)){p->actions&=~(1u<<PSO_OK);result=key_apply(k,&a[k->selected],b,v,u);}return result;
}
void pso_virtual_keyboard_session_init(PsoVirtualKeyboardSession *s){if(s)memset(s,0,sizeof *s);}
void pso_virtual_keyboard_session_dispose(PsoVirtualKeyboardSession *s){if(!s)return;free(s->storage);memset(s,0,sizeof *s);}
bool pso_virtual_keyboard_session_begin(Pso *p,PsoVirtualKeyboardSession *s,PsoTextBuffer *target,PsoKeyboardLayout layout,PsoTextValidator validator,void *userdata){
 if(!s||!target||!target->data||target->capacity<1||s->active)return false;
 char *copy=malloc(target->capacity);if(!copy)return false;
 memcpy(copy,target->data,target->length+1);PsoTextBuffer draft;
 if(!pso_text_buffer_init(&draft,copy,target->capacity,target->maximum)){free(copy);return false;}
 pso_virtual_keyboard_session_dispose(s);s->storage=copy;s->draft=draft;s->target=target;s->validator=validator;s->userdata=userdata;s->return_focus=p?pso_focus_index(p):0;s->return_id=p&&p->focus>=0&&p->focus<p->count?p->ids[p->focus]:p?p->focused_id:0;s->active=true;pso_virtual_keyboard_init(&s->keyboard,layout);if(p){pso_focus_set(p,0);p->focused_id=s->return_id;p->focus_restore_pending=s->return_id!=0;}return true;
}
bool pso_virtual_keyboard_session_begin_entry(Pso *p,PsoVirtualKeyboardSession *s,const PsoTextEntry *entry,PsoTextBuffer *target,PsoKeyboardLayout layout,PsoTextValidator validator,void *userdata){
 if(!entry||!pso_virtual_keyboard_session_begin(p,s,target,layout,validator,userdata))return false;
 s->password=entry->password;return true;
}
int pso_virtual_keyboard_session(Pso *p,SDL_Rect r,PsoVirtualKeyboardSession *s){
 if(!p||!s||!s->active||!s->target)return 0;
 int result=pso_virtual_keyboard(p,r,&s->keyboard,&s->draft,s->validator,s->userdata);if(!result)return 0;
 if(result>0&&!pso_text_buffer_set(s->target,s->draft.data,s->validator,s->userdata))return 0;
 int focus=s->return_focus;PsoWidgetId return_id=s->return_id;pso_virtual_keyboard_session_dispose(s);pso_focus_set(p,focus);if(return_id){p->focused_id=return_id;p->focus_restore_pending=true;}return result;
}
bool pso_slider(Pso *p,SDL_Rect r,const char *s,int *v,int lo,int hi){
 int id,old=*v;bool click=p->enabled&&p->pointer_click&&hit(p,r,p->pointer_x,p->pointer_y)&&p->open<0;
 bool focus=pso_row(p,r,s,&id);pso_reserve_navigation(p,id,PSO_NAV_HORIZONTAL);if(hi<=lo)return false;
 long long next=*v;int delta=wheel(p,r);if(delta){pso_focus_widget(p,id);next+=delta;}
 if(focus&&p->open<0){if(pso_has(p,PSO_LEFT))--next;if(pso_has(p,PSO_RIGHT))++next;}
 int bx=r.x+r.w/2,bw=r.w/2-120;
 if(click)p->actions&=~(1u<<PSO_OK);
 if(bw<12||r.h<8){*v=next<lo?lo:next>hi?hi:(int)next;return old!=*v;}
 const int tw=14,th=r.h<36?r.h:36,ty=r.y+(r.h-th)/2;
 const int bh=r.h<28?r.h:28,by=r.y+(r.h-bh)/2;
 const long long span=(long long)hi-lo;
 int current=*v<lo?lo:*v>hi?hi:*v;
 int center=bx+(int)(((long long)current-lo)*bw/span);
 int px=p->pointer_x-p->dx;
 bool thumb=hit(p,(SDL_Rect){center-tw/2,ty,tw,th},p->pointer_x,p->pointer_y);
 bool track=px>=bx&&px<=bx+bw;
 if(click&&(thumb||track)){
  p->pointer_capture=id;
  p->slider_grab_offset=thumb?px-center:0;
  if(!thumb)next=lo+(long long)(px-bx)*span/bw;
 }
 /* Preserve the grab offset; keep dragging beyond the track and clamp. */
 if(p->enabled&&p->open<0&&p->pointer_down&&p->pointer_capture==id&&p->pointer_x>=0&&p->pointer_y>=0){
  int x=px-bx-p->slider_grab_offset;
  if(x<0)x=0;
  if(x>bw)x=bw;
  if(!click||!thumb)next=lo+((long long)x*span+bw/2)/bw;
 }
 *v=next<lo?lo:next>hi?hi:(int)next;
 char b[32];snprintf(b,sizeof b,"%d",*v);pso_text(p,r.x+r.w-96,r.y+6,b);
 pso_bar(p,(SDL_Rect){bx,by,bw,bh},(float)(((double)*v-lo)/((double)hi-lo)),(SDL_Color){108,224,91,255});
 center=bx+(int)((((long long)*v-lo)*bw+span/2)/span);
 SDL_Rect handle={center-tw/2,ty,tw,th};
 bool grabbed=p->enabled&&p->pointer_down&&p->pointer_capture==id;
 SDL_Color color=(grabbed||focus||thumb)&&p->enabled?p->theme.selected:p->theme.edge;
 pso_fill(p,handle,color);
 return old!=*v;
}
void pso_range_slider_init(PsoRangeSlider *slider){if(slider)slider->active_handle=0;}
bool pso_range_slider(Pso *p,SDL_Rect r,const char *s,PsoRangeSlider *slider,int *low,int *high,int lo,int hi){
 if(!p||!slider||!low||!high||hi<=lo)return false;
 if(*low<lo)*low=lo;
 if(*high>hi)*high=hi;
 if(*low>*high)*low=*high;
 int id,old_low=*low,old_high=*high;bool click=p->enabled&&p->pointer_click&&hit(p,r,p->pointer_x,p->pointer_y)&&p->open<0;
 bool focus=pso_row(p,r,s,&id);pso_reserve_navigation(p,id,PSO_NAV_HORIZONTAL);int bx=r.x+r.w/2,bw=r.w/2-120;if(bw<12)return false;
 int low_x=bx+(int)((long long)(*low-lo)*bw/(hi-lo)),high_x=bx+(int)((long long)(*high-lo)*bw/(hi-lo));
 if(click){slider->active_handle=abs(p->pointer_x-(low_x+p->dx))<=abs(p->pointer_x-(high_x+p->dx))?0:1;p->pointer_capture=id;p->actions&=~(1u<<PSO_OK);}
 if(focus&&p->open<0&&pso_has(p,PSO_OK)){slider->active_handle=!slider->active_handle;p->actions&=~(1u<<PSO_OK);}
 int delta=wheel(p,r);if(focus&&p->open<0){if(pso_has(p,PSO_LEFT))--delta;if(pso_has(p,PSO_RIGHT))++delta;}
 if(delta){if(slider->active_handle)*high+=delta;else *low+=delta;}
 bool track=p->pointer_x>=bx+p->dx&&p->pointer_x<=bx+p->dx+bw;
 if(p->pointer_down&&p->pointer_capture==id&&track){int value=lo+(int)((long long)(p->pointer_x-bx-p->dx)*(hi-lo)/bw);if(slider->active_handle)*high=value;else *low=value;}
 if(*low<lo)*low=lo;
 if(*high>hi)*high=hi;
 if(*low>*high){if(slider->active_handle)*high=*low;else *low=*high;}
 char text[48];snprintf(text,sizeof text,"%d - %d",*low,*high);pso_text(p,r.x+r.w-116,r.y+6,text);
 pso_fill(p,(SDL_Rect){bx,r.y+22,bw,12},p->theme.track);low_x=bx+(int)((long long)(*low-lo)*bw/(hi-lo));high_x=bx+(int)((long long)(*high-lo)*bw/(hi-lo));
 pso_fill(p,(SDL_Rect){low_x,r.y+22,high_x-low_x,12},(SDL_Color){108,224,91,255});
 pso_fill(p,(SDL_Rect){low_x-6,r.y+16,12,24},slider->active_handle? p->theme.edge:p->theme.selected);pso_fill(p,(SDL_Rect){high_x-6,r.y+16,12,24},slider->active_handle? p->theme.selected:p->theme.edge);
 return old_low!=*low||old_high!=*high;
}
static bool choice_impl(Pso *p,SDL_Rect r,const char *s,const char *const *items,SDL_Texture *const *images,int n,int *v){
 int id;bool focus=pso_row(p,r,s,&id);if(n<=0||!items)return false;int old=*v;if(*v<0||*v>=n)*v=0;
 SDL_Rect pop={r.x+r.w+16,r.y,440,64*n+32};
 int lw=0,lh=0;SDL_RenderGetLogicalSize(p->r,&lw,&lh);if(lw<=0||lh<=0)SDL_GetRendererOutputSize(p->r,&lw,&lh);
 if(pop.x+pop.w>lw)pop.x=r.x-pop.w-16;
 if(pop.x<0)pop.x=0;
 if(pop.y+pop.h>lh)pop.y=lh-pop.h;
 if(pop.y<0)pop.y=0;
 if(p->open==id){
   if(pso_has(p,PSO_DOWN)||pso_has(p,PSO_RIGHT))*v=(*v+1)%n;
   if(pso_has(p,PSO_UP)||pso_has(p,PSO_LEFT))*v=(*v+n-1)%n;
   if(p->wheel){int delta=p->wheel;p->wheel=0;*v=((*v-delta)%n+n)%n;}
   if(p->pointer_click){
       for(int i=0;i<n;i++){
           SDL_Rect line={pop.x+12,pop.y+16+i*64,pop.w-24,64};
           if(hit(p,line,p->pointer_x,p->pointer_y)){*v=i;break;}
       }
       p->pointer_click=false;p->open=-1;
   }
   if(pso_has(p,PSO_OK)||pso_has(p,PSO_BACK)){p->open=-1;p->actions&=~((1u<<PSO_OK)|(1u<<PSO_BACK));}
 }else if(p->open<0){int delta=wheel(p,r);if(delta){pso_focus_widget(p,id);*v=((*v-delta)%n+n)%n;}if(focus&&pso_has(p,PSO_OK)){p->open=id;p->actions&=~(1u<<PSO_OK);}}
 int icon=images&&images[*v]?24:0;if(icon)pso_image(p,(SDL_Rect){r.x+r.w/2,r.y+(r.h-icon)/2,icon,icon},images[*v]);pso_text(p,r.x+r.w/2+icon,r.y+6,items[*v]);pso_text(p,r.x+r.w-44,r.y+6,p->open==id?"-":"+");
 if(p->open==id){
  const char **copy=malloc((size_t)n*sizeof *copy);
  if(copy){
   memcpy(copy,items,(size_t)n*sizeof *copy);free(p->popup.owned_items);p->popup.owned_items=copy;
   p->popup.pending=true;p->popup.rect=pop;p->popup.items=(const char *const *)copy;p->popup.images=images;p->popup.count=n;p->popup.selected=*v;
  }
 }
 return old!=*v;
}
bool pso_choice(Pso *p,SDL_Rect r,const char *s,const char *const *items,int n,int *v){return choice_impl(p,r,s,items,NULL,n,v);}
bool pso_choice_icons(Pso *p,SDL_Rect r,const char *s,const char *const *items,SDL_Texture *const *images,int n,int *v){return choice_impl(p,r,s,items,images,n,v);}

void pso_draw_deferred(Pso *p){
 if(!p||!p->popup.pending||!p->popup.items||p->popup.count<=0)return;
 SDL_Rect pop=p->popup.rect;pso_panel(p,pop,NULL);int hover=-1;
 for(int i=0;i<p->popup.count;i++){SDL_Rect line={pop.x+12,pop.y+16+i*64,pop.w-24,64};if(p->pointer_hover_valid&&hit(p,line,p->pointer_x,p->pointer_y))hover=i;}
 for(int i=0;i<p->popup.count;i++){SDL_Rect line={pop.x+12,pop.y+16+i*64,pop.w-24,64};bool active=i==(hover>=0?hover:p->popup.selected);if(active){pso_fill(p,line,(SDL_Color){34,107,117,65});pso_fill(p,(SDL_Rect){line.x,line.y+line.h-2,line.w,1},p->theme.inner);}int icon=p->popup.images&&p->popup.images[i]?32:0;if(icon)pso_image(p,(SDL_Rect){line.x+12,line.y+(line.h-icon)/2,icon,icon},p->popup.images[i]);pso_label(p,line.x+12+icon,line.y,p->popup.items[i],active?p->theme.selected:p->theme.text);}
}

void pso_separator(Pso *p,SDL_Rect r){pso_fill(p,(SDL_Rect){r.x,r.y,r.w,1},p->theme.inner);pso_fill(p,(SDL_Rect){r.x,r.y+1,r.w,1},p->theme.track);}
void pso_key_value(Pso *p,SDL_Rect r,const char *key,const char *value){
 if(!p||!key||!value||r.w<=0||r.h<=0)return;
 int kw=0,vw=0;pso_ui_text_size(p,key,&kw,NULL);pso_ui_text_size(p,value,&vw,NULL);
 if(kw+vw+16<=r.w){pso_text(p,r.x,r.y,key);pso_text(p,r.x+r.w-vw,r.y,value);return;}
 int split=kw+16;if(split>r.w/2)split=r.w/2;
 if(split<16)split=16;
 if(split>=r.w)return;
 pso_text_ellipsis(p,(SDL_Rect){r.x,r.y,split-8,r.h},key,PSO_TEXT_LEFT);
 pso_text_ellipsis(p,(SDL_Rect){r.x+split,r.y,r.w-split,r.h},value,PSO_TEXT_RIGHT);
}
bool pso_stepper(Pso *p,SDL_Rect r,const char *label,int *value,int lo,int hi,int step){
 int id,old=*value;bool click=p->enabled&&p->pointer_click&&p->open<0&&hit(p,r,p->pointer_x,p->pointer_y);bool focus=pso_row(p,r,label,&id);pso_reserve_navigation(p,id,PSO_NAV_HORIZONTAL);if(lo>hi||step<=0)return false;
 long long v=*value;int delta=wheel(p,r);if(delta){pso_focus_widget(p,id);v+=(long long)delta*step;}if(click){char oldbuf[64];int width=0;snprintf(oldbuf,sizeof oldbuf,"< %d >",*value);pso_ui_text_size(p,oldbuf,&width,NULL);int start=r.x+r.w-width-16+p->dx;if(p->pointer_x>=start)v+=p->pointer_x<start+width/2?-step:step;p->actions&=~(1u<<PSO_OK);}if(focus&&p->open<0){if(pso_has(p,PSO_LEFT))v-=step;if(pso_has(p,PSO_RIGHT))v+=step;}
 *value=v<lo?lo:v>hi?hi:(int)v;char buf[64];snprintf(buf,sizeof buf,"< %d >",*value);int w=0;pso_ui_text_size(p,buf,&w,NULL);pso_text(p,r.x+r.w-w-16,r.y+6,buf);return old!=*value;
}
bool pso_spinner(Pso *p,SDL_Rect r,const char *label,int *value,int lo,int hi,int step){
 if(!p||!value||lo>hi||step<=0||r.h<28)return false;
 int id,old=*value;bool click=p->enabled&&p->pointer_click&&p->open<0&&hit(p,r,p->pointer_x,p->pointer_y);bool focus=pso_row(p,r,label,&id);pso_reserve_navigation(p,id,PSO_NAV_HORIZONTAL);SDL_Rect up={r.x+r.w-64,r.y+4,52,(r.h-8)/2},down={r.x+r.w-64,r.y+4+(r.h-8)/2,52,r.h-4-(r.h-8)/2};long long next=*value;int delta=wheel(p,r);if(delta){pso_focus_widget(p,id);next+=(long long)delta*step;}if(focus&&p->open<0){if(pso_has(p,PSO_RIGHT))next+=step;if(pso_has(p,PSO_LEFT))next-=step;}if(click){p->actions&=~(1u<<PSO_OK);if(hit(p,up,p->pointer_x,p->pointer_y)){next+=step;p->pointer_click=false;p->actions&=~(1u<<PSO_OK);}else if(hit(p,down,p->pointer_x,p->pointer_y)){next-=step;p->pointer_click=false;p->actions&=~(1u<<PSO_OK);}}*value=next<lo?lo:next>hi?hi:(int)next;char text[32];snprintf(text,sizeof text,"%d",*value);pso_text(p,r.x+r.w-124,r.y+6,text);pso_fill(p,up,p->theme.track);pso_fill(p,down,p->theme.track);pso_text_aligned(p,up,"^",PSO_TEXT_CENTER);pso_text_aligned(p,down,"v",PSO_TEXT_CENTER);return old!=*value;
}
void pso_get_theme(Pso *p,PsoTheme *out){if(p&&out)*out=p->theme;}
