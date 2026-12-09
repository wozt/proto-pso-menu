#include <pso_app.h>
#include <pso_image.h>
#include <string.h>
#include <assert.h>
typedef struct {int value;bool enabled,smoke;SDL_Texture *icon;unsigned init,events,draws,shutdown;} State;
static bool init(PsoApp *app,void *userdata){
 State *s=userdata;s->init++;
 assert(pso_app_ui(app)&&pso_app_window(app)&&pso_app_renderer(app));
 char path[4096];assert(!pso_app_asset_path(app,"../escape",path,sizeof path));
 s->icon=pso_app_texture(app,"assets/pso-glyph-demo-atlas.bmp");if(!s->icon)return false;
 assert(s->icon==pso_app_texture(app,"assets/pso-glyph-demo-atlas.bmp"));
 int v;if(pso_app_pref_read_int(app,"slider",&v)&&v>=0&&v<=100)s->value=v;
 if(s->smoke){assert(!pso_app_pref_write_int(app,"slider",12));SDL_Event e={0};e.type=SDL_USEREVENT;if(SDL_PushEvent(&e)!=1)return false;}
 return true;
}
static bool event(PsoApp *app,const SDL_Event *e,void *userdata){
 State *s=userdata;(void)app;if(e->type==SDL_USEREVENT){s->events++;return true;}return false;
}
static bool draw(PsoApp *app,void *userdata){
 State *s=userdata;Pso *p=pso_app_ui(app);s->draws++;
 pso_panel(p,(SDL_Rect){300,220,1320,640},"PSO SDK / Application services");
 pso_toggle(p,(SDL_Rect){360,360,1200,64},"Example toggle",&s->enabled);
 pso_slider(p,(SDL_Rect){360,450,1200,64},"Example slider",&s->value,0,100);
 pso_image_fit(p,(SDL_Rect){360,535,140,95},s->icon);
 pso_text(p,540,555,pso_app_backend(app)==PSO_APP_GLES?"GLES2 backend":"SDL software backend");
 return !pso_button(p,(SDL_Rect){360,650,1200,64},"Quit")&&!pso_back(p);
}
static void shutdown(PsoApp *app,void *userdata){State *s=userdata;s->shutdown++;if(!s->smoke)pso_app_pref_write_int(app,"slider",s->value);}
int main(int argc,char **argv){
 PsoAppConfig c=pso_app_defaults();c.id="services-example";c.title="PSO App Services";
 for(int i=1;i<argc;i++){
  if(!strcmp(argv[i],"--smoke")){c.hidden=true;c.force_software=true;c.frame_limit=4;c.remember_window=false;}
  else if(!strcmp(argv[i],"--gl-smoke")){c.hidden=true;c.require_gles=true;c.frame_limit=4;c.remember_window=false;}
  else if(!strcmp(argv[i],"--assets")&&i+1<argc)c.assets=argv[++i];else return 2;
 }
 State s={.value=50,.enabled=true,.smoke=c.hidden};PsoAppCallbacks cb={init,event,draw,shutdown};
 int rc=pso_app_run_ex(&c,&cb,&s);
 if(!rc&&c.hidden&&!(s.init==1&&s.events==1&&s.draws==4&&s.shutdown==1))return 1;
 return rc;
}
