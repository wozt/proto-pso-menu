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
    return 0;
}
