#include "internal.h"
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
