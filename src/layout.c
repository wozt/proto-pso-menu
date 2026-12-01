#include "internal.h"
#include "pso_layout.h"
#include <limits.h>

static int clamp_int(int v, int lo, int hi) { return v<lo?lo:v>hi?hi:v; }
static PsoPanelMaterial normalize(PsoPanelMaterial m)
{
    m.thickness=clamp_int(m.thickness,1,16);
    m.gap_percent=clamp_int(m.gap_percent,50,400);
    m.contrast_percent=clamp_int(m.contrast_percent,0,100);
    m.gradient_percent=clamp_int(m.gradient_percent,0,100);
    m.radius=clamp_int(m.radius,0,60);
    return m;
}
void pso_panel_material(Pso *p, PsoPanelMaterial material)
{
    if(p){p->material=normalize(material);p->material_set=true;}
}
void pso_panel_material_reset(Pso *p) { if(p)p->material_set=false; }
int pso_material_gap(PsoPanelMaterial material)
{
    PsoPanelMaterial m=normalize(material);
    int gap=(m.thickness*m.gap_percent+50)/100;
    return gap<2?2:gap;
}
int pso_material_pitch(PsoPanelMaterial material)
{
    return normalize(material).thickness+pso_material_gap(material);
}
void pso_layout_init(PsoLayout *l,SDL_Rect bounds,int row_height,int gap)
{
    if(l)*l=(PsoLayout){bounds,row_height,gap<0?0:gap,0};
}
bool pso_layout_next(PsoLayout *l,SDL_Rect *row)
{
    if(!l||!row||l->row_height<=0||l->bounds.w<=0||l->bounds.h<=0||l->cursor<0)return false;
    long long end=(long long)l->cursor+l->row_height;
    long long y=(long long)l->bounds.y+l->cursor;
    if(end>l->bounds.h||y>INT_MAX||y<INT_MIN)return false;
    *row=(SDL_Rect){l->bounds.x,(int)y,l->bounds.w,l->row_height};
    long long next=end+l->gap;
    l->cursor=next>INT_MAX?INT_MAX:(int)next;
    return true;
}

SDL_Rect pso_rect_inset(SDL_Rect r,PsoInsets i)
{
    long long x=(long long)r.x+i.left,y=(long long)r.y+i.top;
    long long w=(long long)r.w-i.left-i.right,h=(long long)r.h-i.top-i.bottom;
    if(x>INT_MAX)x=INT_MAX;
    if(x<INT_MIN)x=INT_MIN;
    if(y>INT_MAX)y=INT_MAX;
    if(y<INT_MIN)y=INT_MIN;
    return (SDL_Rect){(int)x,(int)y,w>0&&w<INT_MAX?(int)w:0,h>0&&h<INT_MAX?(int)h:0};
}
static int align_value(int start,int span,int size,PsoAlign a)
{ return a==PSO_ALIGN_END?start+span-size:a==PSO_ALIGN_CENTER?start+(span-size)/2:start; }
bool pso_box_child(const PsoBoxLayout *l,int index,int count,int weight,int total,SDL_Point preferred,SDL_Rect *out)
{
    if(!l||!out||index<0||index>=count||count<=0||l->spacing<0)return false;
    SDL_Rect b=pso_rect_inset(l->bounds,l->padding);if(b.w<=0||b.h<=0)return false;
    if(l->kind==PSO_LAYOUT_OVERLAY){*out=b;return true;}
    int columns=l->kind==PSO_LAYOUT_GRID?(l->columns>0?l->columns:1):l->kind==PSO_LAYOUT_HBOX?count:1;
    int rows=(count+columns-1)/columns;
    long long usable_w=(long long)b.w-(columns-1)*l->spacing,usable_h=(long long)b.h-(rows-1)*l->spacing;
    if(usable_w<0||usable_h<0)return false;
    int col=index%columns,row=index/columns;
    int cell_w=(int)(usable_w/columns),cell_h=(int)(usable_h/rows);
    SDL_Rect cell={b.x+col*(cell_w+l->spacing),b.y+row*(cell_h+l->spacing),cell_w,cell_h};
    (void)weight;(void)total;
    int w=l->horizontal==PSO_ALIGN_STRETCH?cell.w:(preferred.x<cell.w?preferred.x:cell.w);
    int h=l->vertical==PSO_ALIGN_STRETCH?cell.h:(preferred.y<cell.h?preferred.y:cell.h);
    *out=(SDL_Rect){align_value(cell.x,cell.w,w,l->horizontal),align_value(cell.y,cell.h,h,l->vertical),w,h};
    return true;
}
bool pso_box_child_weighted(const PsoBoxLayout *l,int index,int count,const int *weights,SDL_Point preferred,SDL_Rect *out)
{
    if(!l||!weights||index<0||index>=count||count<=0)return false;
    if(l->kind!=PSO_LAYOUT_VBOX&&l->kind!=PSO_LAYOUT_HBOX)return pso_box_child(l,index,count,0,0,preferred,out);
    SDL_Rect b=pso_rect_inset(l->bounds,l->padding);if(b.w<=0||b.h<=0||l->spacing<0)return false;
    long long shares=0;for(int i=0;i<count;++i){if(weights[i]<0)return false;shares+=weights[i];}
    if(shares<=0)return false;
    long long available=(l->kind==PSO_LAYOUT_VBOX?b.h:b.w)-(long long)(count-1)*l->spacing;
    if(available<0)return false;
    long long before=0;for(int i=0;i<index;++i)before+=weights[i];
    int size=(int)(available*weights[index]/shares),offset=(int)(available*before/shares)+index*l->spacing;
    SDL_Rect cell=l->kind==PSO_LAYOUT_VBOX?(SDL_Rect){b.x,b.y+offset,b.w,size}:(SDL_Rect){b.x+offset,b.y,size,b.h};
    int w=l->horizontal==PSO_ALIGN_STRETCH?cell.w:(preferred.x<cell.w?preferred.x:cell.w);
    int h=l->vertical==PSO_ALIGN_STRETCH?cell.h:(preferred.y<cell.h?preferred.y:cell.h);
    *out=(SDL_Rect){align_value(cell.x,cell.w,w,l->horizontal),align_value(cell.y,cell.h,h,l->vertical),w,h};return true;
}
static int bounded_dimension(int value,int minimum,int maximum)
{ if(value<minimum)value=minimum;return maximum>=0&&value>maximum?maximum:value; }
bool pso_box_child_constrained(const PsoBoxLayout *l,int index,int count,const PsoSizeConstraint *c,SDL_Rect *out)
{
 if(!l||!c||!out||index<0||index>=count||count<=0||l->spacing<0)return false;
 if(l->kind!=PSO_LAYOUT_VBOX&&l->kind!=PSO_LAYOUT_HBOX)return pso_box_child(l,index,count,0,0,c[index].preferred,out);
 SDL_Rect b=pso_rect_inset(l->bounds,l->padding);if(b.w<=0||b.h<=0)return false;
 int available=(l->kind==PSO_LAYOUT_VBOX?b.h:b.w)-(count-1)*l->spacing;if(available<0)return false;
 int sizes[count],minimum_total=0;
 for(int i=0;i<count;++i){int minimum=l->kind==PSO_LAYOUT_VBOX?c[i].minimum.y:c[i].minimum.x;minimum=minimum<0?0:minimum;sizes[i]=minimum;minimum_total+=minimum;}
 if(minimum_total>available){for(int i=0;i<count;++i)sizes[i]=(int)((long long)sizes[i]*available/minimum_total);}
 else {int extra=available-minimum_total;for(int pass=0;pass<2&&extra;++pass){bool progressed=true;while(extra&&progressed){progressed=false;for(int i=0;i<count&&extra;++i){int preferred=l->kind==PSO_LAYOUT_VBOX?c[i].preferred.y:c[i].preferred.x;int maximum=l->kind==PSO_LAYOUT_VBOX?c[i].maximum.y:c[i].maximum.x;int target=pass?maximum:preferred;if(target<0)target=available;int repeats=pass?(c[i].grow>0?c[i].grow:0):1;for(int j=0;j<repeats&&extra&&sizes[i]<target;++j){++sizes[i];--extra;progressed=true;}}}}}
 int offset=0;for(int i=0;i<index;++i)offset+=sizes[i]+l->spacing;
 SDL_Rect cell=l->kind==PSO_LAYOUT_VBOX?(SDL_Rect){b.x,b.y+offset,b.w,sizes[index]}:(SDL_Rect){b.x+offset,b.y,sizes[index],b.h};
 int minimum_cross=l->kind==PSO_LAYOUT_VBOX?c[index].minimum.x:c[index].minimum.y,preferred_cross=l->kind==PSO_LAYOUT_VBOX?c[index].preferred.x:c[index].preferred.y,maximum_cross=l->kind==PSO_LAYOUT_VBOX?c[index].maximum.x:c[index].maximum.y;
 int cross=bounded_dimension(preferred_cross,minimum_cross<0?0:minimum_cross,maximum_cross);int span=l->kind==PSO_LAYOUT_VBOX?cell.w:cell.h;if(cross>span)cross=span;
 if(l->kind==PSO_LAYOUT_VBOX){int width=l->horizontal==PSO_ALIGN_STRETCH?cell.w:cross;*out=(SDL_Rect){align_value(cell.x,cell.w,width,l->horizontal),cell.y,width,cell.h};}
 else {int height=l->vertical==PSO_ALIGN_STRETCH?cell.h:cross;*out=(SDL_Rect){cell.x,align_value(cell.y,cell.h,height,l->vertical),cell.w,height};}
 return true;
}
static int scroll_maximum(const PsoScroll *scroll)
{
    if(!scroll||scroll->content_extent<=scroll->viewport_extent)return 0;
    long long maximum=(long long)scroll->content_extent-scroll->viewport_extent;
    return maximum>INT_MAX?INT_MAX:(int)maximum;
}
void pso_scroll_init(PsoScroll *scroll,int content_extent)
{
    if(!scroll)return;
    scroll->offset=0;scroll->content_extent=content_extent>0?content_extent:0;scroll->viewport_extent=0;
}
void pso_scroll_viewport(PsoScroll *scroll,int viewport_extent)
{
    if(!scroll)return;
    scroll->viewport_extent=viewport_extent>0?viewport_extent:0;
    int maximum=scroll_maximum(scroll);if(scroll->offset>maximum)scroll->offset=maximum;
}
int pso_scroll_maximum(const PsoScroll *scroll){return scroll_maximum(scroll);}
void pso_scroll_by(PsoScroll *scroll,int amount)
{
    if(!scroll)return;
    long long offset=(long long)scroll->offset+amount;
    int maximum=scroll_maximum(scroll);
    scroll->offset=offset<0?0:offset>maximum?maximum:(int)offset;
}
SDL_Rect pso_scroll_content_rect(SDL_Rect viewport,const PsoScroll *scroll,bool horizontal)
{
    if(!scroll)return (SDL_Rect){0,0,0,0};
    if(horizontal)return (SDL_Rect){viewport.x-scroll->offset,viewport.y,scroll->content_extent,viewport.h};
    return (SDL_Rect){viewport.x,viewport.y-scroll->offset,viewport.w,scroll->content_extent};
}

void pso_scroll_reveal(PsoScroll *s,int start,int extent){
 if(!s||extent<=0||s->viewport_extent<=0)return;
 long long target=s->offset;
 if(start<s->offset||extent>s->viewport_extent)target=start;
 else if((long long)start+extent>(long long)s->offset+s->viewport_extent)target=(long long)start+extent-s->viewport_extent;
 int max=pso_scroll_maximum(s);s->offset=target<0?0:target>max?max:(int)target;
}
int pso_responsive_columns(int width,int minimum,int gap,int maximum){
 if(width<=0||minimum<=0||gap<0||maximum<1)return 0;
 long long n=((long long)width+gap)/((long long)minimum+gap);return n<1?1:n>maximum?maximum:(int)n;
}
