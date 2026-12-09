#define _POSIX_C_SOURCE 200809L
#include "pso_process.h"
#include <assert.h>
#include <stdio.h>
#include <time.h>
int main(int argc,char **argv){
#if defined(__unix__)
 if(argc==2)return 0;
 PsoProcessTable t={0};char *args[]={argv[0],"child",NULL};
 assert(pso_process_start(&t,"exit",argv[0],args)==0);
 /* Use a long-lived direct child for duplicate and stop checks. */
 char *sleep_args[]={"/bin/sleep","30",NULL};
 assert(pso_process_start(&t,"stable-id","/bin/sleep",sleep_args)==0);
 assert(pso_process_start(&t,"stable-id","/bin/sleep",sleep_args)==EALREADY);
 assert(pso_process_find(&t,"stable-id"));assert(!pso_process_stop(&t,"unknown"));
 assert(pso_process_stop(&t,"stable-id"));
 for(int i=0;i<2000&&(pso_process_find(&t,"stable-id")||pso_process_find(&t,"exit"));i++){
  struct timespec ts={0,1000000};nanosleep(&ts,NULL);
 }
 assert(!pso_process_find(&t,"stable-id"));assert(!pso_process_find(&t,"exit"));
#else
 (void)argc;(void)argv;
#endif
 puts("Process lifecycle OK");return 0;
}
