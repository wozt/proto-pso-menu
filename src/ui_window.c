#include "internal.h"
#include "pso_window.h"

enum { GRAB_NONE, GRAB_MOVE, GRAB_L, GRAB_R, GRAB_T, GRAB_B, GRAB_TL, GRAB_TR, GRAB_BL, GRAB_BR };
static bool contains(SDL_Rect r,int x,int y){return x>=r.x&&y>=r.y&&x<r.x+r.w&&y<r.y+r.h;}
static int hit(PsoWindow *w,int x,int y){SDL_Rect r=w->bounds;int e=12;bool l=x<r.x+e,rr=x>=r.x+r.w-e,t=y<r.y+e,b=y>=r.y+r.h-e;if(l&&t)return GRAB_TL;if(rr&&t)return GRAB_TR;if(l&&b)return GRAB_BL;if(rr&&b)return GRAB_BR;if(l)return GRAB_L;if(rr)return GRAB_R;if(t)return GRAB_T;if(b)return GRAB_B;if(contains((SDL_Rect){r.x+e,r.y+e,r.w-2*e,44},x,y))return GRAB_MOVE;return GRAB_NONE;}
static PsoCursor cursor_for(int grab){if(grab==GRAB_MOVE)return PSO_CURSOR_MOVE;if(grab==GRAB_L||grab==GRAB_R)return PSO_CURSOR_RESIZE_H;if(grab==GRAB_T||grab==GRAB_B)return PSO_CURSOR_RESIZE_V;if(grab==GRAB_TL||grab==GRAB_BR)return PSO_CURSOR_RESIZE_NWSE;if(grab)return PSO_CURSOR_RESIZE_NESW;return PSO_CURSOR_ARROW;}
void pso_window_init(PsoWindow *w,SDL_Rect b,SDL_Point minimum){if(w)*w=(PsoWindow){.bounds=b,.minimum={minimum.x<120?120:minimum.x,minimum.y<96?96:minimum.y},.cursor=PSO_CURSOR_ARROW};}
bool pso_window_begin(Pso *p,PsoWindow *w,SDL_Rect viewport,const char *title,SDL_Rect *content){if(!p||!w||viewport.w<1||viewport.h<1)return false;int over=p->pointer_hover_valid?hit(w,p->pointer_x,p->pointer_y):GRAB_NONE;if(p->pointer_click&&over){w->grab=over;w->grab_offset=(SDL_Point){p->pointer_x-w->bounds.x,p->pointer_y-w->bounds.y};w->dragging=true;p->pointer_click=false;}if(w->dragging&&p->pointer_down){SDL_Rect old=w->bounds;int x=p->pointer_x,y=p->pointer_y;if(w->grab==GRAB_MOVE){w->bounds.x=x-w->grab_offset.x;w->bounds.y=y-w->grab_offset.y;}else{if(w->grab==GRAB_L||w->grab==GRAB_TL||w->grab==GRAB_BL){int right=w->bounds.x+w->bounds.w;w->bounds.x=x;w->bounds.w=right-x;}if(w->grab==GRAB_R||w->grab==GRAB_TR||w->grab==GRAB_BR)w->bounds.w=x-w->bounds.x;if(w->grab==GRAB_T||w->grab==GRAB_TL||w->grab==GRAB_TR){int bottom=w->bounds.y+w->bounds.h;w->bounds.y=y;w->bounds.h=bottom-y;}if(w->grab==GRAB_B||w->grab==GRAB_BL||w->grab==GRAB_BR)w->bounds.h=y-w->bounds.y;}if(w->bounds.w<w->minimum.x)w->bounds.w=w->minimum.x;if(w->bounds.h<w->minimum.y)w->bounds.h=w->minimum.y;if(w->bounds.w>viewport.w)w->bounds.w=viewport.w;if(w->bounds.h>viewport.h)w->bounds.h=viewport.h;if(w->bounds.x<viewport.x)w->bounds.x=viewport.x;if(w->bounds.y<viewport.y)w->bounds.y=viewport.y;if(w->bounds.x+w->bounds.w>viewport.x+viewport.w)w->bounds.x=viewport.x+viewport.w-w->bounds.w;if(w->bounds.y+w->bounds.h>viewport.y+viewport.h)w->bounds.y=viewport.y+viewport.h-w->bounds.h;w->cursor=cursor_for(w->grab);if(old.x!=w->bounds.x||old.y!=w->bounds.y||old.w!=w->bounds.w||old.h!=w->bounds.h)p->pointer_capture=-1;}else if(w->dragging){w->dragging=false;w->grab=GRAB_NONE;w->cursor=cursor_for(over);}else w->cursor=cursor_for(over);pso_panel_variant(p,w->bounds,title,true);if(content)*content=(SDL_Rect){w->bounds.x+24,w->bounds.y+68,w->bounds.w-48,w->bounds.h-92};return w->dragging;}
static void cursor_dot(Pso *p,int x,int y,SDL_Color color){
    pso_fill(p,(SDL_Rect){x,y,2,2},color);
}

static void cursor_line(Pso *p,SDL_Point a,SDL_Point b,SDL_Color color){
    int dx=abs(b.x-a.x),sx=a.x<b.x?1:-1;
    int dy=-abs(b.y-a.y),sy=a.y<b.y?1:-1;
    int error=dx+dy;
    for(;;){
        cursor_dot(p,a.x,a.y,color);
        if(a.x==b.x&&a.y==b.y)break;
        int twice=2*error;
        if(twice>=dy){error+=dy;a.x+=sx;}
        if(twice<=dx){error+=dx;a.y+=sy;}
    }
}

static void cursor_polyline(Pso *p,const SDL_Point *points,int count,SDL_Color color){
    for(int i=1;i<count;i++)cursor_line(p,points[i-1],points[i],color);
}

static void cursor_arrow(Pso *p,SDL_Point q,SDL_Color edge,SDL_Color fill,SDL_Color shadow){
    /* Hotspot is q.  The filled silhouette fixes the former dotted cursor,
     * while the dark outline keeps it readable above every bundled theme. */
    const SDL_Point outline[]={
        {q.x+1,q.y+1},{q.x+1,q.y+29},{q.x+9,q.y+21},{q.x+15,q.y+32},
        {q.x+21,q.y+29},{q.x+15,q.y+18},{q.x+28,q.y+18},{q.x+1,q.y+1}
    };
    const SDL_Point inner[]={
        {q.x+4,q.y+5},{q.x+4,q.y+22},{q.x+9,q.y+17},{q.x+16,q.y+28},
        {q.x+17,q.y+27},{q.x+10,q.y+14},{q.x+22,q.y+14},{q.x+4,q.y+5}
    };
    for(int y=3;y<=27;y++){
        int width=y<15?(y*3)/4:(27-y)/2+5;
        if(width>0)pso_fill(p,(SDL_Rect){q.x+2,q.y+y,width,1},shadow);
    }
    cursor_polyline(p,outline,(int)SDL_arraysize(outline),edge);
    cursor_polyline(p,inner,(int)SDL_arraysize(inner),fill);
    cursor_dot(p,q.x+5,q.y+8,fill);
}

static void cursor_resize(Pso *p,SDL_Point q,PsoCursor cursor,SDL_Color edge,SDL_Color fill){
    SDL_Point a={q.x-12,q.y},b={q.x+12,q.y},c={q.x,q.y-12},d={q.x,q.y+12};
    if(cursor==PSO_CURSOR_RESIZE_V){a=c;b=d;}
    else if(cursor==PSO_CURSOR_RESIZE_NWSE){a=(SDL_Point){q.x-10,q.y-10};b=(SDL_Point){q.x+10,q.y+10};}
    else if(cursor==PSO_CURSOR_RESIZE_NESW){a=(SDL_Point){q.x-10,q.y+10};b=(SDL_Point){q.x+10,q.y-10};}
    cursor_line(p,a,b,edge);
    cursor_dot(p,a.x,a.y,fill);cursor_dot(p,b.x,b.y,fill);
    if(cursor==PSO_CURSOR_RESIZE_H){cursor_line(p,(SDL_Point){a.x+5,a.y-4},a,fill);cursor_line(p,(SDL_Point){a.x+5,a.y+4},a,fill);cursor_line(p,(SDL_Point){b.x-5,b.y-4},b,fill);cursor_line(p,(SDL_Point){b.x-5,b.y+4},b,fill);}
    else if(cursor==PSO_CURSOR_RESIZE_V){cursor_line(p,(SDL_Point){a.x-4,a.y+5},a,fill);cursor_line(p,(SDL_Point){a.x+4,a.y+5},a,fill);cursor_line(p,(SDL_Point){b.x-4,b.y-5},b,fill);cursor_line(p,(SDL_Point){b.x+4,b.y-5},b,fill);}
}

void pso_cursor_draw(Pso *p,SDL_Point q,PsoCursor c){
    if(!p)return;
    SDL_Color edge=p->theme.edge,fill=p->theme.selected,shadow={1,8,13,230};
    if(c==PSO_CURSOR_ARROW){cursor_arrow(p,q,edge,fill,shadow);return;}
    if(c==PSO_CURSOR_MOVE){
        cursor_line(p,(SDL_Point){q.x-12,q.y},(SDL_Point){q.x+12,q.y},edge);
        cursor_line(p,(SDL_Point){q.x,q.y-12},(SDL_Point){q.x,q.y+12},edge);
        cursor_dot(p,q.x,q.y,fill);return;
    }
    cursor_resize(p,q,c,edge,fill);
}
