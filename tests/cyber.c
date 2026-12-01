#include "../demo/cyber_math.h"
#include <assert.h>
int main(void){
    CyberPhase p=cyber_phase(.79,80,2);assert(p.alpha==1&&p.next==0);
    p=cyber_phase(.845,80,2);assert(fabsf(p.alpha-.5f)<.001f&&p.next==0);
    p=cyber_phase(.90,80,2);assert(p.alpha==0);
    p=cyber_phase(.955,80,2);assert(fabsf(p.alpha-.5f)<.001f&&p.next==1);
    p=cyber_phase(.999999,80,2);assert(p.alpha>.999f&&p.next==1);
    float x,y;cyber_project_xy(960,540,-65,&x,&y);assert(x==960&&y==540);
    cyber_project_xy(640,320,0,&x,&y);assert(x==640&&y==320);
    /* Concave spacing expands toward the edge; convex spacing contracts. */
    cyber_project_xy(970,540,-100,&x,&y);float concave_near=x-960;
    cyber_project_xy(1910,540,-100,&x,&y);float concave_edge=x-960;
    assert(concave_edge/950.f>concave_near/10.f);
    cyber_project_xy(1910,1070,100,&x,&y);assert(x<1910&&y<1070);
    /* The radial projection is symmetric and remains locally non-inverted. */
    cyber_project_xy(640,320,-65,&x,&y);float lx=x,ly=y;
    cyber_project_xy(1280,760,-65,&x,&y);assert(fabsf((lx-960)+(x-960))<.01f);
    assert(fabsf((ly-540)+(y-540))<.01f);
    float xx,xy,yx,yy;cyber_project_basis(1280,540,-100,&xx,&xy,&yx,&yy);
    assert(xx>0&&yy>0&&xx*yy-xy*yx>0);
    cyber_project_basis(1280,760,100,&xx,&xy,&yx,&yy);
    assert(xx*yy-xy*yx>0);
    /* A glyph centre lies on every second grid intersection in both axes. */
    assert(cyber_grid_pitch(32)==16.f);
    assert(cyber_glyph_coordinate(0,3,32)/cyber_grid_pitch(32)==8.f);
    assert(fabsf(cyber_visibility(960,540,12)-.12f)<.001f);
    assert(cyber_visibility(1920,1080,12)==1);
    return 0;
}
