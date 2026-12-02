#include "psomenu.h"
#include <assert.h>
int main(void){
    for(int h=1;h<=16;++h)for(int ratio=50;ratio<=400;ratio+=25){
        PsoPanelMaterial m={h,ratio,34,100,24};
        assert(pso_material_gap(m)>=2);
        assert(pso_material_pitch(m)==h+pso_material_gap(m));
        assert(pso_material_pitch(m)>h);
    }
    PsoPanelMaterial m={3,100,34,100,24};
    assert(pso_material_pitch(m)==6);
    PsoLayout l;SDL_Rect r;
    pso_layout_init(&l,(SDL_Rect){76,380,680,392},56,0);
    for(int i=0;i<7;++i){assert(pso_layout_next(&l,&r));assert(r.y==380+i*56);assert(r.h==56);}
    assert(!pso_layout_next(&l,&r));
    pso_layout_init(&l,(SDL_Rect){0,0,10,30},10,5);
    assert(pso_layout_next(&l,&r)&&r.y==0);
    assert(pso_layout_next(&l,&r)&&r.y==15);
    assert(!pso_layout_next(&l,&r));
    PsoBoxLayout box={(SDL_Rect){0,0,100,100},{10,10,10,10},4,2,PSO_LAYOUT_GRID,PSO_ALIGN_STRETCH,PSO_ALIGN_STRETCH};
    assert(pso_box_child(&box,3,4,0,0,(SDL_Point){0,0},&r));
    assert(r.x==52&&r.y==52&&r.w==38&&r.h==38);
    int weights[]={1,3};box.kind=PSO_LAYOUT_HBOX;box.columns=0;box.spacing=0;
    assert(pso_box_child_weighted(&box,1,2,weights,(SDL_Point){0,0},&r));
    assert(r.x==30&&r.w==60&&r.h==80);
    PsoSizeConstraint constrained[] = {{{20,10},{40,30},{80,60},1},{{20,10},{50,40},{80,80},1}};
    box.kind=PSO_LAYOUT_HBOX;box.bounds=(SDL_Rect){0,0,120,40};box.padding=(PsoInsets){0};box.spacing=4;box.horizontal=PSO_ALIGN_STRETCH;box.vertical=PSO_ALIGN_STRETCH;
    assert(pso_box_child_constrained(&box,0,2,constrained,&r));assert(r.x==0&&r.w==53);
    assert(pso_box_child_constrained(&box,1,2,constrained,&r));assert(r.x==57&&r.w==63);
    PsoScroll scroll;pso_scroll_init(&scroll,400);pso_scroll_viewport(&scroll,100);
    assert(pso_scroll_maximum(&scroll)==300);pso_scroll_by(&scroll,80);assert(scroll.offset==80);
    pso_scroll_by(&scroll,999);assert(scroll.offset==300);pso_scroll_by(&scroll,-999);assert(scroll.offset==0);
    r=pso_scroll_content_rect((SDL_Rect){20,30,80,100},&scroll,false);
    assert(r.x==20&&r.y==30&&r.w==80&&r.h==400);
    pso_scroll_reveal(&scroll,180,30);assert(scroll.offset==110);
    pso_scroll_reveal(&scroll,20,30);assert(scroll.offset==20);
    assert(pso_responsive_columns(432,180,8,4)==2);assert(pso_responsive_columns(160,180,8,4)==1);
    /* The reusable layout API must fit portrait, ultrawide and conventional host canvases. */
    const SDL_Point sizes[]={{640,480},{720,1280},{1280,720},{1920,1080},{2560,1440},{3200,900}};
    for(int k=0;k<(int)SDL_arraysize(sizes);++k){
        PsoBoxLayout responsive={(SDL_Rect){0,0,sizes[k].x,sizes[k].y},{12,12,12,12},8,0,PSO_LAYOUT_GRID,PSO_ALIGN_STRETCH,PSO_ALIGN_STRETCH};
        responsive.columns=pso_responsive_columns(sizes[k].x-24,180,8,4);
        SDL_Rect placed[6];
        for(int i=0;i<6;++i){
            assert(pso_box_child(&responsive,i,6,0,0,(SDL_Point){0,0},&placed[i]));
            assert(placed[i].x>=12&&placed[i].y>=12&&placed[i].w>0&&placed[i].h>0);
            assert(placed[i].x+placed[i].w<=sizes[k].x-12&&placed[i].y+placed[i].h<=sizes[k].y-12);
            for(int j=0;j<i;++j)assert(!SDL_HasIntersection(&placed[i],&placed[j]));
        }
    }
    return 0;
}
