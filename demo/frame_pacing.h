#ifndef PSO_DEMO_FRAME_PACING_H
#define PSO_DEMO_FRAME_PACING_H

#include <stdbool.h>

/* Demo-only frame-limit values persisted in pso-demo-preferences-v1. */
static inline int demo_frame_limit_target_for(int frame_limit,bool vsync_active)
{
    static const int targets[]={30,60,120};
    if(frame_limit>=0&&frame_limit<3)return targets[frame_limit];
    /* A VSync request that cannot be installed remains usable at 60 FPS. */
    if(frame_limit==4&&!vsync_active)return 60;
    return 0;
}

#endif
