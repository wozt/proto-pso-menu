#include "internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
static bool hit(Pso *p,SDL_Rect r,int x,int y){r.x+=p->dx;SDL_Point point={x,y};return (!p->input_clip_enabled||SDL_PointInRect(&point,&p->input_clip))&&SDL_PointInRect(&point,&r);}
static int wheel(Pso *p,SDL_Rect r){if(p->enabled&&p->open<0&&p->wheel&&hit(p,r,p->wheel_x,p->wheel_y)){int n=p->wheel;p->wheel=0;return n;}return 0;}
void pso_register_focusable(Pso *p,int id){if(p&&id>=0&&id<128)p->focusable[id]=p->enabled;}
bool pso_row(Pso *p,SDL_Rect r,const char *s,int *id){*id=p->count++;pso_register_focusable(p,*id);pso_register_widget(p,*id,r);if(p->enabled&&p->pointer_pending&&p->open<0&&hit(p,r,p->pointer_x,p->pointer_y)){p->focus=*id;if(p->pointer_click){p->actions|=1u<<PSO_OK;p->pointer_click=false;}}bool focused=p->enabled&&*id==p->focus;if(focused){pso_fill(p,r,(SDL_Color){34,107,117,65});pso_fill(p,(SDL_Rect){r.x,r.y+r.h-2,r.w,1},p->theme.inner);for(int i=0;i<12;i++)pso_fill(p,(SDL_Rect){r.x+4+i,r.y+r.h/2-(12-i),1,2*(12-i)+1},p->theme.selected);}pso_label(p,r.x+28,r.y+6,s,p->enabled?(focused?p->theme.selected:p->theme.text):(SDL_Color){p->theme.text.r,p->theme.text.g,p->theme.text.b,110});return focused;}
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
 if(!expanded)return false;bool changed=pso_button(p,r,label);if(changed)*expanded=!*expanded;pso_text(p,r.x+r.w-42,r.y+6,*expanded?"-":"+");return changed;
}
bool pso_icon_button(Pso *p,SDL_Rect r,const char *icon,const char *tooltip){
 bool clicked=pso_button(p,r,icon);if(tooltip&&p&&p->pointer_hover_valid&&hit(p,r,p->pointer_x,p->pointer_y))pso_tooltip(p,(SDL_Rect){r.x,r.y+r.h+8,r.w>220?r.w:220,54},tooltip);return clicked;
}
void pso_image(Pso *p,SDL_Rect r,SDL_Texture *texture){if(!p||!texture||r.w<=0||r.h<=0)return;r.x+=p->dx;SDL_RenderCopy(p->r,texture,NULL,&r);}
static void text_size(Pso *p,const char *text,int *w,int *h){if(w)*w=0;if(h)*h=0;if(p&&text)TTF_SizeUTF8(p->font,text,w,h);}
void pso_text_aligned(Pso *p,SDL_Rect r,const char *text,PsoTextAlign alignment){if(!p||!text)return;int w=0;text_size(p,text,&w,NULL);int x=r.x;if(alignment==PSO_TEXT_CENTER)x+=((r.w-w)/2);else if(alignment==PSO_TEXT_RIGHT)x+=r.w-w;pso_text(p,x,r.y+(r.h>0?((r.h-TTF_FontHeight(p->font))/2):0),text);}
void pso_text_ellipsis(Pso *p,SDL_Rect r,const char *text,PsoTextAlign alignment){
 if(!p||!text||r.w<=0)return;
 int width=0;text_size(p,text,&width,NULL);if(width<=r.w){pso_text_aligned(p,r,text,alignment);return;}
 const char *ellipsis="...";int ellipsis_w=0;text_size(p,ellipsis,&ellipsis_w,NULL);if(ellipsis_w>=r.w){pso_text_aligned(p,r,ellipsis,alignment);return;}
 size_t n=strlen(text),cut=0;char *line=malloc(n+4);if(!line)return;
 for(size_t i=0;i<n;){size_t next=i+1;while(next<n&&((unsigned char)text[next]&0xc0)==0x80)++next;memcpy(line,text,next);memcpy(line+next,ellipsis,4);text_size(p,line,&width,NULL);if(width>r.w)break;cut=next;i=next;}
 if(cut){memcpy(line,text,cut);memcpy(line+cut,ellipsis,4);}else memcpy(line,ellipsis,4);pso_text_aligned(p,r,line,alignment);free(line);
}
void pso_text_wrapped(Pso *p,SDL_Rect r,const char *text,int line_height,int max_lines){
 if(!p||!text||r.w<=0||max_lines==0)return;
 if(line_height<=0)line_height=TTF_FontHeight(p->font);
 size_t n=strlen(text);char *line=malloc(n+1);if(!line)return;size_t used=0,pos=0;int line_count=0;
 while(pos<n&&line_count<max_lines){while(pos<n&&(text[pos]==' '||text[pos]=='\t'))++pos;if(pos>=n)break;if(text[pos]=='\n'){pso_text(p,r.x,r.y+line_count++*line_height,"");++pos;continue;}size_t start=pos;while(pos<n&&text[pos]!=' '&&text[pos]!='\t'&&text[pos]!='\n')++pos;size_t word=pos-start;
  if(used&&used+1+word<=n){line[used]=' ';memcpy(line+used+1,text+start,word);line[used+1+word]=0;}else{memcpy(line+used,text+start,word);line[used+word]=0;}int width=0;text_size(p,line,&width,NULL);
  if(used&&width>r.w){line[used]=0;pso_text(p,r.x,r.y+line_count++*line_height,line);used=0;memcpy(line,text+start,word);used=word;line[used]=0;}else used=strlen(line);
  if(pos<n&&text[pos]=='\n'){pso_text(p,r.x,r.y+line_count++*line_height,line);used=0;++pos;}
 }
 if(used&&line_count<max_lines)pso_text(p,r.x,r.y+line_count*line_height,line);
 free(line);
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
 view->content=pso_scroll_content_rect(viewport,&view->scroll,false);if(content)*content=view->content;
 view->had_clip=SDL_RenderIsClipEnabled(p->r);SDL_RenderGetClipRect(p->r,&view->old_clip);SDL_Rect clip={viewport.x+p->dx,viewport.y,viewport.w,viewport.h};if(view->had_clip&&!SDL_IntersectRect(&view->old_clip,&clip,&clip))clip=(SDL_Rect){0,0,0,0};SDL_RenderSetClipRect(p->r,&clip);
 view->had_input_clip=p->input_clip_enabled;view->old_input_clip=p->input_clip;p->input_clip_enabled=true;p->input_clip=clip;view->active=true;return true;
}
void pso_scroll_view_end(Pso *p,PsoScrollView *view){
 if(!p||!view||!view->active)return;
 SDL_RenderSetClipRect(p->r,view->had_clip?&view->old_clip:NULL);p->input_clip_enabled=view->had_input_clip;p->input_clip=view->old_input_clip;view->active=false;pso_scrollbar(p,view->bar,view->scroll.offset,view->scroll.viewport_extent,view->scroll.content_extent);
}
void pso_text_entry_init(PsoTextEntry *entry,bool password){if(entry)*entry=(PsoTextEntry){.password=password};}
bool pso_text_entry_event(PsoTextEntry *entry,PsoTextBuffer *buffer,const SDL_Event *event,PsoTextValidator validator,void *userdata)
{ return entry&&entry->active&&pso_text_input_event(buffer,&entry->composition,event,validator,userdata); }
static int prefix_width(Pso *p,const char *text,size_t end)
{ char *prefix=malloc(end+1);if(!prefix)return 0;memcpy(prefix,text,end);prefix[end]=0;int width=0;TTF_SizeUTF8(p->font,prefix,&width,NULL);free(prefix);return width; }
static char *entry_text(const PsoTextEntry *entry,const PsoTextBuffer *buffer)
{
    if(!entry->password){char *copy=malloc(buffer->length+1);if(copy)memcpy(copy,buffer->data,buffer->length+1);return copy;}
    char *copy=malloc(buffer->length+1);if(!copy)return NULL;size_t used=0;for(size_t i=0;i<buffer->length;){copy[used++]='*';++i;while(i<buffer->length&&((unsigned char)buffer->data[i]&0xc0)==0x80)++i;}copy[used]=0;return copy;
}
bool pso_text_entry(Pso *p,SDL_Rect r,const char *label,PsoTextEntry *entry,PsoTextBuffer *buffer)
{
    if(!p||!entry||!buffer||!buffer->data||r.w<80||r.h<24)return false;
    int id=p->count++;pso_register_focusable(p,id);bool hover=p->enabled&&p->pointer_pending&&hit(p,r,p->pointer_x,p->pointer_y);bool focus=p->enabled&&p->focus==id;
    if(hover&&p->pointer_click&&p->open<0){p->focus=id;focus=true;entry->active=true;p->pointer_click=false;}
    if(entry->active&&!focus)entry->active=false;
    if(focus&&p->open<0&&pso_has(p,PSO_OK)){entry->active=true;p->actions&=~(1u<<PSO_OK);}
    if(entry->active&&focus&&pso_has(p,PSO_BACK)){entry->active=false;p->actions&=~(1u<<PSO_BACK);}
    if(entry->active&&focus){if(pso_has(p,PSO_LEFT)){pso_text_move(buffer,-1,false);p->actions&=~(1u<<PSO_LEFT);}if(pso_has(p,PSO_RIGHT)){pso_text_move(buffer,1,false);p->actions&=~(1u<<PSO_RIGHT);}}
    pso_fill(p,r,p->theme.track);pso_separator(p,(SDL_Rect){r.x,r.y,r.w,2});pso_separator(p,(SDL_Rect){r.x,r.y+r.h-2,r.w,2});
    int field_x=r.x+14;if(label&&*label){pso_label(p,field_x,r.y+6,label,focus?p->theme.selected:p->theme.text);field_x+=r.w/3;}
    SDL_Rect field={field_x,r.y+4,r.x+r.w-field_x-12,r.h-8};char *shown=entry_text(entry,buffer);if(shown){pso_text_ellipsis(p,field,shown,PSO_TEXT_LEFT);free(shown);}
    if(entry->composition.active)pso_label(p,field.x,r.y+6,entry->composition.text,p->theme.edge);
    if(entry->active&&focus&&fmod(p->time,1.0)<.65){int x=field.x+prefix_width(p,buffer->data,buffer->cursor);if(x>field.x+field.w-2)x=field.x+field.w-2;pso_fill(p,(SDL_Rect){x,r.y+7,2,r.h-14},p->theme.selected);}
    return entry->active&&focus;
}
static const char *const qwerty_keys[] = {"1","2","3","4","5","6","7","8","9","0","q","w","e","r","t","y","u","i","o","p","a","s","d","f","g","h","j","k","l",";"};
static const char *const azerty_keys[] = {"1","2","3","4","5","6","7","8","9","0","a","z","e","r","t","y","u","i","o","p","q","s","d","f","g","h","j","k","l","m"};
static const char *const symbol_keys[] = {"!","@","#","$","%","^","&","*","(",")","[","]","{","}","<",">","/","?","|","\\","+","-","=","_",":",";","'","\"",",","."};
static const char *const numeric_keys[] = {"1","2","3","+","-","4","5","6",".","/","7","8","9","*","(","0","00",".",")","="};
static const char *keyboard_key(const PsoVirtualKeyboard *keyboard,int index)
{
    if(index>=30)return index==30?"SHIFT":index==31?"SYM":index==32?"SPACE":index==33?"BACK":index==34?"OK":"CANCEL";
    if(keyboard->layout==PSO_KEYBOARD_NUMERIC)return index<20?numeric_keys[index]:"";
    if(keyboard->symbols)return symbol_keys[index];
    return keyboard->layout==PSO_KEYBOARD_AZERTY?azerty_keys[index]:qwerty_keys[index];
}
void pso_virtual_keyboard_init(PsoVirtualKeyboard *keyboard,PsoKeyboardLayout layout)
{ if(keyboard)*keyboard=(PsoVirtualKeyboard){.layout=layout,.open=true}; }
static int keyboard_activate(PsoVirtualKeyboard *keyboard,PsoTextBuffer *buffer,PsoTextValidator validator,void *userdata)
{
    int key=keyboard->selected;if(key==30){keyboard->uppercase=!keyboard->uppercase;return 0;}
    if(key==31){keyboard->symbols=!keyboard->symbols;return 0;}
    if(key==32){pso_text_insert(buffer," ",validator,userdata);return 0;}
    if(key==33){pso_text_backspace(buffer);return 0;}
    if(key==34){keyboard->open=false;return 1;}
    if(key==35){keyboard->open=false;return -1;}
    const char *text=keyboard_key(keyboard,key);if(!*text)return 0;char letter[2]={text[0],0};
    if(keyboard->uppercase&&letter[0]>='a'&&letter[0]<='z')letter[0]=(char)(letter[0]-'a'+'A');
    pso_text_insert(buffer,letter,validator,userdata);return 0;
}
int pso_virtual_keyboard(Pso *p,SDL_Rect r,PsoVirtualKeyboard *keyboard,PsoTextBuffer *buffer,PsoTextValidator validator,void *userdata)
{
    if(!p||!keyboard||!buffer||!keyboard->open||r.w<200||r.h<120)return 0;
    int id=p->count++;pso_register_focusable(p,id);bool focus=p->enabled&&p->focus==id;
    if(focus){if(pso_has(p,PSO_LEFT)&&keyboard->selected%10) --keyboard->selected;if(pso_has(p,PSO_RIGHT)&&keyboard->selected%10<9&&keyboard->selected<35)++keyboard->selected;if(pso_has(p,PSO_UP)&&keyboard->selected>=10)keyboard->selected-=10;if(pso_has(p,PSO_DOWN)&&keyboard->selected<30)keyboard->selected+=10;p->actions&=~((1u<<PSO_LEFT)|(1u<<PSO_RIGHT)|(1u<<PSO_UP)|(1u<<PSO_DOWN));if(pso_has(p,PSO_BACK)){keyboard->open=false;p->actions&=~(1u<<PSO_BACK);return -1;}}
    pso_panel(p,r,"VIRTUAL KEYBOARD");int margin=18,columns=10,rows=4;int width=(r.w-2*margin)/columns,height=(r.h-2*margin-40)/rows;int result=0;
    for(int i=0;i<36;++i){int col=i%columns,row=i/columns;SDL_Rect key={r.x+margin+col*width,r.y+40+margin+row*height,width-4,height-4};bool hover=p->pointer_hover_valid&&hit(p,key,p->pointer_x,p->pointer_y);if(hover&&p->pointer_click){keyboard->selected=i;p->focus=id;focus=true;p->pointer_click=false;result=keyboard_activate(keyboard,buffer,validator,userdata);}bool active=focus&&i==keyboard->selected;if(active)pso_fill(p,key,(SDL_Color){34,107,117,120});else pso_fill(p,key,p->theme.track);pso_text_aligned(p,key,keyboard_key(keyboard,i),PSO_TEXT_CENTER);}
    if(focus&&pso_has(p,PSO_OK)){p->actions&=~(1u<<PSO_OK);result=keyboard_activate(keyboard,buffer,validator,userdata);}return result;
}
bool pso_slider(Pso *p,SDL_Rect r,const char *s,int *v,int lo,int hi){
 int id,old=*v;bool click=p->enabled&&p->pointer_click&&hit(p,r,p->pointer_x,p->pointer_y)&&p->open<0;
 bool focus=pso_row(p,r,s,&id);if(hi<=lo)return false;
 long long next=*v;int delta=wheel(p,r);if(delta){p->focus=id;next+=delta;}
 if(focus&&p->open<0){if(pso_has(p,PSO_LEFT))--next;if(pso_has(p,PSO_RIGHT))++next;}
 int bx=r.x+r.w/2,bw=r.w/2-120;
 bool track=bw>0&&p->pointer_x>=bx+p->dx&&p->pointer_x<=bx+p->dx+bw;
 if(click&&track)p->pointer_capture=id;
 if(p->pointer_down&&p->pointer_capture==id&&track)next=lo+(long long)(p->pointer_x-bx-p->dx)*(hi-lo)/bw;
 else if(click&&track)next=lo+(long long)(p->pointer_x-bx-p->dx)*(hi-lo)/bw;
 if(click)p->actions&=~(1u<<PSO_OK);
 *v=next<lo?lo:next>hi?hi:(int)next;char b[32];snprintf(b,sizeof b,"%d",*v);pso_text(p,r.x+r.w-96,r.y+6,b);pso_bar(p,(SDL_Rect){bx,r.y+16,bw,28},(float)(((double)*v-lo)/((double)hi-lo)),(SDL_Color){108,224,91,255});return old!=*v;
}
void pso_range_slider_init(PsoRangeSlider *slider){if(slider)slider->active_handle=0;}
bool pso_range_slider(Pso *p,SDL_Rect r,const char *s,PsoRangeSlider *slider,int *low,int *high,int lo,int hi){
 if(!p||!slider||!low||!high||hi<=lo)return false;
 if(*low<lo)*low=lo;
 if(*high>hi)*high=hi;
 if(*low>*high)*low=*high;
 int id,old_low=*low,old_high=*high;bool click=p->enabled&&p->pointer_click&&hit(p,r,p->pointer_x,p->pointer_y)&&p->open<0;
 bool focus=pso_row(p,r,s,&id);int bx=r.x+r.w/2,bw=r.w/2-120;if(bw<12)return false;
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
bool pso_choice(Pso *p,SDL_Rect r,const char *s,const char *const *items,int n,int *v){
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
 }else if(p->open<0){int delta=wheel(p,r);if(delta){p->focus=id;*v=((*v-delta)%n+n)%n;}if(focus&&pso_has(p,PSO_OK)){p->open=id;p->actions&=~(1u<<PSO_OK);}}
 pso_text(p,r.x+r.w/2,r.y+6,items[*v]);pso_text(p,r.x+r.w-44,r.y+6,p->open==id?"-":"+");
 if(p->open==id){p->popup.pending=true;p->popup.rect=pop;p->popup.items=items;p->popup.count=n;p->popup.selected=*v;}
 return old!=*v;
}

void pso_draw_deferred(Pso *p){
 if(!p||!p->popup.pending||!p->popup.items||p->popup.count<=0)return;
 SDL_Rect pop=p->popup.rect;pso_panel(p,pop,NULL);int hover=-1;
 for(int i=0;i<p->popup.count;i++){SDL_Rect line={pop.x+12,pop.y+16+i*64,pop.w-24,64};if(p->pointer_hover_valid&&hit(p,line,p->pointer_x,p->pointer_y))hover=i;}
 for(int i=0;i<p->popup.count;i++){SDL_Rect line={pop.x+12,pop.y+16+i*64,pop.w-24,64};bool active=i==(hover>=0?hover:p->popup.selected);if(active){pso_fill(p,line,(SDL_Color){34,107,117,65});pso_fill(p,(SDL_Rect){line.x,line.y+line.h-2,line.w,1},p->theme.inner);}pso_label(p,pop.x+24,line.y,p->popup.items[i],active?p->theme.selected:p->theme.text);}
}

void pso_separator(Pso *p,SDL_Rect r){pso_fill(p,(SDL_Rect){r.x,r.y,r.w,1},p->theme.inner);pso_fill(p,(SDL_Rect){r.x,r.y+1,r.w,1},p->theme.track);}
void pso_key_value(Pso *p,SDL_Rect r,const char *key,const char *value){int w=0;TTF_SizeUTF8(p->font,value,&w,NULL);pso_text(p,r.x,r.y,key);pso_text(p,r.x+r.w-w,r.y,value);}
bool pso_stepper(Pso *p,SDL_Rect r,const char *label,int *value,int lo,int hi,int step){
 int id,old=*value;bool click=p->enabled&&p->pointer_click&&p->open<0&&hit(p,r,p->pointer_x,p->pointer_y);bool focus=pso_row(p,r,label,&id);if(lo>hi||step<=0)return false;
 long long v=*value;int delta=wheel(p,r);if(delta){p->focus=id;v+=(long long)delta*step;}if(click){char oldbuf[64];int width=0;snprintf(oldbuf,sizeof oldbuf,"< %d >",*value);TTF_SizeUTF8(p->font,oldbuf,&width,NULL);int start=r.x+r.w-width-16+p->dx;if(p->pointer_x>=start)v+=p->pointer_x<start+width/2?-step:step;p->actions&=~(1u<<PSO_OK);}if(focus&&p->open<0){if(pso_has(p,PSO_LEFT))v-=step;if(pso_has(p,PSO_RIGHT))v+=step;}
 *value=v<lo?lo:v>hi?hi:(int)v;char buf[64];snprintf(buf,sizeof buf,"< %d >",*value);int w=0;TTF_SizeUTF8(p->font,buf,&w,NULL);pso_text(p,r.x+r.w-w-16,r.y+6,buf);return old!=*value;
}
bool pso_spinner(Pso *p,SDL_Rect r,const char *label,int *value,int lo,int hi,int step){
 if(!p||!value||lo>hi||step<=0||r.h<28)return false;int id,old=*value;bool focus=pso_row(p,r,label,&id);SDL_Rect up={r.x+r.w-64,r.y+4,52,(r.h-8)/2},down={r.x+r.w-64,r.y+4+(r.h-8)/2,52,r.h-4-(r.h-8)/2};long long next=*value;int delta=wheel(p,r);if(delta){p->focus=id;next+=(long long)delta*step;}if(focus&&p->open<0){if(pso_has(p,PSO_UP)||pso_has(p,PSO_RIGHT))next+=step;if(pso_has(p,PSO_DOWN)||pso_has(p,PSO_LEFT))next-=step;}if(p->enabled&&p->pointer_click&&p->open<0){if(hit(p,up,p->pointer_x,p->pointer_y)){next+=step;p->pointer_click=false;p->actions&=~(1u<<PSO_OK);}else if(hit(p,down,p->pointer_x,p->pointer_y)){next-=step;p->pointer_click=false;p->actions&=~(1u<<PSO_OK);}}*value=next<lo?lo:next>hi?hi:(int)next;char text[32];snprintf(text,sizeof text,"%d",*value);pso_text(p,r.x+r.w-124,r.y+6,text);pso_fill(p,up,p->theme.track);pso_fill(p,down,p->theme.track);pso_text_aligned(p,up,"^",PSO_TEXT_CENTER);pso_text_aligned(p,down,"v",PSO_TEXT_CENTER);return old!=*value;
}
void pso_get_theme(Pso *p,PsoTheme *out){if(p&&out)*out=p->theme;}
