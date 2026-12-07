#ifndef TV_I18N_H
#define TV_I18N_H
#include <stdbool.h>
#include "pso_i18n.h"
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
 "unknown",
 "Manage applications",
 "Manage installed applications",
 "Add application",
 "Edit application",
 "Remove application",
 "Remove application?",
 "Move up",
 "Move down",
 "Description",
 "Executable",
 "Icon path",
 "Arguments",
 "Browse",
 "Choose file",
 "Save application",
 "Cancel",
 "Registry saved",
 "Registry not saved",
 "Registry saved; settings not saved",
 "Registry read-only",
 "Invalid application fields",
 "Cannot open directory",
 "Path too long"
};
#define TV_KEY_COUNT (sizeof tv_keys/sizeof tv_keys[0])
static char tv_values[TV_LANG_COUNT][TV_KEY_COUNT][TV_I18N_CAP];
static int tv_language;
#define tv_utf8 pso_i18n_utf8
static bool tv_catalog_load(int lang,const char *path){
 if(lang<0||lang>=TV_LANG_COUNT)return false;
 return pso_i18n_load(path,tv_keys,TV_KEY_COUNT,&tv_values[lang][0][0],TV_I18N_CAP);
}
static void tv_catalogs_load(const char *assets){for(int i=0;i<TV_LANG_COUNT;i++){char path[4096];int n=snprintf(path,sizeof path,"%s/assets/tv-languages/%s.tsv",assets,tv_language_codes[i]);if(n<0||(size_t)n>=sizeof path||!tv_catalog_load(i,path))fprintf(stderr,"[TV i18n] Catalog unavailable: %s\n",tv_language_codes[i]);}}
static const char *tv_tr(const char *key){return pso_i18n_lookup(key,tv_keys,TV_KEY_COUNT,&tv_values[tv_language][0][0],&tv_values[0][0][0],TV_I18N_CAP);}
static void tv_language_set(int lang){tv_language=lang>=0&&lang<TV_LANG_COUNT?lang:0;}
#endif
