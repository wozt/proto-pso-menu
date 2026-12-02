#include "../demo/frame_pacing.h"
#include <assert.h>

int main(void)
{
    assert(demo_frame_limit_target_for(0,false)==30);
    assert(demo_frame_limit_target_for(1,false)==60);
    assert(demo_frame_limit_target_for(2,false)==120);
    assert(demo_frame_limit_target_for(3,false)==0);
    assert(demo_frame_limit_target_for(4,true)==0);
    assert(demo_frame_limit_target_for(4,false)==60);
    assert(demo_frame_limit_target_for(-1,false)==0);
    return 0;
}
