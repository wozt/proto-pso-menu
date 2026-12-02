#ifndef PSO_DEMO_BENCHMARK_STATS_H
#define PSO_DEMO_BENCHMARK_STATS_H
#include <stdio.h>
#include <stdlib.h>
#include <SDL.h>
typedef struct { double cpu, present, frame; } DemoBenchSample;
static inline int demo_bench_compare(const void *a,const void *b)
{
    double x=((const DemoBenchSample *)a)->frame,y=((const DemoBenchSample *)b)->frame;
    return (x>y)-(x<y);
}
static inline void demo_bench_report(DemoBenchSample *samples,int n,const char *backend,
                                    const char *scene,const char *crt,int w,int h,
                                    const char *vsync,const char *renderer)
{
    if(n<=0)return;
    double cpu=0,present=0,frame=0;
    for(int i=0;i<n;++i){cpu+=samples[i].cpu;present+=samples[i].present;frame+=samples[i].frame;}
    qsort(samples,(size_t)n,sizeof *samples,demo_bench_compare);
    printf("PSO_BENCH\t%s\t%s\t%s\t%dx%d\t%s\t%s\t%d\t%.3f\t%.3f\t%.3f\t%.3f\t%.3f\t%.3f\t%.2f\n",
           backend,scene,crt,w,h,vsync,renderer,n,cpu/n,present/n,frame/n,
           (samples[(n-1)/2].frame+samples[n/2].frame)*.5,samples[(int)((n-1)*.95+.5)].frame,
           samples[(int)((n-1)*.99+.5)].frame,frame>0?1000.0*n/frame:0.0);
}
#endif
