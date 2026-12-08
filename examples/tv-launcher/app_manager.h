
/* Manager state is private to the launcher. Draft edits never touch live entries. */
typedef struct {
 PsoList list; TvApp draft; int edit_index,mode,browse_field,add_position;
 PsoTextEntry entries[5]; PsoTextBuffer buffers[5];
 PsoVirtualKeyboardSession keyboard; PsoModal keyboard_modal; int keyboard_field; SDL_Rect keyboard_rect; PsoFileBrowser browser;
 bool changed, writable; char path[4096]; const char *status;
} TvManager;
static TvManager manager;
static void manager_begin(Pso *p,int index){
 TvManager *m=&manager;m->edit_index=index;m->draft=index>=0?apps[index]:(TvApp){0};
 if(index<0){m->draft.position=m->add_position;for(unsigned n=1;n<100000;n++){snprintf(m->draft.id,sizeof m->draft.id,"user-%u",n);if(app_find(m->draft.id)<0)break;}}
 char *fields[]={m->draft.name,m->draft.desc,m->draft.command,m->draft.icon,m->draft.args};
 size_t sizes[]={sizeof m->draft.name,sizeof m->draft.desc,sizeof m->draft.command,sizeof m->draft.icon,sizeof m->draft.args};
 for(int i=0;i<5;i++){pso_text_entry_init(&m->entries[i],false);if(!pso_text_buffer_init(&m->buffers[i],fields[i],sizes[i],sizes[i]-1)){fields[i][0]=0;pso_text_buffer_init(&m->buffers[i],fields[i],sizes[i],sizes[i]-1);}}
 pso_virtual_keyboard_session_dispose(&m->keyboard);pso_virtual_keyboard_session_init(&m->keyboard);m->mode=1;m->status=NULL;pso_focus_reset(p);
}
static bool manager_commit(Launcher *s,const TvApp *next,int count){
 TvManager *m=&manager;
 int old_pages=registry_pages,needed=app_min_pages(next,count);if(needed>registry_pages)registry_pages=needed;
 if(!m->writable||s->test_mode||!app_registry_save(m->path,next,count)){registry_pages=old_pages;m->status="Registry not saved";return false;}
 char ids[3][64]={{0}};for(int i=0;i<3;i++)if(s->slots[i]>=0&&s->slots[i]<app_count)snprintf(ids[i],sizeof ids[i],"%s",apps[s->slots[i]].id);
 memcpy(apps,next,sizeof apps);app_count=count;app_registry_refresh();
 for(int i=0;i<3;i++)s->slots[i]=app_find(ids[i]);

 if(m->list.selected>=app_count)m->list.selected=app_count?app_count-1:0;
 s->previous_app=-1;m->changed=true;m->status="Registry saved";
 if(!tv_settings_save(s))m->status="Registry saved; settings not saved";
 return true;
}
static void manager_exit_editor(Pso *p){
 pso_virtual_keyboard_session_dispose(&manager.keyboard);manager.mode=0;SDL_StopTextInput();pso_focus_reset(p);
}
static bool manager_event(const SDL_Event *e){
 if(manager.mode!=1||manager.keyboard.active)return false;
 for(int i=0;i<5;i++)if(pso_text_entry_event(&manager.entries[i],&manager.buffers[i],e,NULL,NULL))return true;
 return false;
}
static SDL_Rect manager_field_rect(int i){return (SDL_Rect){100,192+i*100,(i==2||i==3)?1220:1440,74};}
static bool manager_open_keyboard(Pso *p,TvManager *m,int i){
 SDL_Rect anchor=manager_field_rect(i),rect;
 if(!pso_keyboard_place((SDL_Rect){48,24,1824,1032},anchor,1500,480,12,PSO_KEYBOARD_QWERTY,&rect))return false;
 if(!pso_virtual_keyboard_session_begin_entry(p,&m->keyboard,&m->entries[i],&m->buffers[i],PSO_KEYBOARD_QWERTY,NULL,NULL))return false;
 m->keyboard_field=i;m->keyboard_rect=rect;
 for(int j=0;j<5;j++)m->entries[j].active=false;
 SDL_StopTextInput();return true;
}
static bool manager_draw(Pso *p,Launcher *s,PsoTheme base){
 TvManager *m=&manager;int index=m->list.selected;
 if(m->mode==2){
  pso_text(p,100,170,tv_tr("Choose file"));int r=pso_file_browser(p,(SDL_Rect){100,230,1720,680},&m->browser);
  if(r){if(r>0&&!pso_text_buffer_set(&m->buffers[m->browse_field],m->browser.result,NULL,NULL))m->status="Path too long";m->mode=1;pso_focus_reset(p);}return false;
 }
 if(m->mode==1){
  static const char *const labels[]={"Name","Description","Executable","Icon path","Arguments"};bool active=false;
  if(m->keyboard.active){
   /* The form remains visible, but only the keyboard receives input. */
   for(int i=0;i<5;i++){
    PsoTextBuffer *buf=i==m->keyboard_field?&m->keyboard.draft:&m->buffers[i];
    pso_text_entry(p,manager_field_rect(i),tv_tr(labels[i]),&m->entries[i],buf);
   }
   pso_modal_foreground(p);PsoTheme parent;pso_get_theme(p,&parent);pso_theme(p,pso_theme_opacity(base,pso_opacity_level(s->opacity,s->opacity_ratio,3)));
   int result=pso_virtual_keyboard_session(p,m->keyboard_rect,&m->keyboard);
   pso_theme(p,parent);pso_modal_end(p,&m->keyboard_modal,result!=0);return false;
  }
  for(int i=0;i<5;i++){
   SDL_Rect field=manager_field_rect(i);int y=field.y;
   bool editing=pso_text_entry(p,field,tv_tr(labels[i]),&m->entries[i],&m->buffers[i]);active|=editing;
   bool request=pso_text_entry_take_virtual_request(&m->entries[i]);
   bool manual=pso_button(p,(SDL_Rect){field.x+field.w+16,y,200,74},tv_tr("Keyboard"));
   if(pso_keyboard_should_open(s->keyboard_mode,request,editing,manual)){
    if(manager_open_keyboard(p,m,i))return false;
   }else if(request){m->entries[i].active=true;active=true;}
   if((i==2||i==3)&&pso_button(p,(SDL_Rect){1560,y,260,74},tv_tr("Browse"))){
    const char *start=i==2?"/usr/bin":SDL_getenv("HOME");if(!start)start="/";
    if(pso_file_browser_open(&m->browser,start,false)){m->mode=2;m->browse_field=i;for(int j=0;j<5;j++)m->entries[j].active=false;pso_focus_reset(p);}else m->status="Cannot open directory";
   }
  }
  if(active&&m->mode==1&&!m->keyboard.active){if(!SDL_IsTextInputActive())SDL_StartTextInput();}else if(SDL_IsTextInputActive())SDL_StopTextInput();
  if(pso_button(p,(SDL_Rect){100,735,840,74},tv_tr("Save application"))){
   TvApp next[N];memcpy(next,apps,sizeof next);int n=app_count;int i=m->edit_index;
   if(i<0)i=n++;
   if(n>N||i<0||i>=N||!app_record_valid(&m->draft))m->status="Invalid application fields";
   else {next[i]=m->draft;if(manager_commit(s,next,n)){m->list.selected=i;s->grid_page=(m->draft.position-1)/TV_CELLS;s->apps.selected=(m->draft.position-1)%TV_CELLS;manager_exit_editor(p);return true;}}
  }
  if(pso_button(p,(SDL_Rect){980,735,840,74},tv_tr("Cancel"))||pso_back(p)){manager_exit_editor(p);return true;}
  return false;
 }
 if(m->mode==3){
  pso_text(p,100,220,tv_tr("Remove application?"));pso_text(p,100,310,apps[index].name);
  if(pso_button(p,(SDL_Rect){100,450,840,90},tv_tr("Remove application"))){TvApp next[N];memcpy(next,apps,sizeof next);memmove(next+index,next+index+1,(size_t)(app_count-index-1)*sizeof *next);memset(next+app_count-1,0,sizeof *next);if(manager_commit(s,next,app_count-1)){m->mode=0;pso_focus_reset(p);return true;}}
  if(pso_button(p,(SDL_Rect){980,450,840,90},tv_tr("Cancel"))||pso_back(p)){m->mode=0;pso_focus_reset(p);return true;}return false;
 }
 return true;
}
