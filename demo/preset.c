#include "menu.h"
#include "pso_config.h"
#include <stdio.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>

bool demo_asset_path(char *out,size_t size,const char *relative)
{
    if(!out||!size||!relative)return false;
    const char *override=getenv("PSO_MENU_ASSET_DIR");
    if(override&&*override&&snprintf(out,size,"%s/%s",override,relative)>=0) {
        FILE *f=fopen(out,"rb");if(f){fclose(f);return true;}
    }
    char *base=SDL_GetBasePath();
    if(base) {
        const char *patterns[]={"%s../share/proto-pso-menu/%s","%s../%s"};
        for(size_t i=0;i<2;++i) {
            if(snprintf(out,size,patterns[i],base,relative)<0)continue;
            FILE *f=fopen(out,"rb");if(f){fclose(f);SDL_free(base);return true;}
        }
        SDL_free(base);
    }
    if(snprintf(out,size,"%s",relative)<0)return false;
    FILE *f=fopen(out,"rb");if(!f)return false;fclose(f);return true;
}

static void export_config(const DemoMenu *s,PsoConfig *c)
{
    *c=(PsoConfig){.opacity=s->opacity,.red=s->red,.green=s->green,.blue=s->blue,
        .thickness=s->thickness,.gap=s->gap,.contrast=s->contrast,.gradient=s->gradient,.radius=s->radius,
        .scan=s->scan,.mask=s->mask,.jitter=s->jitter,.cross=s->cross,.frequency=s->frequency,.softness=s->softness,
        .lines=s->lines,.sharpness=s->sharpness,.warp_x=s->warp_x,.warp_y=s->warp_y,.vignette=s->vignette,
        .corner=s->corner,.gamma=s->gamma,.phosphor=s->phosphor,.compensation=s->compensation,.flicker=s->flicker,
        .frame_style=s->frame_style,.frame_width=s->frame_width,.frame_shadow_depth=s->frame_shadow_depth,
        .frame_shadow=s->frame_shadow,.frame_highlight=s->frame_highlight,
        .fx=s->fx,.pattern=s->pattern,.brightness=s->brightness,.crt=s->crt,.tuned=s->tuned,.grid=s->grid,.cyber=s->cyber};
}
static void import_config(DemoMenu *s,const PsoConfig *c)
{
    s->opacity=c->opacity;s->red=c->red;s->green=c->green;s->blue=c->blue;
    s->thickness=c->thickness;s->gap=c->gap;s->contrast=c->contrast;s->gradient=c->gradient;s->radius=c->radius;
    s->scan=c->scan;s->mask=c->mask;s->jitter=c->jitter;s->cross=c->cross;s->frequency=c->frequency;s->softness=c->softness;
    s->lines=c->lines;s->sharpness=c->sharpness;s->warp_x=c->warp_x;s->warp_y=c->warp_y;s->vignette=c->vignette;
    s->corner=c->corner;s->gamma=c->gamma;s->phosphor=c->phosphor;s->compensation=c->compensation;s->flicker=c->flicker;
    s->frame_style=c->frame_style;s->frame_width=c->frame_width;s->frame_shadow_depth=c->frame_shadow_depth;
    s->frame_shadow=c->frame_shadow;s->frame_highlight=c->frame_highlight;
    s->fx=c->fx;s->pattern=c->pattern;s->brightness=c->brightness;s->crt=c->crt;s->tuned=c->tuned;s->grid=c->grid;s->cyber=c->cyber;
}
static bool user_path(char *path,size_t size,const char *name)
{
    char *directory=SDL_GetPrefPath("wozt","proto-pso-menu");if(!directory)return false;
    int n=snprintf(path,size,"%s%s",directory,name);SDL_free(directory);
    return n>=0&&(size_t)n<size;
}
static bool remember_slot(int slot)
{
    char path[4096],tmp[4096];
    if(!user_path(path,sizeof path,"active-profile")||!user_path(tmp,sizeof tmp,"active-profile.tmp"))return false;
    FILE *f=fopen(tmp,"w");if(!f)return false;
    bool ok=fprintf(f,"%d\n",slot)>0;
    if(fclose(f)!=0)ok=false;
    if(ok&&rename(tmp,path)==0)return true;
    remove(tmp);return false;
}
bool demo_preset_startup(DemoMenu *s)
{
    char path[4096];s->preset_slot=0;
    if(user_path(path,sizeof path,"active-profile")) {
        FILE *f=fopen(path,"r");
        if(f){int slot=fgetc(f);if(slot>='0'&&slot<='2'&&fgetc(f)=='\n'&&fgetc(f)==EOF)s->preset_slot=slot-'0';fclose(f);}
    }
    return demo_preset(s,false);
}
bool demo_preset(DemoMenu *s,bool save)
{
    static const char *const profiles[]={"Player 1","Player 2","Guest"};
    char v2[4096],v1[4096];
    char *directory=SDL_GetPrefPath("wozt","proto-pso-menu");if(!directory)return false;
    int slot=s->preset_slot;if(slot<0||slot>2)slot=0;
    PsoConfig c;export_config(s,&c);
    bool ok=save?pso_config_save_named(directory,profiles[slot],&c):pso_config_load_named(directory,profiles[slot],&c);
    char named[4096];
    bool missing=false;
    if(!ok&&!save&&slot==0&&pso_config_named_path(named,sizeof named,directory,profiles[slot])) {
        FILE *probe=fopen(named,"r");if(probe)fclose(probe);else missing=errno==ENOENT;
    }
    if(missing) {
        ok=user_path(v2,sizeof v2,"retro-preset-v2.conf")&&user_path(v1,sizeof v1,"retro-preset-v1.conf")&&
           (pso_config_load_path(v2,&c)||pso_config_load_path(v1,&c));
    }
    SDL_free(directory);
    if(!ok)return false;
    import_config(s,&c);s->fx.power_cycle=false;s->fx.power_start=0;
    if(!remember_slot(slot))fprintf(stderr,"[Preset] Could not remember active profile\n");
    return true;
}
bool demo_sweetspot(DemoMenu *s,bool has_gl)
{
    char path[4096];PsoConfig c={0};if(!demo_asset_path(path,sizeof path,"presets/sweetspot.conf")||!pso_config_load_path(path,&c))return false;
    import_config(s,&c);s->crt=has_gl&&c.crt;s->fx.power_cycle=false;s->fx.power_start=0;
    return true;
}
bool demo_reset_appearance(DemoMenu *s)
{
    PsoConfig current,factory;if(!s)return false;export_config(s,&current);
    char path[4096];if(!demo_asset_path(path,sizeof path,"presets/sweetspot.conf")||!pso_config_load_path(path,&factory))return false;
    current.opacity=factory.opacity;current.red=factory.red;current.green=factory.green;current.blue=factory.blue;
    current.thickness=factory.thickness;current.gap=factory.gap;current.contrast=factory.contrast;
    current.gradient=factory.gradient;current.radius=factory.radius;
    current.frame_style=factory.frame_style;current.frame_width=factory.frame_width;
    current.frame_shadow_depth=factory.frame_shadow_depth;current.frame_shadow=factory.frame_shadow;
    current.frame_highlight=factory.frame_highlight;import_config(s,&current);return true;
}
bool demo_reset_frame(DemoMenu *s)
{
    PsoConfig factory={0};char path[4096];
    if(!s||!demo_asset_path(path,sizeof path,"presets/sweetspot.conf")||!pso_config_load_path(path,&factory))return false;
    s->gradient=factory.gradient;s->radius=factory.radius;s->frame_style=factory.frame_style;
    s->frame_width=factory.frame_width;s->frame_shadow_depth=factory.frame_shadow_depth;
    s->frame_shadow=factory.frame_shadow;s->frame_highlight=factory.frame_highlight;return true;
}
bool demo_reset_tuning(DemoMenu *s)
{
    PsoConfig current,factory;if(!s)return false;export_config(s,&current);
    char path[4096];if(!demo_asset_path(path,sizeof path,"presets/sweetspot.conf")||!pso_config_load_path(path,&factory))return false;
    current.scan=factory.scan;current.mask=factory.mask;current.jitter=factory.jitter;current.cross=factory.cross;
    current.frequency=factory.frequency;current.softness=factory.softness;current.lines=factory.lines;current.sharpness=factory.sharpness;
    current.warp_x=factory.warp_x;current.warp_y=factory.warp_y;current.vignette=factory.vignette;current.corner=factory.corner;
    current.gamma=factory.gamma;current.phosphor=factory.phosphor;current.compensation=factory.compensation;current.flicker=factory.flicker;
    current.fx=factory.fx;import_config(s,&current);return true;
}
