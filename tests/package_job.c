#define _POSIX_C_SOURCE 200809L
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <time.h>
#include <assert.h>
#if defined(__unix__)
extern char **environ;
#endif
typedef struct {char id[64],name[96],desc[512],command[256],icon[256],args[512];int position;} TvApp;
static char package_tool[4096];
static bool app_record_valid(const TvApp *a){return a->id[0]&&a->name[0]&&a->command[0];}
#include "../examples/tv-launcher/package_job.h"
static void tick(void){struct timespec t={0,10000000};nanosleep(&t,NULL);}
int main(int argc,char **argv){
#if defined(__unix__)
 assert(argc==2&&strlen(argv[1])<sizeof package_tool);strcpy(package_tool,argv[1]);
 assert(package_job_start(PACKAGE_PREVIEW,"preview","fixture",NULL,false,NULL,true));
 int i=0;for(;i<500&&!package_job_poll();i++)tick();
 assert(i<500&&package_job.success&&package_job.has_record&&package_job.bytes==100&&package_job.total==100);
 assert(!strcmp(package_job.result.id,"fixture"));
 assert(package_job_start(PACKAGE_INSTALL,"cancel","fixture",NULL,false,NULL,true));
 package_job_cancel();for(i=0;i<500&&!package_job_poll();i++)tick();
 assert(i<500&&!package_job.success&&package_job.cancelled&&package_job.cancel_requested);
 assert(package_job_start(PACKAGE_UPDATE,"commit","fixture",NULL,false,NULL,true));
 for(i=0;i<500&&!package_job_poll();i++)tick();
 assert(i<500&&package_job.success&&package_job.commit_seen&&!package_job.cancellable);
 puts("PSO asynchronous package bridge OK");return 0;
#else
 (void)argc;(void)argv;return 77;
#endif
}
