#include "menu.h"
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
typedef struct {const char *name;size_t offset;int lo,hi;} Field;
#define FIELD(name,lo,hi) {#name,offsetof(DemoMenu,name),lo,hi}
static const Field fields[]={
    FIELD(opacity,0,100),
    FIELD(red,0,255),
    FIELD(green,0,255),
    FIELD(blue,0,255),
    FIELD(thickness,1,16),
    FIELD(gap,50,400),
    FIELD(contrast,0,100),
    FIELD(gradient,0,100),
    FIELD(radius,0,60),
    FIELD(scan,0,150),
    FIELD(mask,0,100),
    FIELD(jitter,0,100),
    FIELD(cross,0,100),
    FIELD(frequency,25,200),
    FIELD(softness,0,100),
    FIELD(lines,120,540),
    FIELD(sharpness,0,100),
    FIELD(warp_x,0,800),
    FIELD(warp_y,0,1000),
    FIELD(vignette,0,100),
    FIELD(corner,0,200),
    FIELD(gamma,50,200),
    FIELD(phosphor,0,100),
    FIELD(compensation,0,100),
    FIELD(flicker,0,3),
    FIELD(fx.bloom,0,100),
    FIELD(fx.bloom_radius,1,32),
    FIELD(fx.bloom_threshold,0,100),
    FIELD(fx.halation,0,100),
    FIELD(fx.persistence,0,100),
    FIELD(fx.decay_ms,50,2000),
    FIELD(fx.ghost,0,100),
    FIELD(fx.ghost_px,1,40),
    FIELD(fx.noise,0,100),
    FIELD(fx.grain,1,8),
    FIELD(fx.noise_rate,1,60),
    FIELD(fx.glow,0,100),
    FIELD(fx.glow_speed,1,40),
    FIELD(fx.glow_width,1,30),
    FIELD(fx.sync,0,100),
    FIELD(fx.sync_rate,1,50),
    FIELD(fx.sync_px,1,30),
    FIELD(fx.rgb,0,100),
    FIELD(fx.rgb_x,0,12),
    FIELD(fx.rgb_y,0,12),
    FIELD(fx.bleed,0,100),
    FIELD(fx.jitter,0,100),
    FIELD(fx.jitter_px,1,12),
    FIELD(fx.jitter_ms,10,200),
    FIELD(fx.jitter_rate,2,30),
    FIELD(fx.flicker,0,10),
    FIELD(fx.flicker_rate,1,30),
    FIELD(fx.ambient,0,100),
    FIELD(fx.reflection,0,100),
    FIELD(fx.reflection_size,5,100),
    FIELD(fx.mask,0,100),
    FIELD(fx.mask_type,0,3),
    FIELD(fx.mask_pitch,2,12),
    FIELD(fx.interlace,0,100),
    FIELD(fx.roll,0,100),
    FIELD(fx.roll_speed,1,40),
    FIELD(fx.breathing,0,100),
    FIELD(fx.dropout,0,100),
    FIELD(fx.dropout_rate,1,50),
    FIELD(fx.quality,2,8),
 };
#undef FIELD
static int *value(DemoMenu *s,size_t i){return (int*)((char*)s+fields[i].offset);}
bool demo_preset(DemoMenu *s,bool save){
    char *dir=SDL_GetPrefPath("wozt","proto-pso-menu");if(!dir)return false;
    char path[4096],tmp[4096];int n=snprintf(path,sizeof path,"%sretro-preset-v1.conf",dir);SDL_free(dir);
    if(n<0||n>=(int)sizeof path)return false;
    n=snprintf(tmp,sizeof tmp,"%s.tmp",path);if(n<0||n>=(int)sizeof tmp)return false;
    FILE *f=fopen(save?tmp:path,save?"w":"r");if(!f)return false;
    bool ok=true;DemoMenu candidate=*s;
    if(save){if(fputs("PSO_RETRO_PRESET_V1\n",f)<0)ok=false;}
    else{char line[128];if(!fgets(line,sizeof line,f)||strcmp(line,"PSO_RETRO_PRESET_V1\n"))ok=false;}
    for(size_t i=0;ok&&i<sizeof fields/sizeof fields[0];++i){
        if(save){if(fprintf(f,"%s=%d\n",fields[i].name,*value(s,i))<0)ok=false;}
        else{char line[128],*end,*eq;if(!fgets(line,sizeof line,f)||(eq=strchr(line,'='))==NULL){ok=false;break;}*eq=0;if(strcmp(line,fields[i].name)){ok=false;break;}errno=0;long v=strtol(eq+1,&end,10);if(errno||end==eq+1||strcmp(end,"\n")||v<fields[i].lo||v>fields[i].hi){ok=false;break;}*value(&candidate,i)=(int)v;}
    }
    if(!save&&ok&&fgetc(f)!=EOF)ok=false;
    if(ferror(f))ok=false;
    if(fclose(f)!=0)ok=false;
    if(save){if(ok&&rename(tmp,path)!=0)ok=false;if(!ok)remove(tmp);}
    else if(ok){candidate.fx.power_cycle=false;*s=candidate;}
    return ok;
}
