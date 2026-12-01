#include "pso_retro_fx.h"
#include <assert.h>
int main(void){PsoRetroFx f;pso_retro_defaults(&f);assert(!pso_retro_active(&f));assert(f.quality==4);f.bloom=50;assert(pso_retro_active(&f));f.bloom=500;f.quality=0;f.decay_ms=-1;pso_retro_normalize(&f);assert(f.bloom==100&&f.quality==2&&f.decay_ms==50);pso_retro_defaults(&f);assert(!pso_retro_active(&f));return 0;}
