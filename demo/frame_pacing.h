#ifndef PSO_DEMO_FRAME_PACING_H
#define PSO_DEMO_FRAME_PACING_H

#include <stdbool.h>
#include <stdint.h>

/* Demo-only frame-limit values persisted in pso-demo-preferences-v1. */
static inline int demo_frame_limit_target_for(int frame_limit,bool vsync_active)
{
    static const int targets[]={30,60,120};
    if(frame_limit>=0&&frame_limit<3)return targets[frame_limit];
    /* A VSync request that cannot be installed remains usable at 60 FPS. */
    if(frame_limit==4&&!vsync_active)return 60;
    return 0;
}

/* Leave the final two milliseconds to the high-resolution counter. SDL_Delay
 * commonly rounds a one-millisecond request up, which made the former limiter
 * miss all three targets by roughly one frame every second. */
static inline uint32_t demo_frame_coarse_sleep_ms(uint64_t remaining,uint64_t frequency)
{
    if(!frequency)return 0;
    uint64_t milliseconds=remaining*1000u/frequency;
    return milliseconds>2u?(uint32_t)(milliseconds-1u):0;
}

#endif
