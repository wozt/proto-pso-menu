#include "pso_config.h"
#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { const char *name; size_t offset; int lo, hi; } Field;
#define FIELD(name, lo, hi) { #name, offsetof(PsoConfig, name), lo, hi }
static const Field fields[] = {
    FIELD(opacity,0,100), FIELD(red,0,255), FIELD(green,0,255), FIELD(blue,0,255),
    FIELD(thickness,1,16), FIELD(gap,50,400), FIELD(contrast,0,100), FIELD(gradient,0,100), FIELD(radius,0,60),
    FIELD(scan,0,150), FIELD(mask,0,100), FIELD(jitter,0,100), FIELD(cross,0,100), FIELD(frequency,25,200),
    FIELD(softness,0,100), FIELD(lines,120,540), FIELD(sharpness,0,100), FIELD(warp_x,0,800), FIELD(warp_y,0,1000),
    FIELD(vignette,0,100), FIELD(corner,0,200), FIELD(gamma,50,200), FIELD(phosphor,0,100), FIELD(compensation,0,100), FIELD(flicker,0,3),
    FIELD(fx.bloom,0,100), FIELD(fx.bloom_radius,1,32), FIELD(fx.bloom_threshold,0,100), FIELD(fx.halation,0,100),
    FIELD(fx.persistence,0,100), FIELD(fx.decay_ms,50,2000), FIELD(fx.ghost,0,100), FIELD(fx.ghost_px,1,40),
    FIELD(fx.noise,0,100), FIELD(fx.grain,1,8), FIELD(fx.noise_rate,1,60), FIELD(fx.glow,0,100), FIELD(fx.glow_speed,1,40),
    FIELD(fx.glow_width,1,30), FIELD(fx.sync,0,100), FIELD(fx.sync_rate,1,50), FIELD(fx.sync_px,1,30), FIELD(fx.rgb,0,100),
    FIELD(fx.rgb_x,0,12), FIELD(fx.rgb_y,0,12), FIELD(fx.bleed,0,100), FIELD(fx.jitter,0,100), FIELD(fx.jitter_px,1,12),
    FIELD(fx.jitter_ms,10,200), FIELD(fx.jitter_rate,2,30), FIELD(fx.flicker,0,10), FIELD(fx.flicker_rate,1,30),
    FIELD(fx.ambient,0,100), FIELD(fx.reflection,0,100), FIELD(fx.reflection_size,5,100), FIELD(fx.mask,0,100),
    FIELD(fx.mask_type,0,3), FIELD(fx.mask_pitch,2,12), FIELD(fx.interlace,0,100), FIELD(fx.roll,0,100),
    FIELD(fx.roll_speed,1,40), FIELD(fx.breathing,0,100), FIELD(fx.dropout,0,10), FIELD(fx.dropout_rate,1,50),
    FIELD(fx.quality,2,8), FIELD(pattern,0,3), FIELD(brightness,0,100)
};
static const Field frame_fields[] = {
    FIELD(frame_style,0,3), FIELD(frame_width,2,24), FIELD(frame_shadow_depth,0,64),
    FIELD(frame_shadow,0,100), FIELD(frame_highlight,0,100)
};
static const Field cyber_fields[] = {
    FIELD(cyber.glyphs,0,1), FIELD(cyber.cell,24,80), FIELD(cyber.curvature,-400,400),
    FIELD(cyber.grid_intensity,0,100), FIELD(cyber.glyph_intensity,0,100),
    FIELD(cyber.center_visibility,1,100), FIELD(cyber.refresh_ms,60,2000),
    FIELD(cyber.hold_percent,40,94), FIELD(cyber.blank_percent,0,4), FIELD(cyber.messages,0,1),
    FIELD(cyber.projection,0,3), FIELD(cyber.vertical_fov,15,100), FIELD(cyber.camera_depth,-90,90),
    FIELD(cyber.sphere_radius,50,500), FIELD(cyber.angular_coverage,30,170),
    FIELD(cyber.glyph_scale,20,100), FIELD(cyber.grid_ratio,0,100), FIELD(cyber.projection_preset,0,6),
    FIELD(cyber.vertical_curvature,0,400), FIELD(cyber.diagonal_curvature,-100,100)
};
#undef FIELD

PsoCyberSettings pso_cyber_defaults(void) {
    return (PsoCyberSettings){.glyphs=1,.cell=64,.curvature=-80,.grid_intensity=65,
        .glyph_intensity=48,.center_visibility=4,.refresh_ms=320,.hold_percent=80,
        .blank_percent=2,.messages=1,.projection=0,.vertical_fov=85,.camera_depth=-85,
        .sphere_radius=100,.angular_coverage=90,.glyph_scale=65,.grid_ratio=29,.projection_preset=0,.vertical_curvature=100,.diagonal_curvature=0};
}

static int *field_value(PsoConfig *c, const Field *f) { return (int *)((char *)c + f->offset); }
static bool read_value(FILE *f, const Field *field, int *out) {
    char line[128], *eq, *end;
    if (!fgets(line, sizeof line, f) || !(eq = strchr(line, '='))) return false;
    *eq = '\0';
    if (strcmp(line, field->name)) return false;
    errno = 0;
    long value = strtol(eq + 1, &end, 10);
    if (errno || end == eq + 1 || strcmp(end, "\n") || value < field->lo || value > field->hi) return false;
    *out = (int)value;
    return true;
}
bool pso_config_load_path(const char *path, PsoConfig *out) {
    if (!path || !out) return false;
    FILE *f = fopen(path, "r");
    if (!f) return false;
    char header[32] = {0};
    bool v1 = !fgets(header, sizeof header, f) || !strcmp(header, "PSO_RETRO_PRESET_V1\n");
    if (v1 && strcmp(header, "PSO_RETRO_PRESET_V1\n")) { fclose(f); return false; }
    bool v10 = !strcmp(header, "PSO_RETRO_PRESET_V10\n");
    bool v9 = !strcmp(header, "PSO_RETRO_PRESET_V9\n");
    bool v8 = !strcmp(header, "PSO_RETRO_PRESET_V8\n");
    bool v7 = !strcmp(header, "PSO_RETRO_PRESET_V7\n");
    bool v6 = !strcmp(header, "PSO_RETRO_PRESET_V6\n");
    bool v5 = !strcmp(header, "PSO_RETRO_PRESET_V5\n");
    bool v4 = !strcmp(header, "PSO_RETRO_PRESET_V4\n");
    bool v3 = v10 || v9 || v8 || v7 || v6 || v5 || v4 || !strcmp(header, "PSO_RETRO_PRESET_V3\n");
    if (!v1 && !v3 && strcmp(header, "PSO_RETRO_PRESET_V2\n")) { fclose(f); return false; }
    PsoConfig candidate = *out;
    candidate.cyber=pso_cyber_defaults();
    candidate.frame_style=0;candidate.frame_width=6;candidate.frame_shadow_depth=0;
    candidate.frame_shadow=0;candidate.frame_highlight=100;
    size_t n = sizeof fields / sizeof fields[0] - (v1 ? 2 : 0);
    bool ok = true;
    for (size_t i = 0; ok && i < n; ++i) ok = read_value(f, &fields[i], field_value(&candidate, &fields[i]));
    if (ok && !v1) {
        Field extra[] = {{"crt",offsetof(PsoConfig,crt),0,1},{"tuned",offsetof(PsoConfig,tuned),0,1},{"grid",offsetof(PsoConfig,grid),0,1}};
        for (size_t i=0; ok && i<3; ++i) { int value; ok=read_value(f,&extra[i],&value); if(ok) *(bool *)((char *)&candidate+extra[i].offset)=value!=0; }
    }
    if (v3) for (size_t i=0; ok && i<sizeof frame_fields/sizeof frame_fields[0]; ++i)
        ok=read_value(f,&frame_fields[i],field_value(&candidate,&frame_fields[i]));
    size_t cyber_count=(v10||v9?sizeof cyber_fields/sizeof cyber_fields[0]:v8?19:v6||v7?18:10);
    if (v4 || v5 || v6 || v7 || v8 || v9 || v10) for (size_t i=0; ok && i<cyber_count; ++i)
        ok=read_value(f,&cyber_fields[i],field_value(&candidate,&cyber_fields[i]));
    /* V4 used a positive-only concave control.  Preserve its visual sense. */
    if (ok && v4) candidate.cyber.curvature=-candidate.cyber.curvature;
    if (ok && v6) candidate.cyber.grid_ratio=(80-candidate.cyber.cell)*100/56;
    /* Earlier profiles stored experimental or unused camera values. */
    if(ok && !v10){candidate.cyber.vertical_fov=85;candidate.cyber.camera_depth=-85;}
    if (ok && fgetc(f) != EOF) ok = false;
    if (ferror(f)) ok = false;
    if (fclose(f) != 0) ok = false;
    if (ok) *out = candidate;
    return ok;
}
bool pso_config_load_factory(const char *directory, PsoConfig *out) {
    if (!directory || !out) return false;
    size_t n = strlen(directory);
    if (n > 4096 - sizeof "/sweetspot.conf") return false;
    char path[4096];
    snprintf(path, sizeof path, "%s%s%s", directory, n && directory[n-1]=='/' ? "" : "/", "sweetspot.conf");
    PsoConfig empty = {0};
    if (!pso_config_load_path(path, &empty)) return false;
    *out = empty;
    return true;
}
bool pso_config_save_path(const char *path, const PsoConfig *config) {
    if (!path || !config || strlen(path) > 4088) return false;
    for (size_t i=0;i<sizeof frame_fields/sizeof frame_fields[0];++i) {
        const Field *field=&frame_fields[i];
        int v=*field_value((PsoConfig *)config,field);
        if(v<field->lo||v>field->hi)return false;
    }
    for (size_t i=0;i<sizeof cyber_fields/sizeof cyber_fields[0];++i) {
        const Field *field=&cyber_fields[i];
        int v=*field_value((PsoConfig *)config,field);
        if(v<field->lo||v>field->hi)return false;
    }
    char tmp[4096]; snprintf(tmp, sizeof tmp, "%s.tmp", path);
    FILE *f = fopen(tmp, "w"); if (!f) return false;
    bool ok = fputs("PSO_RETRO_PRESET_V10\n", f) >= 0;
    for (size_t i=0; ok && i<sizeof fields/sizeof fields[0]; ++i)
        ok = fprintf(f, "%s=%d\n", fields[i].name, *field_value((PsoConfig *)config, &fields[i])) >= 0;
    if (ok) ok = fprintf(f,"crt=%d\ntuned=%d\ngrid=%d\n",config->crt,config->tuned,config->grid) >= 0;
    for (size_t i=0; ok && i<sizeof frame_fields/sizeof frame_fields[0]; ++i)
        ok=fprintf(f,"%s=%d\n",frame_fields[i].name,*field_value((PsoConfig *)config,&frame_fields[i]))>=0;
    for (size_t i=0; ok && i<sizeof cyber_fields/sizeof cyber_fields[0]; ++i)
        ok=fprintf(f,"%s=%d\n",cyber_fields[i].name,*field_value((PsoConfig *)config,&cyber_fields[i]))>=0;
    if (fclose(f) != 0) ok = false;
    if (ok && rename(tmp,path) == 0) return true;
    remove(tmp); return false;
}
static bool profile_name_valid(const char *name) {
    if (!name || !*name) return false;
    for (; *name; ++name) {
        unsigned char c=(unsigned char)*name;
        if (!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||
              c=='-'||c=='_'||c==' ')) return false;
    }
    return true;
}
bool pso_config_named_path(char *out, size_t out_size, const char *directory,
                           const char *name) {
    if (!out || !out_size || !directory || !*directory || !profile_name_valid(name)) return false;
    size_t n=strlen(directory);
    int written=snprintf(out,out_size,"%s%s%s.conf",directory,n&&directory[n-1]=='/'?"":"/",name);
    return written>=0&&(size_t)written<out_size;
}
bool pso_config_load_named(const char *directory, const char *name, PsoConfig *out) {
    char path[4096];
    return pso_config_named_path(path,sizeof path,directory,name)&&pso_config_load_path(path,out);
}
bool pso_config_save_named(const char *directory, const char *name, const PsoConfig *config) {
    char path[4096];
    return pso_config_named_path(path,sizeof path,directory,name)&&pso_config_save_path(path,config);
}
