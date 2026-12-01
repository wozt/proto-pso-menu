#include "../demo/cyber_math.h"
#include <assert.h>
int main(void){
    CyberPhase p=cyber_phase(.79,80,2);assert(p.alpha==1&&p.next==0);
    p=cyber_phase(.845,80,2);assert(fabsf(p.alpha-.5f)<.001f&&p.next==0);
    p=cyber_phase(.90,80,2);assert(p.alpha==0);
    p=cyber_phase(.955,80,2);assert(fabsf(p.alpha-.5f)<.001f&&p.next==1);
    p=cyber_phase(.999999,80,2);assert(p.alpha>.999f&&p.next==1);
    float x,y;cyber_project_xy(960,540,65,&x,&y);assert(x==960&&y==540);
    cyber_project_xy(640,320,0,&x,&y);assert(x==640&&y==320);
    cyber_project_xy(1920,1080,65,&x,&y);assert(x>1920&&y>1080);
    assert(fabsf(cyber_visibility(960,540,12)-.12f)<.001f);
    assert(cyber_visibility(1920,1080,12)==1);
    return 0;
}
