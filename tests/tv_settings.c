#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "../examples/tv-launcher/app_registry.h"
#define TV_LANG_COUNT 10
#define SDL_GetPrefPath unused_SDL_GetPrefPath
#define SDL_free free
static char *unused_SDL_GetPrefPath(const char *a,const char *b){(void)a;(void)b;return NULL;}
typedef struct {int theme,language,rate,opacity,keyboard_mode,slots[3],opacity_ratio,cyber_alpha;bool cyber_on,grid,glyphs,crt,alpha_available;} Launcher;
#include "../examples/tv-launcher/settings_store.h"
static void write_file(const char *p,const char *s){FILE *f=fopen(p,"wb");assert(f);assert(fputs(s,f)>=0);assert(!fclose(f));}
int main(int argc,char **argv){
 assert(argc==3);char path[4096];snprintf(path,sizeof path,"%s/tv-settings-0979.conf",argv[2]);
 assert(app_registry_load(argv[1]));assert(app_count==8);assert(app_find("calculator")==0);
 Launcher s={.theme=3,.language=9,.keyboard_mode=2,.rate=2,.opacity=70,.opacity_ratio=35,.cyber_alpha=42,.slots={0,7,-1},.alpha_available=true,.crt=true};
 assert(tv_settings_save_path(&s,path));Launcher out={.alpha_available=true};assert(tv_settings_load_path(&out,path));assert(out.opacity_ratio==35&&out.cyber_alpha==42);assert(out.keyboard_mode==2&&out.language==9&&out.slots[0]==0&&out.slots[1]==7&&out.slots[2]==-1&&!out.cyber_on);
 write_file(path,"PSO_TV_SETTINGS_V3\n0\n1\n2\n50\n1\n1\n1\n1\ncalculator\nsystem\n-\n2\n");
 assert(tv_settings_load_path(&out,path));assert(out.opacity_ratio==20&&out.keyboard_mode==2&&out.cyber_alpha==25);
 write_file(path,"PSO_TV_SETTINGS_V4\n0\n1\n2\n50\n1\n1\n1\n1\ncalculator\nsystem\n-\n2\n60\n101\n74\n");
 assert(!tv_settings_load_path(&out,path));assert(out.opacity_ratio==20);
 write_file(path,"PSO_TV_SETTINGS_V4\n0\n1\n2\n50\n1\n1\n1\n1\ncalculator\nsystem\n-\n2\n60\n68\n74\n");
 assert(tv_settings_load_path(&out,path));assert(out.opacity==50&&out.opacity_ratio==20);
 write_file(path,"PSO_TV_SETTINGS_V5\n0\n1\n2\n50\n1\n1\n1\n1\ncalculator\nsystem\n-\n2\n51\n");
 assert(!tv_settings_load_path(&out,path));assert(out.opacity_ratio==20);
 assert(tv_settings_save_path(&s,path));
 TvApp swap=apps[0];apps[0]=apps[7];apps[7]=swap;assert(tv_settings_load_path(&out,path));assert(out.slots[0]==7&&out.slots[1]==0);
 write_file(path,"PSO_TV_SETTINGS_V1\n0\n1\n2\n80\n1\n1\n1\n1\n0\n7\n-1\n");assert(tv_settings_load_path(&out,path));assert(out.slots[0]==7&&out.slots[1]==0&&out.language==1);
 write_file(path,"PSO_TV_SETTINGS_V2\n0\n99\n");assert(!tv_settings_load_path(&out,path));assert(out.language==1&&out.slots[0]==7);
 write_file(path,"PSO_TV_SETTINGS_V2\n0\n1\n2\n80\n0\n1\n1\n1\nmissing\ncalculator\n-\n");out.alpha_available=false;assert(tv_settings_load_path(&out,path));assert(out.slots[0]==-1&&out.slots[1]==7&&!out.cyber_on);
 assert(!strcmp(app_launch(7,true),"Launch suppressed in smoke test"));app_reap();char executable[4096],metadata[128];app_info(7,executable,sizeof executable,metadata,sizeof metadata);
 char argbuf[512],*av[TV_ARG_MAX+1];assert(app_args_parse("one \"two words\"",argbuf,av));assert(!strcmp(av[0],"one")&&!strcmp(av[1],"two words")&&!av[2]);
 assert(!app_args_parse("'unterminated",argbuf,av));strcpy(apps[0].args,"--example");assert(app_registry_save(path,apps,app_count));assert(app_registry_load(path));assert(!strcmp(apps[0].args,"--example"));
 assert(registry_pages==3);int moved=app_find("calculator");apps[moved].position=55;registry_pages=4;
 assert(app_registry_save(path,apps,app_count));assert(app_registry_load(path));assert(registry_pages==4&&app_at(55)==app_find("calculator")&&app_at(1)==-1);
 assert(app_free_position()==1);assert(app_min_pages(apps,app_count)==4);
 assert(app_registry_save(path,apps,0));assert(app_registry_load(path));assert(app_count==0&&registry_pages==4&&app_free_position()==1);
 write_file(path,"# pages=4\ncalculator|Calculator|Test|kcalc||--example|37\nmedia|Media|Test|vlc|||5\n");
 assert(app_registry_load(path));assert(registry_pages==4&&app_at(55)==app_find("calculator")&&app_at(7)==app_find("media"));
 assert(app_registry_save(path,apps,app_count));assert(app_registry_load(path));assert(app_at(55)==app_find("calculator")&&app_at(7)==app_find("media"));
 remove(path);puts("TV settings and registry OK");return 0;
}
