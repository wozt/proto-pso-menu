#include "pso_retro_fx.h"
#include <string.h>
void pso_retro_defaults(PsoRetroFx *f) {
    if (!f) return;
    memset(f,0,sizeof *f);
    f->bloom_radius=8;
    f->bloom_threshold=60;
    f->decay_ms=350;
    f->ghost_px=6;
    f->grain=1;
    f->noise_rate=30;
    f->glow_speed=5;
    f->glow_width=6;
    f->sync_rate=5;
    f->sync_px=6;
    f->rgb_x=2;
    f->jitter_px=1;
    f->jitter_ms=30;
    f->jitter_rate=12;
    f->flicker_rate=7;
    f->reflection_size=40;
    f->mask_pitch=3;
    f->roll_speed=5;
    f->dropout_rate=5;
    f->quality=4;
 }
static int clampi(int v,int lo,int hi){return v<lo?lo:v>hi?hi:v;}
void pso_retro_normalize(PsoRetroFx *f){
    if (!f) return;
    f->bloom=clampi(f->bloom,0,100);
    f->bloom_radius=clampi(f->bloom_radius,1,32);
    f->bloom_threshold=clampi(f->bloom_threshold,0,100);
    f->halation=clampi(f->halation,0,100);
    f->persistence=clampi(f->persistence,0,100);
    f->decay_ms=clampi(f->decay_ms,50,2000);
    f->ghost=clampi(f->ghost,0,100);
    f->ghost_px=clampi(f->ghost_px,1,40);
    f->noise=clampi(f->noise,0,100);
    f->grain=clampi(f->grain,1,8);
    f->noise_rate=clampi(f->noise_rate,1,60);
    f->glow=clampi(f->glow,0,100);
    f->glow_speed=clampi(f->glow_speed,1,40);
    f->glow_width=clampi(f->glow_width,1,30);
    f->sync=clampi(f->sync,0,100);
    f->sync_rate=clampi(f->sync_rate,1,50);
    f->sync_px=clampi(f->sync_px,1,30);
    f->rgb=clampi(f->rgb,0,100);
    f->rgb_x=clampi(f->rgb_x,0,12);
    f->rgb_y=clampi(f->rgb_y,0,12);
    f->bleed=clampi(f->bleed,0,100);
    f->jitter=clampi(f->jitter,0,100);
    f->jitter_px=clampi(f->jitter_px,1,12);
    f->jitter_ms=clampi(f->jitter_ms,10,200);
    f->jitter_rate=clampi(f->jitter_rate,2,30);
    f->flicker=clampi(f->flicker,0,10);
    f->flicker_rate=clampi(f->flicker_rate,1,30);
    f->ambient=clampi(f->ambient,0,100);
    f->reflection=clampi(f->reflection,0,100);
    f->reflection_size=clampi(f->reflection_size,5,100);
    f->mask=clampi(f->mask,0,100);
    f->mask_type=clampi(f->mask_type,0,3);
    f->mask_pitch=clampi(f->mask_pitch,2,12);
    f->interlace=clampi(f->interlace,0,100);
    f->roll=clampi(f->roll,0,100);
    f->roll_speed=clampi(f->roll_speed,1,40);
    f->breathing=clampi(f->breathing,0,100);
    f->dropout=clampi(f->dropout,0,100);
    f->dropout_rate=clampi(f->dropout_rate,1,50);
    f->quality=clampi(f->quality,2,8);
 }
bool pso_retro_active(const PsoRetroFx *f){return f && (f->power_cycle || f->bloom>0 || f->halation>0 || f->persistence>0 || f->ghost>0 || f->noise>0 || f->glow>0 || f->sync>0 || f->rgb>0 || f->bleed>0 || f->jitter>0 || f->flicker>0 || f->ambient>0 || f->reflection>0 || f->mask>0 || f->interlace>0 || f->roll>0 || f->breathing>0 || f->dropout>0);}
