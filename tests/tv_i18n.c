#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../examples/tv-launcher/tv_i18n.h"
int main(int argc,char **argv){
 if(argc!=2)return 1;
 tv_catalogs_load(argv[1]);
 for(int l=0;l<TV_LANG_COUNT;l++){
  tv_language_set(l);assert(*tv_language_names[l]);
  for(size_t k=0;k<TV_KEY_COUNT;k++){assert(tv_values[l][k][0]);assert(tv_utf8((const unsigned char*)tv_values[l][k]));}
  assert(!strcmp(tv_tr("custom application"),"custom application"));
 }
 tv_language_set(1);assert(!strcmp(tv_tr("Settings"),"Réglages"));
 tv_language_set(9);assert(!strcmp(tv_tr("Settings"),"设置"));
 tv_language_set(-1);assert(!strcmp(tv_tr("Settings"),"Settings"));
 assert(!tv_utf8((const unsigned char*)"\xc0\x80"));
 assert(!tv_utf8((const unsigned char*)"\xed\xa0\x80"));
 assert(!tv_utf8((const unsigned char*)"\xe2"));
 assert(!tv_catalog_load(1,"/nonexistent/pso-tv-catalog"));
 tv_language_set(1);assert(!strcmp(tv_tr("Settings"),"Réglages"));
 puts("TV catalogs OK");return 0;
}
