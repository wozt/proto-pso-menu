#include "pso_text.h"
#include <SDL.h>
#include <stdlib.h>
#include <string.h>

static bool utf8_sequence(const char *s,size_t n,size_t *width)
{
    unsigned char c=(unsigned char)s[0];size_t need=0;
    if(c<0x80)need=1;else if(c>=0xc2&&c<=0xdf)need=2;else if(c>=0xe0&&c<=0xef)need=3;else if(c>=0xf0&&c<=0xf4)need=4;else return false;
    if(need>n)return false;
    for(size_t i=1;i<need;++i)if(((unsigned char)s[i]&0xc0)!=0x80)return false;
    if((c==0xe0&&(unsigned char)s[1]<0xa0)||(c==0xed&&(unsigned char)s[1]>=0xa0)||(c==0xf0&&(unsigned char)s[1]<0x90)||(c==0xf4&&(unsigned char)s[1]>=0x90))return false;
    *width=need;return true;
}
static bool valid_utf8(const char *s,size_t n)
{ for(size_t i=0;i<n;){size_t width;if(!utf8_sequence(s+i,n-i,&width))return false;i+=width;}return true; }
static size_t previous(const char *s,size_t offset)
{ if(!offset)return 0;--offset;while(offset&&((unsigned char)s[offset]&0xc0)==0x80)--offset;return offset; }
static size_t following(const char *s,size_t length,size_t offset)
{ if(offset>=length)return length;size_t width=1;return utf8_sequence(s+offset,length-offset,&width)?offset+width:length; }
static void clear_selection(PsoTextBuffer *b){b->anchor=b->cursor;}
static bool selected(const PsoTextBuffer *b,size_t *start,size_t *end)
{ if(!b||b->anchor==b->cursor)return false;*start=b->anchor<b->cursor?b->anchor:b->cursor;*end=b->anchor>b->cursor?b->anchor:b->cursor;return true; }
bool pso_text_buffer_init(PsoTextBuffer *b,char *storage,size_t capacity,size_t maximum)
{
    if(!b||!storage||capacity<1)return false;
    size_t length=0;while(length<capacity&&storage[length])++length;
    if(length==capacity||!valid_utf8(storage,length))return false;
    if(!maximum||maximum>=capacity)maximum=capacity-1;
    if(length>maximum)return false;
    *b=(PsoTextBuffer){storage,capacity,length,length,length,maximum};return true;
}
static bool replace(PsoTextBuffer *b,size_t start,size_t end,const char *text,size_t bytes,PsoTextValidator validator,void *userdata)
{
    if(!b||!text||start>end||end>b->length||bytes>b->maximum-(b->length-(end-start)))return false;
    char *original=malloc(b->length+1);if(!original)return false;size_t old_length=b->length,old_cursor=b->cursor,old_anchor=b->anchor;memcpy(original,b->data,b->length+1);
    memmove(b->data+start+bytes,b->data+end,b->length-end+1);memcpy(b->data+start,text,bytes);b->length=b->length-(end-start)+bytes;b->cursor=start+bytes;clear_selection(b);
    if(validator&&!validator(b->data,userdata)){memcpy(b->data,original,old_length+1);b->length=old_length;b->cursor=old_cursor;b->anchor=old_anchor;free(original);return false;}free(original);return true;
}
bool pso_text_buffer_set(PsoTextBuffer *b,const char *text,PsoTextValidator validator,void *userdata)
{
    if(!b||!text)return false;
    size_t length=strlen(text);if(length>b->maximum||!valid_utf8(text,length))return false;
    if(validator&&!validator(text,userdata))return false;
    memcpy(b->data,text,length+1);b->length=length;b->cursor=b->anchor=length;return true;
}
bool pso_text_insert(PsoTextBuffer *b,const char *text,PsoTextValidator validator,void *userdata)
{
    if(!b||!text)return false;
    size_t bytes=strlen(text);if(!valid_utf8(text,bytes))return false;size_t start,end;if(!selected(b,&start,&end))start=end=b->cursor;return replace(b,start,end,text,bytes,validator,userdata);
}
bool pso_text_backspace(PsoTextBuffer *b)
{ size_t start,end;if(!b)return false;if(!selected(b,&start,&end)){if(!b->cursor)return false;start=previous(b->data,b->cursor);end=b->cursor;}return replace(b,start,end,"",0,NULL,NULL); }
bool pso_text_delete(PsoTextBuffer *b)
{ size_t start,end;if(!b)return false;if(!selected(b,&start,&end)){if(b->cursor>=b->length)return false;start=b->cursor;end=following(b->data,b->length,b->cursor);}return replace(b,start,end,"",0,NULL,NULL); }
void pso_text_move(PsoTextBuffer *b,int characters,bool extend)
{
    if(!b)return;
    if(!extend&&b->cursor!=b->anchor){b->cursor=characters<0?(b->cursor<b->anchor?b->cursor:b->anchor):(b->cursor>b->anchor?b->cursor:b->anchor);clear_selection(b);return;}
    while(characters<0){b->cursor=previous(b->data,b->cursor);++characters;}while(characters>0){b->cursor=following(b->data,b->length,b->cursor);--characters;}if(!extend)clear_selection(b);
}
void pso_text_home(PsoTextBuffer *b,bool extend){if(b){b->cursor=0;if(!extend)clear_selection(b);}}
void pso_text_end(PsoTextBuffer *b,bool extend){if(b){b->cursor=b->length;if(!extend)clear_selection(b);}}
void pso_text_select_all(PsoTextBuffer *b){if(b){b->anchor=0;b->cursor=b->length;}}
bool pso_text_has_selection(const PsoTextBuffer *b){size_t start,end;return selected(b,&start,&end);}
bool pso_text_copy(const PsoTextBuffer *b)
{ size_t start,end;if(!selected(b,&start,&end))return false;char text[end-start+1];memcpy(text,b->data+start,end-start);text[end-start]=0;return SDL_SetClipboardText(text)==0; }
bool pso_text_cut(PsoTextBuffer *b){return pso_text_copy(b)&&pso_text_delete(b);}
bool pso_text_paste(PsoTextBuffer *b,PsoTextValidator validator,void *userdata)
{ char *text=SDL_GetClipboardText();if(!text)return false;bool ok=pso_text_insert(b,text,validator,userdata);SDL_free(text);return ok; }
bool pso_text_input_event(PsoTextBuffer *b,PsoTextComposition *composition,const SDL_Event *event,PsoTextValidator validator,void *userdata)
{
    if(!b||!event)return false;
    if(event->type==SDL_TEXTINPUT){if(composition)composition->active=false;return pso_text_insert(b,event->text.text,validator,userdata);}
    if(event->type==SDL_TEXTEDITING){
        if(composition){SDL_strlcpy(composition->text,event->edit.text,sizeof composition->text);composition->start=event->edit.start;composition->length=event->edit.length;composition->active=composition->text[0]!=0;}
        return true;
    }
    if(event->type!=SDL_KEYDOWN)return false;
    SDL_Keycode key=event->key.keysym.sym;SDL_Keymod mod=event->key.keysym.mod;bool extend=(mod&KMOD_SHIFT)!=0;
    if((mod&KMOD_CTRL)&&key==SDLK_a){pso_text_select_all(b);return true;}
    if((mod&KMOD_CTRL)&&key==SDLK_c)return pso_text_copy(b);
    if((mod&KMOD_CTRL)&&key==SDLK_x)return pso_text_cut(b);
    if((mod&KMOD_CTRL)&&key==SDLK_v)return pso_text_paste(b,validator,userdata);
    if(key==SDLK_BACKSPACE)return pso_text_backspace(b);
    if(key==SDLK_DELETE)return pso_text_delete(b);
    if(key==SDLK_LEFT){pso_text_move(b,-1,extend);return true;}
    if(key==SDLK_RIGHT){pso_text_move(b,1,extend);return true;}
    if(key==SDLK_HOME){pso_text_home(b,extend);return true;}
    if(key==SDLK_END){pso_text_end(b,extend);return true;}
    return false;
}
bool pso_text_validate_number(const char *text,void *userdata)
{
    (void)userdata;if(!text)return false;bool decimal=false,exponent=false,digit=false;
    for(size_t i=0;text[i];++i){
        unsigned char c=(unsigned char)text[i];
        if(c>='0'&&c<='9'){digit=true;continue;}
        if((c=='+'||c=='-')&&(i==0||text[i-1]=='e'||text[i-1]=='E'))continue;
        if(c=='.'&&!decimal&&!exponent){decimal=true;continue;}
        if((c=='e'||c=='E')&&digit&&!exponent){exponent=true;digit=false;continue;}
        return false;
    }
    return true;
}
