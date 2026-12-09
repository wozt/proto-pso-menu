#ifndef TV_APP_REGISTRY_H
#define TV_APP_REGISTRY_H
#ifndef TV_APP_TR
#define TV_APP_TR(x) (x)
#endif
#include <sys/stat.h>
#include "../../include/pso_process.h"
#include <time.h>
#if defined(__unix__)
#include <unistd.h>
#include <spawn.h>
#include <sys/wait.h>
extern char **environ;
#endif
#define TV_COLS 6
#define TV_ROWS 3
#define TV_CELLS (TV_COLS*TV_ROWS)
#define TV_MAX_PAGES 16
#define N (TV_CELLS*TV_MAX_PAGES)
static int registry_pages=3;
#define TV_APP_DEFAULT_COUNT 8
#define TV_APP_MAX_CHILDREN 32
typedef struct {char id[64],name[96],desc[512],command[256],icon[256],args[512];int position;} TvApp;
static TvApp apps[N];
static const char *names[N],*descriptions[N];
static int app_count;
static const char *const legacy_ids[]={"calculator","media","files","terminal","music","photos","network","system"};
static int app_find(const char *id){for(int i=0;i<app_count;i++)if(!strcmp(apps[i].id,id))return i;return -1;}
static bool app_id_valid(const char *s){if(!*s)return false;for(;*s;s++)if(!((*s>='a'&&*s<='z')||(*s>='0'&&*s<='9')||*s=='-'||*s=='_'))return false;return true;}

/* Arguments are parsed into argv, never interpreted by a shell. */
#define TV_ARG_MAX 16
static bool app_args_parse(const char *src,char buf[512],char *argv[TV_ARG_MAX+1]){
 size_t pos=0;int count=0;
 while(*src){
  while(*src==' '||*src=='\t')src++;
  if(!*src)break;
  if(count==TV_ARG_MAX)return false;
  argv[count++]=buf+pos;char quote=0;
  while(*src){char c=*src++;
   if(!quote&&(c==' '||c=='\t'))break;
   if(c=='\\'&&quote!='\''){if(!*src)return false;c=*src++;}
   else if(c=='\''||c=='"'){if(!quote){quote=c;continue;}if(quote==c){quote=0;continue;}}
   if(pos>=511)return false;
   buf[pos++]=c;
  }
  if(quote||pos>=512)return false;
  buf[pos++]=0;
 }
 argv[count]=NULL;return true;
}
static bool app_field_valid(const char *s){return s&&!strpbrk(s,"|\r\n\t");}
static bool app_record_valid(const TvApp *a){
 char buf[512],*argv[TV_ARG_MAX+1];
 return app_id_valid(a->id)&&*a->name&&*a->command&&app_field_valid(a->name)&&app_field_valid(a->desc)&&app_field_valid(a->command)&&app_field_valid(a->icon)&&app_field_valid(a->args)&&app_args_parse(a->args,buf,argv);
}
static void app_registry_refresh(void){for(int i=0;i<N;i++){names[i]=i<app_count?apps[i].name:NULL;descriptions[i]=i<app_count?apps[i].desc:"";}}
/* Position is one-based; legacy records are assigned sequential positions. */
static int app_at(int position){for(int i=0;i<app_count;i++)if(apps[i].position==position)return i;return -1;}
static int app_min_pages(const TvApp *list,int count){int pages=1;for(int i=0;i<count;i++){int p=(list[i].position+TV_CELLS-1)/TV_CELLS;if(p>pages)pages=p;}return pages;}
static int app_free_position(void){for(int i=1;i<=registry_pages*TV_CELLS;i++)if(app_at(i)<0)return i;return registry_pages<TV_MAX_PAGES?registry_pages*TV_CELLS+1:0;}
static bool app_registry_save(const char *path,const TvApp *list,int count){
 if(!path||!*path||strlen(path)>=4096||count<0||count>N||registry_pages<1||registry_pages>TV_MAX_PAGES||app_min_pages(list,count)>registry_pages)return false;
 for(int i=0;i<count;i++){if(!app_record_valid(&list[i])||list[i].position<1||list[i].position>N)return false;for(int j=0;j<i;j++)if(!strcmp(list[i].id,list[j].id)||list[i].position==list[j].position)return false;}
 char tmp[4100];snprintf(tmp,sizeof tmp,"%s.tmp",path);FILE *f=fopen(tmp,"wb");if(!f)return false;
 bool ok=fprintf(f,"# PSO TV registry: id|name|description|executable|icon|arguments|position\n# pages=%d\n# columns=6\n",registry_pages)>0;
 for(int i=0;i<count&&ok;i++){const TvApp *a=&list[i];ok=fprintf(f,"%s|%s|%s|%s|%s|%s|%d\n",a->id,a->name,a->desc,a->command,a->icon,a->args,a->position)>0;}
 if(fclose(f))ok=false;
 if(ok&&!rename(tmp,path))return true;
 remove(tmp);return false;
}

static bool app_registry_load(const char *path){
 FILE *fp=fopen(path,"r");if(!fp)return false;
 TvApp temp[N]={0};int n=0,pages=3;char line[2048];bool ok=true,explicit_pages=false,explicit_columns=false;int columns=4;
 while(fgets(line,sizeof line,fp)){
  size_t len=strlen(line);if(!len||line[len-1]!='\n'){ok=false;break;}line[--len]=0;if(len&&line[len-1]=='\r')line[--len]=0;
  if(!strncmp(line,"# pages=",8)){char *end=NULL;long v=strtol(line+8,&end,10);if(explicit_pages||end==line+8||*end||v<1||v>TV_MAX_PAGES){ok=false;break;}pages=(int)v;explicit_pages=true;continue;}
  if(!strncmp(line,"# columns=",10)){if(explicit_columns||n||strcmp(line+10,"6")){ok=false;break;}columns=6;explicit_columns=true;continue;}
  if(!len||line[0]=='#')continue;
  if(n>=N){ok=false;break;}
  char *parts[5]={line};for(int j=1;j<5;j++){char *sep=strchr(parts[j-1],'|');if(!sep){ok=false;break;}*sep=0;parts[j]=sep+1;}
  if(!ok||!app_id_valid(parts[0])||!*parts[1]||!*parts[3]){ok=false;break;}
  char *args=strchr(parts[4],'|');char *position=NULL;if(args){*args++=0;position=strchr(args,'|');if(position)*position++=0;}else args="";
  temp[n].position=n+1;if(position){char *end=NULL;long v=strtol(position,&end,10);if(end==position||*end||v<1||v>N){ok=false;break;}if(columns==4){if(v>12*TV_MAX_PAGES){ok=false;break;}int old=(int)v-1;v=(old/12)*TV_CELLS+((old%12)/4)*TV_COLS+old%4+1;}temp[n].position=(int)v;}
  char *dest[]={temp[n].id,temp[n].name,temp[n].desc,temp[n].command,temp[n].icon,temp[n].args};size_t cap[]={64,96,512,256,256,512};
  for(int j=0;j<6;j++){const char *v=j==5?args:parts[j];if(strlen(v)>=cap[j]){ok=false;break;}strcpy(dest[j],v);}
  if(ok&&!app_record_valid(&temp[n]))ok=false;
  for(int j=0;j<n;j++)if(!strcmp(temp[j].id,temp[n].id)||temp[j].position==temp[n].position)ok=false;
  if(!ok)break;
  n++;
 }
 if(ferror(fp))ok=false;
 fclose(fp);if(!ok||(!n&&!explicit_pages))return false;
 int needed=app_min_pages(temp,n);if(explicit_pages&&needed>pages)return false;if(needed>pages)pages=needed;
 memcpy(apps,temp,sizeof apps);app_count=n;registry_pages=pages;
 app_registry_refresh();
 return true;
}
static bool app_resolve(const char *cmd,char *out,size_t cap){
#if defined(__unix__)
 if(strchr(cmd,'/')){if(cmd[0]!='/'||access(cmd,X_OK)||strlen(cmd)>=cap)return false;struct stat st;if(stat(cmd,&st)||!S_ISREG(st.st_mode))return false;strcpy(out,cmd);return true;}
 const char *p=getenv("PATH");if(!p)return false;
 while(*p){const char *end=strchr(p,':');size_t len=end?(size_t)(end-p):strlen(p);if(len&&len<4096){int k=snprintf(out,cap,"%.*s/%s",(int)len,p,cmd);struct stat st;if(k>0&&(size_t)k<cap&&!access(out,X_OK)&&!stat(out,&st)&&S_ISREG(st.st_mode))return true;}if(!end)break;p=end+1;}
#else
 (void)cmd;(void)out;(void)cap;
#endif
 return false;
}
static PsoProcessTable app_processes;
static void app_reap(void){pso_process_poll(&app_processes);}
static PsoProcess *app_running(int index){return index>=0&&index<app_count?pso_process_find(&app_processes,apps[index].id):NULL;}
static const char *app_launch(int index,bool test){
 if(index<0||index>=app_count)return "No application assigned";
 if(test)return "Launch suppressed in smoke test";
 if(app_running(index))return "Application already running";
 char path[4096];if(!app_resolve(apps[index].command,path,sizeof path))return "Application not installed or not executable";
 char argbuf[512],*argv[TV_ARG_MAX+2];argv[0]=path;
 if(!app_args_parse(apps[index].args,argbuf,argv+1))return "Invalid application fields";
 int rc=pso_process_start(&app_processes,apps[index].id,path,argv);
 if(rc==ENOSPC)return "Too many running applications";
 if(rc==EALREADY)return "Application already running";
 if(rc==ENOSYS)return "Application launching unavailable on this platform";
 if(rc){fprintf(stderr,"Launch %s: %s\n",path,strerror(rc));return "Application launch failed";}
 return "Application started";
}
static void app_info(int i,char *path,size_t cap,char *info,size_t size){
 struct stat st;if(!app_resolve(apps[i].command,path,cap)||stat(path,&st)){snprintf(path,cap,"%s",apps[i].command);snprintf(info,size,"%s",TV_APP_TR("Not installed"));return;}
 char date[32]="unknown";struct tm *tm=localtime(&st.st_mtime);if(tm)strftime(date,sizeof date,"%Y-%m-%d",tm);
 snprintf(info,size,"%lld %s / %s",(long long)st.st_size,TV_APP_TR("bytes"),TV_APP_TR(date));
}
#endif
