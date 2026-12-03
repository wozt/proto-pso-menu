/* Feedback use-case: compact status marks and confirmation surfaces. */
#include "internal.h"

void pso_badge(Pso *p,SDL_Rect r,const char *text,SDL_Color c){pso_fill(p,r,p->theme.track);pso_fill(p,(SDL_Rect){r.x,r.y,5,r.h},c);pso_label(p,r.x+16,r.y+4,text,c);}
static void panel_variant_accent(Pso *p,SDL_Rect r,bool accent){if(!accent||r.w<160||r.h<90)return;pso_fill(p,(SDL_Rect){r.x+28,r.y+70,r.w-56,2},p->theme.inner);pso_fill(p,(SDL_Rect){r.x+28,r.y+70,r.w/3,3},p->theme.edge);for(int i=0;i<3;i++)pso_fill(p,(SDL_Rect){r.x+r.w-72+i*14,r.y+26,8,22},p->theme.inner);}
void pso_panel_variant(Pso *p,SDL_Rect r,const char *title,bool accent){pso_panel(p,r,title);panel_variant_accent(p,r,accent);}
int pso_confirm(Pso *p,SDL_Rect r,const char *title,const char *message){pso_panel_light(p,r,title);panel_variant_accent(p,r,true);pso_text(p,r.x+36,r.y+100,message);if(pso_back(p))return -1;if(pso_button(p,(SDL_Rect){r.x+36,r.y+r.h-148,r.w-72,60},"Cancel"))return -1;if(pso_button(p,(SDL_Rect){r.x+36,r.y+r.h-80,r.w-72,60},"Confirm"))return 1;return 0;}
