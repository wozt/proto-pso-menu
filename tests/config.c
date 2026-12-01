#include "pso_config.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(int argc,char **argv){
    assert(argc==2); PsoConfig c={0}; assert(pso_config_load_path(argv[1],&c));
    assert(c.opacity==88&&c.red==5&&c.green==38&&c.blue==47);
    assert(c.gamma==130&&c.crt&&c.tuned&&!c.grid);
    assert(c.fx.bloom==45&&c.fx.breathing==80&&c.fx.quality==4);
    PsoConfig old=c; assert(!pso_config_load_path("/does/not/exist",&c)); assert(!memcmp(&old,&c,sizeof c));
    char named[256];assert(pso_config_named_path(named,sizeof named,".","Player 1"));assert(!pso_config_named_path(named,sizeof named,".","../unsafe"));
    assert(pso_config_save_named(".","Player 1",&c));PsoConfig profile={0};assert(pso_config_load_named(".","Player 1",&profile));assert(!memcmp(&c,&profile,sizeof c));assert(remove(named)==0);
    return 0;
}
