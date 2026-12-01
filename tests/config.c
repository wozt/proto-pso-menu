#include "pso_config.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(int argc,char **argv){
    assert(argc==2); PsoConfig c={0}; assert(pso_config_load_path(argv[1],&c));
    assert(c.opacity==88&&c.red==5&&c.green==38&&c.blue==47);
    assert(c.gamma==130&&c.crt&&c.tuned&&!c.grid);
    assert(c.fx.bloom==45&&c.fx.breathing==5&&c.fx.quality==4);
    assert(c.frame_style==0&&c.frame_width==6&&c.frame_shadow_depth==48&&c.frame_shadow==75&&c.frame_highlight==100);
    assert(c.pattern==3&&c.cyber.cell==64&&c.cyber.curvature==-80&&c.cyber.hold_percent==80&&c.cyber.blank_percent==2);
    assert(c.cyber.grid_intensity==65&&c.cyber.glyph_intensity==48&&c.cyber.center_visibility==4&&c.cyber.refresh_ms==320);
    c.cyber.cell=48;c.cyber.center_visibility=25;c.cyber.refresh_ms=240;
    c.frame_style=2;c.frame_width=6;c.frame_shadow_depth=48;c.frame_shadow=75;c.frame_highlight=100;
    PsoConfig old=c; assert(!pso_config_load_path("/does/not/exist",&c)); assert(!memcmp(&old,&c,sizeof c));
    char named[256];assert(pso_config_named_path(named,sizeof named,".","Player 1"));assert(!pso_config_named_path(named,sizeof named,".","../unsafe"));
    assert(pso_config_save_named(".","Player 1",&c));PsoConfig profile={0};assert(pso_config_load_named(".","Player 1",&profile));assert(!memcmp(&c,&profile,sizeof c));assert(remove(named)==0);
    assert(profile.frame_style==2&&profile.frame_shadow_depth==48&&profile.frame_shadow==75);
    assert(profile.fx.breathing==5);
    assert(profile.cyber.cell==48&&profile.cyber.center_visibility==25&&profile.cyber.refresh_ms==240);
    /* V4 stored concavity as a positive-only number; preserve that rendering. */
    c.cyber.curvature=42;assert(pso_config_save_path("legacy-v4-test.conf",&c));
    FILE *v6=fopen("legacy-v4-test.conf","r"),*v4=fopen("legacy-v4.tmp","w");assert(v6&&v4);
    char v4line[128];assert(fgets(v4line,sizeof v4line,v6));assert(fputs("PSO_RETRO_PRESET_V4\n",v4)>=0);
    while(fgets(v4line,sizeof v4line,v6)&&strncmp(v4line,"cyber.projection=",17)!=0)assert(fputs(v4line,v4)>=0);
    assert(fclose(v6)==0&&fclose(v4)==0&&rename("legacy-v4.tmp","legacy-v4-test.conf")==0);
    assert(pso_config_load_path("legacy-v4-test.conf",&profile));
    assert(profile.cyber.curvature==-42);assert(remove("legacy-v4-test.conf")==0);
    c.cyber.projection=2;c.cyber.vertical_fov=40;c.cyber.camera_depth=-25;
    c.cyber.curvature=-400;c.cyber.vertical_curvature=400;c.cyber.diagonal_curvature=-65;
    c.cyber.sphere_radius=140;c.cyber.angular_coverage=100;c.cyber.glyph_scale=60;c.cyber.grid_ratio=3;
    assert(pso_config_save_path("projection-v6-test.conf",&c));
    assert(pso_config_load_path("projection-v6-test.conf",&profile));
    assert(profile.cyber.projection==2&&profile.cyber.vertical_fov==40&&profile.cyber.camera_depth==-25);
    assert(profile.cyber.sphere_radius==140&&profile.cyber.angular_coverage==100&&profile.cyber.glyph_scale==60&&profile.cyber.grid_ratio==3);
    assert(profile.cyber.curvature==-400&&profile.cyber.vertical_curvature==400);
    assert(profile.cyber.diagonal_curvature==-65);
    FILE *v9=fopen("projection-v6-test.conf","r"),*v8=fopen("legacy-v8-test.conf","w");
    assert(v9&&v8);char v8line[128];assert(fgets(v8line,sizeof v8line,v9));
    assert(fputs("PSO_RETRO_PRESET_V8\n",v8)>=0);
    while(fgets(v8line,sizeof v8line,v9)&&strncmp(v8line,"cyber.diagonal_curvature=",25)!=0)
        assert(fputs(v8line,v8)>=0);
    assert(fclose(v9)==0&&fclose(v8)==0);
    assert(pso_config_load_path("legacy-v8-test.conf",&profile));
    assert(profile.cyber.diagonal_curvature==0&&profile.cyber.curvature==-400);
    assert(profile.cyber.camera_depth==-85&&profile.cyber.vertical_fov==85);
    assert(remove("legacy-v8-test.conf")==0);
    /* V9 had the same layout but camera fields were not active. */
    FILE *new_profile=fopen("projection-v6-test.conf","r"),*old_profile=fopen("legacy-v9-test.conf","w");
    assert(new_profile&&old_profile);
    char migration_line[128];assert(fgets(migration_line,sizeof migration_line,new_profile));
    assert(strcmp(migration_line,"PSO_RETRO_PRESET_V10\n")==0);
    assert(fputs("PSO_RETRO_PRESET_V9\n",old_profile)>=0);
    while(fgets(migration_line,sizeof migration_line,new_profile))assert(fputs(migration_line,old_profile)>=0);
    assert(fclose(new_profile)==0&&fclose(old_profile)==0);
    assert(pso_config_load_path("legacy-v9-test.conf",&profile));
    assert(profile.cyber.camera_depth==-85&&profile.cyber.vertical_fov==85);
    assert(profile.cyber.curvature==-400&&profile.cyber.vertical_curvature==400);
    assert(profile.cyber.diagonal_curvature==-65);
    assert(remove("legacy-v9-test.conf")==0);
    assert(remove("projection-v6-test.conf")==0);
    assert(pso_config_load_path(argv[1],&profile));
    assert(profile.frame_style==0&&profile.frame_shadow==75&&profile.frame_shadow_depth==48);
    assert(profile.gradient==80&&profile.radius==22);
    assert(profile.cyber.cell==64&&profile.cyber.refresh_ms==320);
    assert(profile.frame_width==6&&profile.frame_highlight==100);
    /* V2 migration: derive a legacy fixture from the canonical V5 fields. */
    FILE *source=fopen(argv[1],"r"),*legacy=fopen("legacy-v2-test.conf","w");
    assert(source&&legacy);char line[128];assert(fgets(line,sizeof line,source));
    assert(fputs("PSO_RETRO_PRESET_V2\n",legacy)>=0);
    while(fgets(line,sizeof line,source)&&strncmp(line,"frame_",6)!=0)assert(fputs(line,legacy)>=0);
    assert(fclose(source)==0&&fclose(legacy)==0);
    assert(pso_config_load_path("legacy-v2-test.conf",&profile));
    assert(profile.frame_style==0&&profile.frame_width==6&&profile.frame_shadow_depth==0&&profile.frame_shadow==0&&profile.frame_highlight==100);
    assert(remove("legacy-v2-test.conf")==0);
    profile.pattern=3;assert(pso_config_save_path("cyber-pattern-test.conf",&profile));
    profile.pattern=1;assert(pso_config_load_path("cyber-pattern-test.conf",&profile)&&profile.pattern==3);
    assert(remove("cyber-pattern-test.conf")==0);
    c.cyber.cell=0;assert(!pso_config_save_path("invalid-cyber.conf",&c));c.cyber.cell=32;
    c.cyber.curvature=-401;assert(!pso_config_save_path("invalid-cyber.conf",&c));c.cyber.curvature=-400;
    c.cyber.vertical_curvature=401;assert(!pso_config_save_path("invalid-cyber.conf",&c));c.cyber.vertical_curvature=400;
    c.cyber.diagonal_curvature=101;assert(!pso_config_save_path("invalid-cyber.conf",&c));c.cyber.diagonal_curvature=0;
    c.frame_width=99;assert(!pso_config_save_path("invalid-frame.conf",&c));
    return 0;
}
