#include "pso_i18n.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
bool pso_i18n_utf8(const unsigned char *p){
 if(!p)return false;
 while(*p){unsigned v=*p++;if(v<128)continue;unsigned n,min;
 if(v>=0xc2&&v<=0xdf){v&=31;n=1;min=0x80;}else if(v>=0xe0&&v<=0xef){v&=15;n=2;min=0x800;}else if(v>=0xf0&&v<=0xf4){v&=7;n=3;min=0x10000;}else return false;
 while(n--){if((*p&0xc0)!=0x80)return false;v=(v<<6)|(*p++&63);}if(v<min||v>0x10ffff||(v>=0xd800&&v<=0xdfff))return false;}
 return true;
}
static size_t index_of(const char *key,const char *const *keys,size_t n){for(size_t i=0;i<n;i++)if(keys[i]&&!strcmp(key,keys[i]))return i;return n;}
bool pso_i18n_load(const char *path,const char *const *keys,size_t count,char *values,size_t stride){
 if(!path||!keys||!values||!count||stride<2||count>SIZE_MAX/stride)return false;
 size_t maxkey=0;for(size_t i=0;i<count;i++){if(!keys[i]||!*keys[i]||strpbrk(keys[i],"\t\r\n")||!pso_i18n_utf8((const unsigned char*)keys[i])||index_of(keys[i],keys,i)!=i)return false;size_t len=strlen(keys[i]);if(len>maxkey)maxkey=len;}
 if(stride>SIZE_MAX-4||maxkey>SIZE_MAX-stride-4)return false;
 size_t cap=maxkey+stride+4; if(cap<1400)cap=1400;
 char *tmp=calloc(count,stride),*line=malloc(cap);FILE *fp=fopen(path,"rb");bool ok=tmp&&line&&fp;
 while(ok){size_t n=0;int c;while((c=fgetc(fp))!=EOF&&c!='\n'){if(!c||n+1>=cap){ok=false;break;}line[n++]=(char)c;}if(!ok)break;
  if(c==EOF){if(n||ferror(fp))ok=false;break;}if(n&&line[n-1]=='\r')n--;line[n]=0;
  if(!n||line[0]=='#')continue;
  char *sep=strchr(line,'\t');if(!sep){ok=false;break;}*sep++=0;size_t k=index_of(line,keys,count);
  if(k==count||tmp[k*stride]||!*sep||strlen(sep)>=stride||strpbrk(sep,"\t\r")||!pso_i18n_utf8((const unsigned char*)sep)){ok=false;break;}
  memcpy(tmp+k*stride,sep,strlen(sep)+1);
 }
 if(fp&&fclose(fp))ok=false;
 if(ok)memcpy(values,tmp,count*stride);
 free(tmp);free(line);return ok;
}
const char *pso_i18n_lookup(const char *key,const char *const *keys,size_t count,const char *values,const char *fallback,size_t stride){
 if(!key)return "";
 if(!keys||!stride||count>SIZE_MAX/stride)return key;
 size_t k=index_of(key,keys,count);if(k==count)return key;
 if(values&&values[k*stride])return values+k*stride;
 if(fallback&&fallback[k*stride])return fallback+k*stride;
 return key;
}
