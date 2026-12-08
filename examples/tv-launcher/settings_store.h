#ifndef TV_SETTINGS_STORE_H
#define TV_SETTINGS_STORE_H
static bool tv_settings_valid(const int v[11]){
 if(v[0]<0||v[0]>=15||v[1]<0||v[1]>=TV_LANG_COUNT||v[2]<0||v[2]>=3||v[3]<0||v[3]>100)return false;
 for(int i=4;i<8;i++)if(v[i]!=0&&v[i]!=1)return false;
 for(int i=8;i<11;i++){if(v[i]<-1||v[i]>=app_count)return false;for(int j=8;j<i;j++)if(v[i]>=0&&v[i]==v[j])return false;}
 return true;
}
static bool tv_settings_path(char *out,size_t size){char *dir=SDL_GetPrefPath("wozt","pso-tv-launcher");if(!dir)return false;int n=snprintf(out,size,"%ssettings.conf",dir);SDL_free(dir);return n>=0&&(size_t)n<size;}
static bool tv_settings_save_path(const Launcher *s,const char *path){
 char tmp[4100];if(strlen(path)>=4096)return false;
 int v[11]={s->theme,s->language,s->rate,s->opacity,s->cyber_on,s->grid,s->glyphs,s->crt,s->slots[0],s->slots[1],s->slots[2]};if(!tv_settings_valid(v))return false;
 if(s->opacity_ratio<20||s->opacity_ratio>50||s->cyber_alpha<0||s->cyber_alpha>100)return false;
 snprintf(tmp,sizeof tmp,"%s.tmp",path);FILE *fp=fopen(tmp,"w");if(!fp)return false;
 bool ok=fputs("PSO_TV_SETTINGS_V6\n",fp)>=0;
 for(int i=0;i<8&&ok;i++)ok=fprintf(fp,"%d\n",v[i])>0;
 for(int i=8;i<11&&ok;i++)ok=fprintf(fp,"%s\n",v[i]<0?"-":apps[v[i]].id)>0;
 if(ok)ok=s->keyboard_mode>=0&&s->keyboard_mode<=2&&fprintf(fp,"%d\n",s->keyboard_mode)>0;
 if(ok)ok=fprintf(fp,"%d\n%d\n",s->opacity_ratio,s->cyber_alpha)>0;
 if(fclose(fp)!=0)ok=false;
 if(ok&&rename(tmp,path)==0)return true;
 remove(tmp);return false;
}
static bool tv_settings_load_path(Launcher *s,const char *path){
 char line[80];FILE *fp=fopen(path,"r");if(!fp)return false;
 bool ok=fgets(line,sizeof line,fp)!=NULL;bool v1=ok&&!strcmp(line,"PSO_TV_SETTINGS_V1\n");bool v3=ok&&!strcmp(line,"PSO_TV_SETTINGS_V3\n");bool v4=ok&&!strcmp(line,"PSO_TV_SETTINGS_V4\n");bool v5=ok&&!strcmp(line,"PSO_TV_SETTINGS_V5\n");bool v6=ok&&!strcmp(line,"PSO_TV_SETTINGS_V6\n");ok=ok&&(v1||v3||v4||v5||v6||!strcmp(line,"PSO_TV_SETTINGS_V2\n"));int v[11]={0},keyboard_mode=0,ratio=20,cyber_alpha=25;
 for(int i=0;i<11&&ok;i++){
  if(!fgets(line,sizeof line,fp)){ok=false;break;}
  if(i<8||v1){char *end=NULL;long n=strtol(line,&end,10);if(end==line||strcmp(end,"\n")||n< -1||n>100){ok=false;break;}if(i>=8){if(n>=TV_APP_DEFAULT_COUNT){ok=false;break;}v[i]=n<0?-1:app_find(legacy_ids[n]);}else v[i]=(int)n;}
  else{size_t n=strlen(line);if(!n||line[n-1]!='\n'){ok=false;break;}line[n-1]=0;if(strcmp(line,"-")&&!app_id_valid(line)){ok=false;break;}v[i]=app_find(line);}
 }
 if(ok&&(v3||v4||v5||v6)){if(!fgets(line,sizeof line,fp)||strlen(line)!=2||line[0]<'0'||line[0]>'2'||line[1]!='\n')ok=false;else keyboard_mode=line[0]-'0';}
 if(v4)for(int i=0;i<3&&ok;i++){
  if(!fgets(line,sizeof line,fp)){ok=false;break;}
  char *end=NULL;long n=strtol(line,&end,10);
  if(end==line||strcmp(end,"\n")||n<0||n>100){ok=false;break;}(void)n;
 }
 if(ok&&(v5||v6)){
  if(!fgets(line,sizeof line,fp))ok=false;
  else {char *end=NULL;long n=strtol(line,&end,10);if(end==line||strcmp(end,"\n")||n<20||n>50)ok=false;else ratio=(int)n;}
 }
 if(ok&&v6){
  if(!fgets(line,sizeof line,fp))ok=false;
  else{char *end=NULL;long n=strtol(line,&end,10);if(end==line||strcmp(end,"\n")||n<0||n>100)ok=false;else cyber_alpha=(int)n;}
 }
 if(ok&&fgetc(fp)!=EOF)ok=false;
 if(ferror(fp))ok=false;
 fclose(fp);if(!ok||!tv_settings_valid(v))return false;
 s->keyboard_mode=keyboard_mode;s->theme=v[0];s->language=v[1];s->rate=v[2];s->opacity=v[3];s->opacity_ratio=ratio;s->cyber_alpha=cyber_alpha;s->cyber_on=v[4]!=0;s->grid=v[5];s->glyphs=v[6];s->crt=v[7];for(int i=0;i<3;i++)s->slots[i]=v[8+i];return true;
}
static inline bool tv_settings_save(const Launcher *s){char path[4096];return tv_settings_path(path,sizeof path)&&tv_settings_save_path(s,path);}
static inline bool tv_settings_load(Launcher *s){char path[4096];return tv_settings_path(path,sizeof path)&&tv_settings_load_path(s,path);}
#endif
