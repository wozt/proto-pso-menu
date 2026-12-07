#ifndef TV_APP_REGISTRY_H
#define TV_APP_REGISTRY_H
#ifndef TV_APP_TR
#define TV_APP_TR(x) (x)
#endif
#include <sys/stat.h>
#include <time.h>
#if defined(__unix__)
#include <unistd.h>
#include <spawn.h>
#include <sys/wait.h>
extern char **environ;
#endif
#define N 12
#define TV_APP_DEFAULT_COUNT 8
#define TV_APP_MAX_CHILDREN 32
typedef struct {char id[64],name[96],desc[512],command[256],icon[256];} TvApp;
static TvApp apps[N];
static const char *names[N],*descriptions[N];
static int app_count;
static const char *const legacy_ids[]={"calculator","media","files","terminal","music","photos","network","system"};
static int app_find(const char *id){for(int i=0;i<app_count;i++)if(!strcmp(apps[i].id,id))return i;return -1;}
static bool app_id_valid(const char *s){if(!*s)return false;for(;*s;s++)if(!((*s>='a'&&*s<='z')||(*s>='0'&&*s<='9')||*s=='-'||*s=='_'))return false;return true;}
static bool app_registry_load(const char *path){
 FILE *fp=fopen(path,"r");if(!fp)return false;
 TvApp temp[N]={0};int n=0;char line[1400];bool ok=true;
 while(fgets(line,sizeof line,fp)){
  size_t len=strlen(line);if(!len||line[len-1]!='\n'){ok=false;break;}line[--len]=0;if(len&&line[len-1]=='\r')line[--len]=0;
  if(!len||line[0]=='#')continue;
  if(n>=N){ok=false;break;}
  char *parts[5]={line};for(int j=1;j<5;j++){char *sep=strchr(parts[j-1],'|');if(!sep){ok=false;break;}*sep=0;parts[j]=sep+1;}
  if(!ok||strchr(parts[4],'|')||!app_id_valid(parts[0])||!*parts[1]||!*parts[3]){ok=false;break;}
  char *dest[]={temp[n].id,temp[n].name,temp[n].desc,temp[n].command,temp[n].icon};size_t cap[]={64,96,512,256,256};
  for(int j=0;j<5;j++){if(strlen(parts[j])>=cap[j]){ok=false;break;}strcpy(dest[j],parts[j]);}
  for(int j=0;j<n;j++)if(!strcmp(temp[j].id,temp[n].id))ok=false;
  if(!ok)break;
  n++;
 }
 if(ferror(fp))ok=false;
 fclose(fp);if(!ok||!n)return false;
 memcpy(apps,temp,sizeof apps);app_count=n;
 for(int i=0;i<N;i++){names[i]=i<n?apps[i].name:NULL;descriptions[i]=i<n?apps[i].desc:"";}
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
#if defined(__unix__)
static pid_t children[TV_APP_MAX_CHILDREN];
static void app_reap(void){for(int i=0;i<TV_APP_MAX_CHILDREN;i++)if(children[i]>0){pid_t r=waitpid(children[i],NULL,WNOHANG);if(r!=0)children[i]=0;}}
#else
static void app_reap(void){}
#endif
static const char *app_launch(int index,bool test){
 if(index<0||index>=app_count)return "No application assigned";
 if(test)return "Launch suppressed in smoke test";
 char path[4096];if(!app_resolve(apps[index].command,path,sizeof path))return "Application not installed or not executable";
#if defined(__unix__)
 app_reap();int slot=-1;for(int i=0;i<TV_APP_MAX_CHILDREN;i++)if(!children[i]){slot=i;break;}if(slot<0)return "Too many running applications";
 char *argv[]={path,NULL};pid_t pid;int rc=posix_spawn(&pid,path,NULL,NULL,argv,environ);if(rc){fprintf(stderr,"Launch %s: %s\n",path,strerror(rc));return "Application launch failed";}children[slot]=pid;return "Application started";
#else
 return "Application launching unavailable on this platform";
#endif
}
static void app_info(int i,char *path,size_t cap,char *info,size_t size){
 struct stat st;if(!app_resolve(apps[i].command,path,cap)||stat(path,&st)){snprintf(path,cap,"%s",apps[i].command);snprintf(info,size,"%s",TV_APP_TR("Not installed"));return;}
 char date[32]="unknown";struct tm *tm=localtime(&st.st_mtime);if(tm)strftime(date,sizeof date,"%Y-%m-%d",tm);
 snprintf(info,size,"%lld %s / %s",(long long)st.st_size,TV_APP_TR("bytes"),TV_APP_TR(date));
}
#endif
