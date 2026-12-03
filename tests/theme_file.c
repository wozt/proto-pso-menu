#include "pso_theme_file.h"
#include <assert.h>
#include <stdio.h>

int main(void){PsoTheme a={{1,2,3,4},{5,6,7,8},{9,10,11,12},{13,14,15,16},{17,18,19,20},{21,22,23,24}},b={0};const char *path="pso-theme-file-test.theme";assert(pso_theme_save_file(path,&a));assert(pso_theme_load_file(path,&b));assert(SDL_memcmp(&a,&b,sizeof a)==0);assert(remove(path)==0);return 0;}
