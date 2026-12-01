#ifndef PSO_RETRO_FX_H
#define PSO_RETRO_FX_H
#include <stdbool.h>
#include <stdint.h>
/* All values are integral UI units. No effects enabled by default. */
typedef struct {
    int bloom;
    int bloom_radius;
    int bloom_threshold;
    int halation;
    int persistence;
    int decay_ms;
    int ghost;
    int ghost_px;
    int noise;
    int grain;
    int noise_rate;
    int glow;
    int glow_speed;
    int glow_width;
    int sync;
    int sync_rate;
    int sync_px;
    int rgb;
    int rgb_x;
    int rgb_y;
    int bleed;
    int jitter;
    int jitter_px;
    int jitter_ms;
    int jitter_rate;
    int flicker;
    int flicker_rate;
    int ambient;
    int reflection;
    int reflection_size;
    int mask;
    int mask_type;
    int mask_pitch;
    int interlace;
    int roll;
    int roll_speed;
    int breathing;
    int dropout;
    int dropout_rate;
    int quality;
    uint32_t power_start;
    bool power_cycle;
} PsoRetroFx;
void pso_retro_defaults(PsoRetroFx *fx);
void pso_retro_normalize(PsoRetroFx *fx);
bool pso_retro_active(const PsoRetroFx *fx);
#endif
