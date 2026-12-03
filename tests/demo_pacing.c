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
    const uint64_t frequency=1000000000u;
    assert(demo_frame_coarse_sleep_ms(frequency/30,frequency)==32);
    assert(demo_frame_coarse_sleep_ms(frequency/60,frequency)==15);
    assert(demo_frame_coarse_sleep_ms(frequency/120,frequency)==7);
    assert(demo_frame_coarse_sleep_ms(frequency/1000,frequency)==0);
    return 0;
}
