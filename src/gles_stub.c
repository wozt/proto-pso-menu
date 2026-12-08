#include "pso_gles.h"
/* Legacy-only build: public GLES API remains linkable and fails safely. */
struct PsoGles { int unused; };
void pso_gles_retro_settings(PsoGles *g,const PsoRetroFx *s){(void)g;(void)s;}
bool pso_gles_retro_ready(const PsoGles *g){(void)g;return false;}
bool pso_gles_diagnostics(PsoGles *g,PsoGlesDiagnostics *out){(void)g;if(out)*out=(PsoGlesDiagnostics){0};return false;}
PsoGles *pso_gles_create(SDL_Window *w,const char *p,int x,int y){(void)w;(void)p;(void)x;(void)y;return NULL;}
void pso_gles_destroy(PsoGles *g){(void)g;}
bool pso_gles_present(PsoGles *g,SDL_Surface *s,bool e,float a,float b){(void)g;(void)s;(void)e;(void)a;(void)b;return false;}
bool pso_gles_cyber_begin_layers(PsoGles *g,const PsoCyberGrid *c,SDL_Color b,bool grid){(void)g;(void)c;(void)b;(void)grid;return false;}
bool pso_gles_cyber_present_alpha(PsoGles *g,SDL_Surface *s,bool e,float a,float b,const PsoGlesTuning *t){(void)g;(void)s;(void)e;(void)a;(void)b;(void)t;return false;}
bool pso_gles_cyber_begin(PsoGles *g,const PsoCyberGrid *c,SDL_Color b){(void)g;(void)c;(void)b;return false;}
bool pso_gles_cyber_glyphs(PsoGles *g,const PsoCyberGlyphBatch *b){(void)g;(void)b;return false;}
bool pso_gles_cyber_present(PsoGles *g,SDL_Surface *s,bool e,float a,float b,const PsoGlesTuning *t){(void)g;(void)s;(void)e;(void)a;(void)b;(void)t;return false;}
bool pso_gles_composite_overlay(PsoGles *g,SDL_Surface *s,bool e,float a,float b){(void)g;(void)s;(void)e;(void)a;(void)b;return false;}
void pso_gles_pointer(PsoGles *g,int x,int y,bool e,int *lx,int *ly){(void)g;(void)x;(void)y;(void)e;if(lx)*lx=-1;if(ly)*ly=-1;}
bool pso_gles_load_tuned(PsoGles *g,const char *p){(void)g;(void)p;return false;}
bool pso_gles_present_tuned(PsoGles *g,SDL_Surface *s,float a,float b,const PsoGlesTuning *t){(void)g;(void)s;(void)a;(void)b;(void)t;return false;}
void pso_gles_pointer_tuned(PsoGles *g,int x,int y,const PsoGlesTuning *t,int *lx,int *ly){(void)g;(void)x;(void)y;(void)t;if(lx)*lx=-1;if(ly)*ly=-1;}

void pso_gles_native_frame(PsoGles *g,float width){(void)g;(void)width;}
void pso_gles_contour_smoothing(PsoGles *g,float pixels){(void)g;(void)pixels;}
bool pso_gles_present_alpha(PsoGles *g,SDL_Surface *s){(void)g;(void)s;return false;}

bool pso_gles_present_alpha_fx(PsoGles *g,SDL_Surface *s,bool e,float a,float b,const PsoGlesTuning *t){(void)g;(void)s;(void)e;(void)a;(void)b;(void)t;return false;}
bool pso_gles_alpha_stats(PsoGles *g,PsoGlesAlphaStats *out){(void)g;(void)out;return false;}
