#ifndef TV_I18N_H
#define TV_I18N_H
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#define TV_LANG_COUNT 10
#define TV_I18N_CAP 512
static const char *const tv_language_codes[TV_LANG_COUNT]={"en","fr","de","it","es","pt","ru","ja","ko","zh-cn"};
static const char *const tv_language_names[TV_LANG_COUNT]={"English","Francais","Deutsch","Italiano","Espanol","Portugues","Russian","Japanese","Korean","Chinese (Simplified)"};
static const char *const tv_keys[]={
 "TV MENU",
 "Settings",
 "Favorites",
 "Back",
 "Up",
 "Down",
 "Left",
 "Right",
 "Select",
 "Launch",
 "Options",
 "Focus",
 "No application assigned",
 "Select a setting. Video effects are based on the factory preset.",
 "Language",
 "Video effects",
 "Menu color",
 "Opacity",
 "Save settings",
 "Load settings",
 "Settings saved",
 "Settings not saved",
 "Settings loaded",
 "No valid saved settings",
 "VIDEO EFFECTS",
 "ASSIGN FAVORITE",
 "APPLICATION INFO",
 "Cyber Background",
 "Desktop alpha unavailable on this backend",
 "Cyber grid",
 "Cyber glyphs",
 "FPS limit",
 "CRT / Sweet Spot FX",
 "Add to favorites",
 "Remove from favorites",
 "Information",
 "Empty",
 "Name",
 "Size / date",
 "Not installed",
 "Launch suppressed in smoke test",
 "Application not installed or not executable",
 "Too many running applications",
 "Application launch failed",
 "Application started",
 "Application launching unavailable on this platform",
 "Calculator",
 "Media Player",
 "Files",
 "Terminal",
 "Music",
 "Photos",
 "Browser",
 "System",
 "Perform mathematical calculations.",
 "Play audio and video files.",
 "Browse local files and storage.",
 "Open a terminal.",
 "Listen to music.",
 "View photographs.",
 "Browse the web.",
 "Open system settings.",
 "Cyan",
 "Azure",
 "Emerald",
 "Amber",
 "Violet",
 "Monochrome",
 "Silver",
 "Gold",
 "Crimson",
 "Cobalt",
 "Copper",
 "Ice",
 "Forest",
 "Matrix",
 "Mint",
 "bytes",
 "unknown"
};
#define TV_KEY_COUNT (sizeof tv_keys/sizeof tv_keys[0])
static char tv_values[TV_LANG_COUNT][TV_KEY_COUNT][TV_I18N_CAP];
static int tv_language;
static int tv_key_index(const char *key){for(size_t i=0;i<TV_KEY_COUNT;i++)if(!strcmp(key,tv_keys[i]))return (int)i;return -1;}
static bool tv_utf8(const unsigned char *p){
 while(*p){unsigned v=*p++;if(v<128)continue;unsigned n,min;
 if(v>=0xc2&&v<=0xdf){v&=31;n=1;min=0x80;}else if(v>=0xe0&&v<=0xef){v&=15;n=2;min=0x800;}else if(v>=0xf0&&v<=0xf4){v&=7;n=3;min=0x10000;}else return false;
 while(n--){if((*p&0xc0)!=0x80)return false;v=(v<<6)|(*p++&63);}if(v<min||v>0x10ffff||(v>=0xd800&&v<=0xdfff))return false;}
 return true;
}
static bool tv_catalog_load(int lang,const char *path){
 if(lang<0||lang>=TV_LANG_COUNT)return false;
 FILE *fp=fopen(path,"rb");if(!fp)return false;
 char tmp[TV_KEY_COUNT][TV_I18N_CAP]={{0}},line[1400];bool ok=true;
 while(fgets(line,sizeof line,fp)){
  size_t n=strlen(line);if(!n||line[n-1]!='\n'){ok=false;break;}line[--n]=0;if(n&&line[n-1]=='\r')line[--n]=0;
  if(!n||line[0]=='#')continue;
  char *sep=strchr(line,'\t');if(!sep){ok=false;break;}*sep++=0;int k=tv_key_index(line);
  if(k<0||tmp[k][0]||!*sep||strlen(sep)>=TV_I18N_CAP||strchr(sep,'\t')||!tv_utf8((const unsigned char*)sep)){ok=false;break;}
  strcpy(tmp[k],sep);
 }
 if(ferror(fp))ok=false;
 fclose(fp);if(ok)memcpy(tv_values[lang],tmp,sizeof tmp);return ok;
}
static void tv_catalogs_load(const char *assets){for(int i=0;i<TV_LANG_COUNT;i++){char path[4096];int n=snprintf(path,sizeof path,"%s/assets/tv-languages/%s.tsv",assets,tv_language_codes[i]);if(n<0||(size_t)n>=sizeof path||!tv_catalog_load(i,path))fprintf(stderr,"[TV i18n] Catalog unavailable: %s\n",tv_language_codes[i]);}}
static const char *tv_tr(const char *key){if(!key)return "";int k=tv_key_index(key);if(k<0)return key;if(tv_values[tv_language][k][0])return tv_values[tv_language][k];if(tv_values[0][k][0])return tv_values[0][k];return key;}
static void tv_language_set(int lang){tv_language=lang>=0&&lang<TV_LANG_COUNT?lang:0;}
#endif
