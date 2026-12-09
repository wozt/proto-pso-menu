#ifndef PSO_PROCESS_H
#define PSO_PROCESS_H
/* Caller-owned process table. Only direct children are tracked; no PID files,
 * shell commands, process-name matching or signals to unrelated processes. */
#include <stdbool.h>
#include <string.h>
#include <errno.h>
#if defined(__unix__)
#include <sys/types.h>
#include <sys/wait.h>
#include <spawn.h>
#include <signal.h>
#include <unistd.h>
extern char **environ;
/* POSIX declaration also on strict C11 builds without feature-test macros. */
extern int kill(pid_t, int);
#endif
#define PSO_PROCESS_CAPACITY 32
typedef struct { long pid; char id[64]; bool stopping; } PsoProcess;
typedef struct { PsoProcess entries[PSO_PROCESS_CAPACITY]; } PsoProcessTable;
static inline void pso_process_poll(PsoProcessTable *t){
#if defined(__unix__)
 for(int i=0;i<PSO_PROCESS_CAPACITY;i++){
  PsoProcess *p=&t->entries[i];if(p->pid<=0)continue;
  pid_t r=waitpid((pid_t)p->pid,NULL,WNOHANG);
  if(r==(pid_t)p->pid||(r<0&&errno==ECHILD))memset(p,0,sizeof *p);
 }
#else
 (void)t;
#endif
}
static inline PsoProcess *pso_process_find(PsoProcessTable *t,const char *id){
 pso_process_poll(t);
 if(!id||!*id)return NULL;
 for(int i=0;i<PSO_PROCESS_CAPACITY;i++)if(t->entries[i].pid>0&&!strcmp(t->entries[i].id,id))return &t->entries[i];
 return NULL;
}
/* 0 success, EALREADY duplicate, ENOSPC capacity, otherwise errno. */
static inline int pso_process_start(PsoProcessTable *t,const char *id,const char *path,char *const argv[]){
 if(!id||!*id||strlen(id)>=sizeof t->entries[0].id||!path||!*path||!argv||!argv[0])return EINVAL;
 if(pso_process_find(t,id))return EALREADY;
#if defined(__unix__)
 for(int i=0;i<PSO_PROCESS_CAPACITY;i++)if(!t->entries[i].pid){
  pid_t pid;int rc=posix_spawn(&pid,path,NULL,NULL,argv,environ);if(rc)return rc;
  PsoProcess *p=&t->entries[i];p->pid=(long)pid;strcpy(p->id,id);p->stopping=false;return 0;
 }
 return ENOSPC;
#else
 return ENOSYS;
#endif
}
static inline bool pso_process_stop(PsoProcessTable *t,const char *id){
 PsoProcess *p=pso_process_find(t,id);
#if defined(__unix__)
 if(!p)return false;
 /* Unreaped direct children retain their PID, even if they just exited. */
 if(kill((pid_t)p->pid,SIGTERM)!=0)return false;
 p->stopping=true;return true;
#else
 (void)p;return false;
#endif
}
#endif
