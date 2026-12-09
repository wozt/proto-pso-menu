#ifndef TV_PACKAGE_JOB_H
#define TV_PACKAGE_JOB_H
/* Included after app_registry.h and the package_tool path. Single UI thread. */
#if defined(__unix__)
#include <fcntl.h>
#include <unistd.h>
#include <sys/wait.h>
#include <spawn.h>
#endif

typedef enum { PACKAGE_PREVIEW=1, PACKAGE_INSTALL, PACKAGE_UPDATE, PACKAGE_REMOVE,
               PACKAGE_FINISH, PACKAGE_ABORT } PackageKind;
typedef struct {
 PackageKind kind;
 bool active, success, cancel_requested, cancelled, cancellable, commit_seen;
 bool protocol_ok, has_record;
 unsigned phase;
 unsigned long long bytes,total;
 TvApp result;
#if defined(__unix__)
 pid_t pid;int output,control;
 char line[2048];size_t used;
#endif
} PackageJob;
static PackageJob package_job;

static bool package_parse_record(char *line,TvApp *out){
 TvApp d={0};char *fields[]={d.id,d.name,d.desc,d.command,d.icon,d.args};
 size_t caps[]={64,96,512,256,256,512};char *v=line;
 for(int i=0;i<6;i++){
  char *sep=strchr(v,'|');if(i<5){if(!sep)return false;*sep=0;}else if(sep)return false;
  if(strlen(v)>=caps[i])return false;
  strcpy(fields[i],v);if(i<5)v=sep+1;
 }
 if(!app_record_valid(&d))return false;
 *out=d;return true;
}

#if defined(__unix__)
static void package_fd_close(int *fd){if(*fd>=0){close(*fd);*fd=-1;}}
static bool package_pipe(int fd[2]){
 if(pipe(fd))return false;
 for(int i=0;i<2;i++){
  if(fd[i]<=STDERR_FILENO){int copy=fcntl(fd[i],F_DUPFD,3);close(fd[i]);fd[i]=copy;if(copy<0)goto fail;}
  if(fcntl(fd[i],F_SETFD,FD_CLOEXEC)<0)goto fail;
 }
 return true;
 fail:package_fd_close(&fd[0]);package_fd_close(&fd[1]);return false;
}
static void package_job_line(PackageJob *j){
 j->line[j->used]=0;
 if(!strcmp(j->line,"@commit")){j->commit_seen=true;j->cancellable=false;}
 else if(!strcmp(j->line,"@cancelled"))j->cancelled=true;
 else if(!strncmp(j->line,"@progress ",10)){
  unsigned phase;unsigned long long bytes,total;char extra;
  if(sscanf(j->line+10,"%u %llu %llu %c",&phase,&bytes,&total,&extra)!=3||phase<1||phase>3||bytes>total||total>512ULL*1024*1024)j->protocol_ok=false;
  else{j->phase=phase;j->bytes=bytes;j->total=total;}
 }else if(j->has_record||!package_parse_record(j->line,&j->result))j->protocol_ok=false;
 else j->has_record=true;
 j->used=0;
}
#endif

static bool package_job_start(PackageKind kind,const char *verb,const char *path,
 const char *id,bool allow_downgrade,const char *expected,bool cancellable){
 if(package_job.active)return false;
 package_job=(PackageJob){.kind=kind,.cancellable=cancellable,.protocol_ok=true};
#if defined(__unix__)
 PackageJob *j=&package_job;int out[2]={-1,-1},ctl[2]={-1,-1};
 j->output=j->control=-1;
 if(!package_pipe(out)||!package_pipe(ctl))goto fail;
 int flags=fcntl(out[0],F_GETFL);if(flags<0||fcntl(out[0],F_SETFL,flags|O_NONBLOCK)<0)goto fail;
 posix_spawn_file_actions_t actions;if(posix_spawn_file_actions_init(&actions))goto fail;
 int err=posix_spawn_file_actions_adddup2(&actions,out[1],STDOUT_FILENO);
 if(!err)err=posix_spawn_file_actions_adddup2(&actions,ctl[0],STDIN_FILENO);
 for(int i=0;i<2&&!err;i++){
  err=posix_spawn_file_actions_addclose(&actions,out[i]);
  if(!err)err=posix_spawn_file_actions_addclose(&actions,ctl[i]);
 }
 char *argv[12]={"python3",package_tool,"--job",(char*)verb,(char*)path};int n=5;
 if(id)argv[n++]=(char*)id;
 if(allow_downgrade)argv[n++]="--allow-downgrade";
 if(expected){argv[n++]="--expected-manifest";argv[n++]=(char*)expected;}
 argv[n]=NULL;
 if(!err)err=posix_spawnp(&j->pid,"python3",&actions,NULL,argv,environ);
 posix_spawn_file_actions_destroy(&actions);
 if(err)goto fail;
 package_fd_close(&out[1]);package_fd_close(&ctl[0]);
 j->output=out[0];j->control=ctl[1];j->active=true;return true;
 fail:package_fd_close(&out[0]);package_fd_close(&out[1]);package_fd_close(&ctl[0]);package_fd_close(&ctl[1]);return false;
#else
 (void)verb;(void)path;(void)id;(void)allow_downgrade;(void)expected;return false;
#endif
}

static void package_job_cancel(void){
#if defined(__unix__)
 PackageJob *j=&package_job;
 if(j->active&&j->cancellable&&!j->commit_seen){j->cancel_requested=true;j->cancellable=false;package_fd_close(&j->control);}
#endif
}

/* Returns true exactly once when the child is reaped. Reads at most 16 KiB
 * per frame, even if a buggy helper floods its output. Never waits for I/O. */
static bool package_job_poll(void){
#if defined(__unix__)
 PackageJob *j=&package_job;if(!j->active)return false;
 for(int turn=0;turn<16&&j->output>=0;turn++){
  char buf[1024];ssize_t n=read(j->output,buf,sizeof buf);
  if(n<0){if(errno==EINTR)continue;if(errno==EAGAIN||errno==EWOULDBLOCK)break;j->protocol_ok=false;package_fd_close(&j->output);break;}
  if(!n){package_fd_close(&j->output);break;}
  for(ssize_t i=0;i<n;i++){
   if(buf[i]=='\n')package_job_line(j);
   else if(!buf[i]||j->used+1>=sizeof j->line)j->protocol_ok=false;
   else j->line[j->used++]=buf[i];
  }
 }
 if(j->output>=0)return false;
 int status=0;pid_t got=waitpid(j->pid,&status,WNOHANG);
 if(!got||(got<0&&errno==EINTR))return false;
 j->success=got==j->pid&&WIFEXITED(status)&&WEXITSTATUS(status)==0&&j->protocol_ok&&j->has_record&&!j->used;
 package_fd_close(&j->control);j->active=false;return true;
#else
 return false;
#endif
}
#endif
