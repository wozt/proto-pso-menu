#include <pso_app.h>
#include <string.h>
typedef struct {int value;bool enabled;} State;
static bool draw(Pso *p,void *userdata){
 State *s=userdata;pso_panel(p,(SDL_Rect){300,220,1320,640},"PSO SDK / Application runtime");
 pso_toggle(p,(SDL_Rect){360,360,1200,64},"Example toggle",&s->enabled);
 pso_slider(p,(SDL_Rect){360,450,1200,64},"Example slider",&s->value,0,100);
 return !pso_button(p,(SDL_Rect){360,650,1200,64},"Quit")&&!pso_back(p);
}
int main(int argc,char **argv){
 PsoAppConfig c=pso_app_defaults();c.id="runtime-example";c.title="PSO App Example";
 for(int i=1;i<argc;i++){
  if(!strcmp(argv[i],"--smoke")){c.hidden=true;c.force_software=true;c.frame_limit=4;c.remember_window=false;}
  else if(!strcmp(argv[i],"--gl-smoke")){c.hidden=true;c.require_gles=true;c.frame_limit=4;c.remember_window=false;}
  else if(!strcmp(argv[i],"--assets")&&i+1<argc)c.assets=argv[++i];else return 2;
 }
 State s={.value=50,.enabled=true};return pso_app_run(&c,draw,&s);
}
