#include "pso_control_icons.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
struct PsoControlIcons { SDL_Renderer *renderer; char directory[4096]; int count;
 struct { char stem[80]; SDL_Texture *texture; } entries[256]; };
PsoControlIcons *pso_control_icons_create(SDL_Renderer *r,const char *directory){
 if(!r||!directory||strlen(directory)>=4096)return NULL;
 PsoControlIcons *b=calloc(1,sizeof *b);if(b){b->renderer=r;strcpy(b->directory,directory);}return b;
}
void pso_control_icons_destroy(PsoControlIcons *b){if(!b)return;for(int i=0;i<b->count;i++)SDL_DestroyTexture(b->entries[i].texture);free(b);}
static SDL_Texture *lookup(PsoControlIcons *b,const char *stem){
 if(!b||!stem||!*stem||strlen(stem)>=80)return NULL;
 for(const unsigned char *p=(const unsigned char *)stem;*p;p++)if(!isalnum(*p)&&*p!='_'&&*p!='-')return NULL;
 for(int i=0;i<b->count;i++)if(!strcmp(b->entries[i].stem,stem))return b->entries[i].texture;
 if(b->count>=256)return NULL;
 char path[4200];int n=snprintf(path,sizeof path,"%s/%s.png",b->directory,stem);
 SDL_Texture *tex=NULL;if(n>0&&(size_t)n<sizeof path&&pso_png_available())tex=pso_image_load(b->renderer,path);
 int i=b->count++;strcpy(b->entries[i].stem,stem);b->entries[i].texture=tex;return tex;
}
PsoControlHint pso_control_named(PsoControlIcons *b,const char *stem,const char *fallback,const char *description){return (PsoControlHint){fallback,description,lookup(b,stem)};}
PsoControlHint pso_control_key(PsoControlIcons *b,SDL_Keycode key,const char *description){
 const char *suffix=NULL;char name[48];
 switch(key){case SDLK_UP:suffix="arrow_up";break;case SDLK_DOWN:suffix="arrow_down";break;case SDLK_LEFT:suffix="arrow_left";break;case SDLK_RIGHT:suffix="arrow_right";break;case SDLK_RETURN:suffix="enter";break;case SDLK_ESCAPE:suffix="escape";break;case SDLK_SPACE:suffix="space";break;case SDLK_TAB:suffix="tab";break;case SDLK_BACKSPACE:suffix="backspace";break;default:break;}
 if(!suffix&&((key>=SDLK_a&&key<=SDLK_z)||(key>=SDLK_0&&key<=SDLK_9))){name[0]=(char)key;name[1]=0;suffix=name;}
 if(!suffix&&key>=SDLK_F1&&key<=SDLK_F12){snprintf(name,sizeof name,"f%d",(int)(key-SDLK_F1+1));suffix=name;}
 char stem[80];if(suffix)snprintf(stem,sizeof stem,"keyboard_%s",suffix);
 const char *label=SDL_GetKeyName(key);return pso_control_named(b,suffix?stem:NULL,label&&*label?label:"?",description);
}
PsoControlHint pso_control_button(PsoControlIcons *b,SDL_GameControllerButton button,const char *description){
 const char *stem=NULL;
 switch(button){case SDL_CONTROLLER_BUTTON_A:stem="xbox_button_color_a";break;case SDL_CONTROLLER_BUTTON_B:stem="xbox_button_color_b";break;case SDL_CONTROLLER_BUTTON_X:stem="xbox_button_color_x";break;case SDL_CONTROLLER_BUTTON_Y:stem="xbox_button_color_y";break;case SDL_CONTROLLER_BUTTON_DPAD_UP:stem="xbox_dpad_up";break;case SDL_CONTROLLER_BUTTON_DPAD_DOWN:stem="xbox_dpad_down";break;case SDL_CONTROLLER_BUTTON_DPAD_LEFT:stem="xbox_dpad_left";break;case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:stem="xbox_dpad_right";break;case SDL_CONTROLLER_BUTTON_START:stem="xbox_button_menu";break;case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:stem="xbox_lb";break;case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER:stem="xbox_rb";break;default:break;}
 const char *label=SDL_GameControllerGetStringForButton(button);return pso_control_named(b,stem,label?label:"?",description);
}
PsoControlHint pso_control_action(PsoControlIcons *b,const PsoInputBindings *bindings,PsoAction action,bool controller,const char *description){
 PsoInputBindings defaults;if(!bindings){pso_input_defaults(&defaults);bindings=&defaults;}
 return controller?pso_control_button(b,pso_input_controller_binding(bindings,action),description):pso_control_key(b,pso_input_binding(bindings,action),description);
}
