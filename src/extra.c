/* 0935: bounded text and explicit pointer focus */
#define _XOPEN_SOURCE 700
#define _POSIX_C_SOURCE 200809L
#include "internal.h"
#include "pso_extra.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <errno.h>

static int clampi(int x,int a,int b){return x<a?a:x>b?b:x;}
static float fraction(float x){return !isfinite(x)||x<0?0:x>1?1:x;}
static bool inside(Pso *p,SDL_Rect r,int x,int y){return pso_input_contains(p,r,x,y);}
static bool focused(Pso *p,SDL_Rect r,int *id){*id=p->count++;pso_register_focusable(p,*id);pso_register_widget(p,*id,r);if(p->enabled&&p->open<0&&p->pointer_click&&inside(p,r,p->pointer_x,p->pointer_y))pso_focus_widget(p,*id);return p->enabled&&p->open<0&&p->focus==*id;}
static void keep_visible(PsoList *s,int count,int visible){s->selected=clampi(s->selected,0,count-1);if(s->first>s->selected)s->first=s->selected;if(s->first<s->selected-visible+1)s->first=s->selected-visible+1;s->first=clampi(s->first,0,count>visible?count-visible:0);}
static bool list_input(Pso *p,SDL_Rect r,PsoList *s,int count,int visible,int cols,int rh,int top){
 int id;bool focus=focused(p,r,&id),activate=false;pso_reserve_navigation(p,id,PSO_NAV_HORIZONTAL);keep_visible(s,count,visible);if(cols>1){int first_row=s->first/cols,selected_row=s->selected/cols,visible_rows=visible/cols;if(selected_row>=first_row+visible_rows)first_row=selected_row-visible_rows+1;s->first=first_row*cols;}
 if(p->enabled&&p->open<0&&p->wheel&&inside(p,r,p->wheel_x,p->wheel_y)){pso_focus_widget(p,id);focus=true;s->selected-=p->wheel*cols;p->wheel=0;}
 if(focus){if(pso_has(p,PSO_LEFT))--s->selected;if(pso_has(p,PSO_RIGHT))++s->selected;if(cols>1){if(pso_has(p,PSO_UP)&&s->selected>=cols)s->selected-=cols;if(pso_has(p,PSO_DOWN)&&s->selected/cols<(count-1)/cols)s->selected=clampi(s->selected+cols,0,count-1);}if(pso_has(p,PSO_OK)){activate=true;p->actions&=~(1u<<PSO_OK);}}
 if(p->enabled&&p->open<0&&p->pointer_click&&inside(p,r,p->pointer_x,p->pointer_y)&&p->pointer_y>=r.y+top){int row=(p->pointer_y-r.y-top)/rh;int col=(int)((long long)(p->pointer_x-r.x-p->dx)*cols/r.w);int i=s->first+row*cols+col;if(row>=0&&row<visible/cols&&col>=0&&col<cols&&i<count){s->selected=i;activate=true;p->pointer_click=false;}}
 keep_visible(s,count,visible);if(cols>1){int first_row=s->first/cols,selected_row=s->selected/cols,visible_rows=visible/cols;if(selected_row>=first_row+visible_rows)first_row=selected_row-visible_rows+1;s->first=first_row*cols;}if(cols>1){unsigned axes=PSO_NAV_HORIZONTAL;if(s->selected>=cols)axes|=PSO_NAV_UP;if(s->selected/cols<(count-1)/cols)axes|=PSO_NAV_DOWN;pso_reserve_navigation(p,id,axes);}return activate;
}
static void line(Pso *p,int x,int y,int x2,int y2,SDL_Color c){int ax,ay,bx,by;pso_ui_point(p,x+p->dx,y,&ax,&ay);pso_ui_point(p,x2+p->dx,y2,&bx,&by);pso_color(p,c);SDL_RenderDrawLine(p->r,ax,ay,bx,by);}
static void cell(Pso *p,SDL_Rect r,const char *label,SDL_Texture *image,bool selected){if(selected)pso_fill(p,r,p->theme.inner);int icon=image?(r.h<28?r.h-8:20):0;if(icon>0)pso_image(p,(SDL_Rect){r.x+8,r.y+(r.h-icon)/2,icon,icon},image);pso_text_ellipsis(p,(SDL_Rect){r.x+8+icon,r.y,r.w-16-icon,r.h},label?label:"",PSO_TEXT_LEFT);}
static bool table_impl(Pso *p,SDL_Rect r,const char *const *headers,int columns,const char *const *cells,SDL_Texture *const *images,int rows,PsoList *s){
 if(!p||!headers||!cells||!s||columns<1||columns>32||rows<1||r.w/columns<30||r.h<80)return false;
 int rh=pso_ui_font_height(p)+12;if(rh<24)rh=24;int visible=(r.h-rh)/rh;if(visible<1)return false;if(visible>rows)visible=rows;
 bool activate=list_input(p,r,s,rows,visible,1,rh,rh);pso_panel(p,r,NULL);
 for(int c=0;c<columns;c++){int x=r.x+c*r.w/columns,w=(c+1)*r.w/columns-c*r.w/columns;cell(p,(SDL_Rect){x,r.y,w,rh},headers[c],NULL,true);for(int i=0;i<visible;i++){int j=s->first+i;cell(p,(SDL_Rect){x,r.y+(i+1)*rh,w,rh},cells[(size_t)j*columns+c],c==0&&images?images[j]:NULL,j==s->selected);}}
 return activate;
}
bool pso_table(Pso *p,SDL_Rect r,const char *const *headers,int columns,const char *const *cells,int rows,PsoList *s){return table_impl(p,r,headers,columns,cells,NULL,rows,s);}
bool pso_table_icons(Pso *p,SDL_Rect r,const char *const *headers,int columns,const char *const *cells,SDL_Texture *const *images,int rows,PsoList *s){return table_impl(p,r,headers,columns,cells,images,rows,s);}
static bool tree_impl(Pso *p,SDL_Rect r,PsoTreeNode *nodes,SDL_Texture *const *images,int count,PsoList *s){
 if(!p||!nodes||!s||count<1||count>4096||r.h<80||r.w<120)return false;
 int *indices=malloc((size_t)count*sizeof *indices);if(!indices)return false;int n=0,hidden=-1;
 for(int i=0;i<count;i++){int d=nodes[i].depth;if(hidden>=0&&d>hidden)continue;hidden=-1;indices[n++]=i;if(nodes[i].branch&&!nodes[i].expanded)hidden=d;}
 int rh=pso_ui_font_height(p)+12;if(rh<24)rh=24;int visible=r.h/rh;if(visible>n)visible=n;if(visible<1){free(indices);return false;}
 bool activate=list_input(p,r,s,n,visible,1,rh,0);pso_panel(p,r,NULL);
 for(int i=0;i<visible;i++){int j=s->first+i;PsoTreeNode *node=&nodes[indices[j]];int indent=clampi(node->depth,0,12)*18;SDL_Rect row={r.x,r.y+i*rh,r.w,rh};if(j==s->selected)pso_fill(p,row,p->theme.inner);char prefix[4]="  ";if(node->branch)strcpy(prefix,node->expanded?"- ":"+ ");pso_text(p,row.x+8+indent,row.y+4,prefix);int icon=images&&images[indices[j]]?(rh-8<20?rh-8:20):0;if(icon>0)pso_image(p,(SDL_Rect){row.x+32+indent,row.y+(rh-icon)/2,icon,icon},images[indices[j]]);pso_text_ellipsis(p,(SDL_Rect){row.x+36+indent+icon,row.y,row.w-44-indent-icon,rh},node->label,PSO_TEXT_LEFT);}
 if(activate&&nodes[indices[s->selected]].branch)nodes[indices[s->selected]].expanded=!nodes[indices[s->selected]].expanded;
 free(indices);return activate;
}
bool pso_tree(Pso *p,SDL_Rect r,PsoTreeNode *nodes,int count,PsoList *s){return tree_impl(p,r,nodes,NULL,count,s);}
bool pso_tree_icons(Pso *p,SDL_Rect r,PsoTreeNode *nodes,SDL_Texture *const *images,int count,PsoList *s){return tree_impl(p,r,nodes,images,count,s);}
bool pso_icon_grid(Pso *p,SDL_Rect r,const char *const *labels,SDL_Texture *const *images,int count,int columns,PsoList *s){
 if(!p||!labels||!s||count<1||columns<1||columns>16||r.w/columns<48||r.h<80)return false;
 int cw=r.w/columns,rh=cw;if(rh>r.h)rh=r.h;int rows=r.h/rh,visible=rows*columns;
 bool activate=list_input(p,r,s,count,visible,columns,rh,0);pso_panel(p,r,NULL);
 for(int i=0;i<visible&&s->first+i<count;i++){int j=s->first+i;SDL_Rect b={r.x+(i%columns)*cw+4,r.y+(i/columns)*rh+4,cw-8,rh-8};pso_fill(p,b,j==s->selected?p->theme.inner:p->theme.track);int th=pso_ui_font_height(p)+10;if(images&&images[j]&&b.h>th+8)pso_image(p,(SDL_Rect){b.x+8,b.y+8,b.w-16,b.h-th-12},images[j]);pso_text_ellipsis(p,(SDL_Rect){b.x+4,b.y+b.h-th,b.w-8,th},labels[j],PSO_TEXT_CENTER);}
 return activate;
}
bool pso_icon_cards_selectable(Pso *p, SDL_Rect r, const char *const *labels,
                    SDL_Texture *const *images, int count, int columns,
                    int rows, int gap, int *selected,bool empty_selectable){
 if(!p||!labels||!selected||columns<1||columns>16||rows<1||rows>16||count<0||count>columns*rows||gap<0||gap>128)return false;
 int cw=(r.w-(columns-1)*gap)/columns,ch=(r.h-(rows-1)*gap)/rows;
 if(cw<64||ch<64)return false;
 bool activated=false; PsoTheme original=p->theme;
 for(int i=0;i<columns*rows;i++){
  SDL_Rect b={r.x+(i%columns)*(cw+gap),r.y+(i/columns)*(ch+gap),cw,ch};
  bool occupied=i<count&&labels[i]&&*labels[i];
  int id=-1;bool focus=false;
  if(occupied||empty_selectable){focus=focused(p,b,&id);if(focus){*selected=i;if(pso_has(p,PSO_OK)){activated=true;p->actions&=~(1u<<PSO_OK);}}
   if(p->enabled&&p->open<0&&p->pointer_click&&inside(p,b,p->pointer_x,p->pointer_y)){*selected=i;activated=true;p->pointer_click=false;}}
  p->theme=original;
  if(!occupied)p->theme.fill.a=0;
  if(focus){p->theme.edge=original.selected;p->theme.inner=original.selected;}
  pso_panel(p,b,NULL);p->theme=original;
  if(occupied){int th=pso_ui_font_height(p)+8;int side=ch-th-36;if(side>cw-32)side=cw-32;
   if(images&&images[i]&&side>0)pso_image_fit(p,(SDL_Rect){b.x+(cw-side)/2,b.y+12,side,side},images[i]);
   pso_text_ellipsis(p,(SDL_Rect){b.x+12,b.y+ch-th-10,cw-24,th},labels[i],PSO_TEXT_CENTER);}
 }
 return activated;
}
bool pso_icon_cards(Pso *p,SDL_Rect r,const char *const *labels,SDL_Texture *const *images,int count,int columns,int rows,int gap,int *selected){
 return pso_icon_cards_selectable(p,r,labels,images,count,columns,rows,gap,selected,false);
}
void pso_log_view(Pso *p,SDL_Rect r,const char *const *lines,int count,PsoScrollView *scroll){if(!p||!lines||!scroll||count<0||count>100000)return;int rh=pso_ui_font_height(p)+6;if(rh<1||count>INT32_MAX/rh)return;SDL_Rect content;if(!pso_scroll_view_begin(p,scroll,r,count*rh,&content))return;int first=scroll->scroll.offset/rh,last=clampi(first+r.h/rh+2,0,count);for(int i=first;i<last;i++)pso_text_ellipsis(p,(SDL_Rect){content.x+4,content.y+i*rh,content.w-8,rh},lines[i],PSO_TEXT_LEFT);pso_scroll_view_end(p,scroll);}
bool pso_accordion(Pso *p,SDL_Rect r,const char *const *labels,int count,int *expanded){if(!p||!labels||!expanded||count<1||r.h/count<24)return false;bool changed=false;for(int i=0;i<count;i++){bool open=*expanded==i;if(pso_collapsible(p,(SDL_Rect){r.x,r.y+i*r.h/count,r.w,r.h/count},labels[i],&open)){*expanded=open?i:-1;changed=true;}}return changed;}
void pso_rgb_to_hsv(SDL_Color c,int *h,int *s,int *v){double r=c.r/255.,g=c.g/255.,b=c.b/255.,max=fmax(r,fmax(g,b)),min=fmin(r,fmin(g,b)),d=max-min,hue=0;if(d){hue=max==r?fmod((g-b)/d,6.):max==g?(b-r)/d+2:(r-g)/d+4;hue*=60;if(hue<0)hue+=360;}if(h)*h=(int)lround(hue)%360;if(s)*s=max?(int)lround(d/max*100):0;if(v)*v=(int)lround(max*100);}
SDL_Color pso_hsv_to_rgb(int h,int s,int v,Uint8 alpha){h=(h%360+360)%360;double val=clampi(v,0,100)/100.,chroma=val*clampi(s,0,100)/100.,x=chroma*(1-fabs(fmod(h/60.,2)-1)),m=val-chroma,r=0,g=0,b=0;switch(h/60){case 0:r=chroma;g=x;break;case 1:r=x;g=chroma;break;case 2:g=chroma;b=x;break;case 3:g=x;b=chroma;break;case 4:r=x;b=chroma;break;default:r=chroma;b=x;break;}return(SDL_Color){(Uint8)lround((r+m)*255),(Uint8)lround((g+m)*255),(Uint8)lround((b+m)*255),alpha};}
bool pso_color_parse_hex(const char *text,SDL_Color *out){if(!text||!out)return false;if(*text=='#')++text;size_t n=strlen(text);if(n!=6&&n!=8)return false;unsigned value=0;for(size_t i=0;i<n;i++){unsigned char c=text[i];int digit=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:-1;if(digit<0)return false;value=(value<<4)|(unsigned)digit;}if(n==6)value=(value<<8)|255;*out=(SDL_Color){value>>24,value>>16,value>>8,value};return true;}
bool pso_color_picker(Pso *p,SDL_Rect r,SDL_Color *c,bool hsv){if(!p||!c||r.w<280||r.h<180)return false;int x=c->r,y=c->g,z=c->b,a=c->a;if(hsv)pso_rgb_to_hsv(*c,&x,&y,&z);int rh=(r.h-40)/4;bool changed=false;changed|=pso_slider(p,(SDL_Rect){r.x,r.y,r.w,rh},hsv?"Hue":"Red",&x,0,hsv?359:255);changed|=pso_slider(p,(SDL_Rect){r.x,r.y+rh,r.w,rh},hsv?"Saturation":"Green",&y,0,hsv?100:255);changed|=pso_slider(p,(SDL_Rect){r.x,r.y+2*rh,r.w,rh},hsv?"Value":"Blue",&z,0,hsv?100:255);changed|=pso_slider(p,(SDL_Rect){r.x,r.y+3*rh,r.w,rh},"Alpha",&a,0,255);if(changed)*c=hsv?pso_hsv_to_rgb(x,y,z,(Uint8)a):(SDL_Color){x,y,z,a};char hex[16];snprintf(hex,sizeof hex,"#%02X%02X%02X%02X",c->r,c->g,c->b,c->a);pso_fill(p,(SDL_Rect){r.x,r.y+4*rh,90,36},*c);pso_text(p,r.x+104,r.y+4*rh,hex);return changed;}
void pso_graph(Pso *p,SDL_Rect r,const float *s,int n,float lo,float hi,bool bars,SDL_Color c){if(!p||!s||n<1||r.w<8||r.h<8||!isfinite(lo)||!isfinite(hi)||hi<=lo)return;pso_fill(p,r,p->theme.track);for(int i=1;i<4;i++){int y=r.y+r.h*i/4;line(p,r.x,y,r.x+r.w-1,y,p->theme.inner);}int prevx=r.x,prevy=r.y+r.h-1;for(int i=0;i<n;i++){int x=r.x+(int)((long long)i*(r.w-1)/(n>1?n-1:1)),y=r.y+r.h-1-(int)(fraction((s[i]-lo)/(hi-lo))*(r.h-1));if(bars){int bx=r.x+(int)((long long)i*r.w/n),bw=(int)((long long)(i+1)*r.w/n)-(bx-r.x);if(bw>0)pso_fill(p,(SDL_Rect){bx,y,bw>2?bw-1:bw,r.y+r.h-y},c);}else if(i)line(p,prevx,prevy,x,y,c);else line(p,x,y,x,y,c);prevx=x;prevy=y;}}
int pso_histogram_bins(const float *samples,int count,float lo,float hi,int *bins,int bin_count){
 if(!bins||bin_count<1||bin_count>256)return 0;
 for(int i=0;i<bin_count;i++)bins[i]=0;
 if(!samples||count<1||!isfinite(lo)||!isfinite(hi)||hi<=lo)return 0;
 int accepted=0;double range=(double)hi-lo;
 for(int i=0;i<count;i++){float v=samples[i];if(!isfinite(v)||v<lo||v>hi)continue;
  int bin=(int)(((double)v-lo)/range*bin_count);if(bin>=bin_count)bin=bin_count-1;
  ++bins[bin];++accepted;}
 return accepted;
}
void pso_histogram(Pso *p,SDL_Rect r,const float *samples,int count,float lo,float hi,int bin_count,SDL_Color color){
 if(!p||r.w<8||r.h<8||bin_count<1||bin_count>256)return;
 int bins[256];float values[256];pso_histogram_bins(samples,count,lo,hi,bins,bin_count);
 int peak=1;for(int i=0;i<bin_count;i++){values[i]=(float)bins[i];if(bins[i]>peak)peak=bins[i];}
 pso_graph(p,r,values,bin_count,0,(float)peak,true,color);
}
void pso_gauge(Pso *p,SDL_Rect r,float value,SDL_Color c){if(!p||r.w<20||r.h<20)return;value=fraction(value);int radius=(r.w<r.h?r.w:r.h)/2-5,cx=r.x+r.w/2,cy=r.y+r.h/2;for(int i=0;i<=60;i++){double a=(135+i*4.5)*3.141592653589793/180.;int x=cx+(int)(cos(a)*radius),y=cy+(int)(sin(a)*radius);line(p,x,y,cx+(int)(cos(a)*(radius-8)),cy+(int)(sin(a)*(radius-8)),i<=value*60?c:p->theme.inner);}char text[20];snprintf(text,sizeof text,"%d%%",(int)(value*100));pso_text_aligned(p,r,text,PSO_TEXT_CENTER);}
void pso_vu_meter(Pso *p,SDL_Rect r,float value){if(!p||r.w<20||r.h<4)return;value=fraction(value);for(int i=0;i<20;i++){int x=r.x+i*r.w/20,w=(i+1)*r.w/20-i*r.w/20;SDL_Color c=i<14?(SDL_Color){80,210,120,255}:i<18?(SDL_Color){240,210,70,255}:(SDL_Color){240,80,65,255};pso_fill(p,(SDL_Rect){x,r.y,w>2?w-2:w,r.h},i<value*20?c:p->theme.track);}}
bool pso_message(Pso *p,SDL_Rect r,const char *title,const char *message){if(!p||r.h<160||r.w<180)return false;pso_panel_variant(p,r,title,true);pso_text_wrapped(p,(SDL_Rect){r.x+28,r.y+86,r.w-56,r.h-158},message,pso_ui_font_height(p)+4,3);bool close=pso_button(p,(SDL_Rect){r.x+28,r.y+r.h-60,r.w-56,44},"OK")||pso_back(p);if(close)p->actions&=~(1u<<PSO_BACK);return close;}
int pso_progress_dialog(Pso *p,SDL_Rect r,const char *title,float progress,bool cancellable){if(!p||r.w<180||r.h<160)return 0;pso_panel_variant(p,r,title,true);pso_bar(p,(SDL_Rect){r.x+28,r.y+84,r.w-56,36},fraction(progress),p->theme.edge);if(progress>=1)return 1;if(cancellable&&(pso_button(p,(SDL_Rect){r.x+28,r.y+r.h-60,r.w-56,44},"Cancel")||pso_back(p))){p->actions&=~(1u<<PSO_BACK);return -1;}return 0;}
void pso_toast_push(PsoToastQueue *q,const char *text,double now,double duration){if(!q||!text||!isfinite(now)||!isfinite(duration)||duration<=0)return;if(q->count<0||q->count>PSO_TOAST_CAPACITY)q->count=0;if(q->count==PSO_TOAST_CAPACITY){memmove(q->text,q->text+1,sizeof q->text[0]*(PSO_TOAST_CAPACITY-1));memmove(q->until,q->until+1,sizeof q->until[0]*(PSO_TOAST_CAPACITY-1));--q->count;}SDL_strlcpy(q->text[q->count],text,sizeof q->text[0]);size_t n=strlen(q->text[q->count]);if(n==sizeof q->text[0]-1){while(n&&((unsigned char)text[n]&0xc0)==0x80)--n;q->text[q->count][n]=0;}q->until[q->count++]=now+duration;}
void pso_toasts(Pso *p,SDL_Rect r,PsoToastQueue *q,double now){if(!p||!q)return;int out=0;for(int i=0;i<q->count&&i<PSO_TOAST_CAPACITY;i++)if(q->until[i]>now){if(out!=i){memcpy(q->text[out],q->text[i],sizeof q->text[0]);q->until[out]=q->until[i];}SDL_Rect b={r.x,r.y+out*(r.h+6),r.w,r.h};pso_panel(p,b,NULL);pso_text_ellipsis(p,(SDL_Rect){b.x+16,b.y,b.w-32,b.h},q->text[out],PSO_TEXT_LEFT);++out;}q->count=out;}
static int file_cmp(const void *a,const void *b){const PsoFileItem *x=a,*y=b;if(x->directory!=y->directory)return x->directory?-1:1;return strcmp(x->name,y->name);}
static bool join_path(char *out,size_t cap,const char *path,const char *name){int n=snprintf(out,cap,"%s%s%s",path,!strcmp(path,"/")?"":"/",name);return n>=0&&(size_t)n<cap;}
bool pso_file_browser_open(PsoFileBrowser *b,const char *path,bool dirs){if(!b||!path||!*path)return false;char resolved[PSO_PATH_CAPACITY];char *absolute=realpath(path,NULL);if(!absolute)return false;if(strlen(absolute)>=sizeof resolved){free(absolute);return false;}strcpy(resolved,absolute);free(absolute);DIR *d=opendir(resolved);if(!d)return false;PsoFileBrowser *next=calloc(1,sizeof *next);if(!next){closedir(d);return false;}strcpy(next->path,resolved);next->directories_only=dirs;struct dirent *e;while((e=readdir(d))){if(!strcmp(e->d_name,"."))continue;char full[PSO_PATH_CAPACITY];struct stat st;if(strlen(e->d_name)>=sizeof next->items[0].name||!join_path(full,sizeof full,resolved,e->d_name)||stat(full,&st))continue;bool directory=S_ISDIR(st.st_mode);if((dirs&&!directory)||(!directory&&!S_ISREG(st.st_mode)))continue;if(next->count>=PSO_FILE_CAPACITY){next->truncated=true;continue;}PsoFileItem *item=&next->items[next->count++];strcpy(item->name,e->d_name);item->directory=directory;}closedir(d);qsort(next->items,(size_t)next->count,sizeof next->items[0],file_cmp);*b=*next;free(next);return true;}
int pso_file_browser(Pso *p,SDL_Rect r,PsoFileBrowser *b){if(!p||!b||r.h<240||r.w<200)return 0;pso_text_ellipsis(p,(SDL_Rect){r.x,r.y,r.w,40},b->path,PSO_TEXT_LEFT);const char *labels[PSO_FILE_CAPACITY];char display[PSO_FILE_CAPACITY][260];for(int i=0;i<b->count;i++){snprintf(display[i],sizeof display[i],"%s%s",b->items[i].directory?"/ ":"  ",b->items[i].name);labels[i]=display[i];}if(b->count&&pso_list(p,(SDL_Rect){r.x,r.y+44,r.w,r.h-148},labels,b->count,clampi((r.h-200)/(pso_ui_font_height(p)+8),1,b->count),&b->list)){PsoFileItem *item=&b->items[b->list.selected];char full[PSO_PATH_CAPACITY];if(join_path(full,sizeof full,b->path,item->name)){if(item->directory)pso_file_browser_open(b,full,b->directories_only);else{SDL_strlcpy(b->result,full,sizeof b->result);return 1;}}}if(b->directories_only&&pso_button(p,(SDL_Rect){r.x,r.y+r.h-100,r.w,44},"Select this directory")){SDL_strlcpy(b->result,b->path,sizeof b->result);return 1;}if(pso_button(p,(SDL_Rect){r.x,r.y+r.h-48,r.w,44},"Cancel")||pso_back(p))return -1;return 0;}

int pso_text_dialog(Pso *p,SDL_Rect r,const char *title,PsoTextEntry *entry,PsoTextBuffer *draft){
 if(!p||!entry||!draft||r.w<300||r.h<220)return 0;
 pso_panel_light(p,r,title);
 pso_text_entry(p,(SDL_Rect){r.x+24,r.y+88,r.w-48,56},"",entry,draft);
 if(pso_button(p,(SDL_Rect){r.x+24,r.y+r.h-112,r.w-48,48},"OK"))return 1;
 if(pso_button(p,(SDL_Rect){r.x+24,r.y+r.h-60,r.w-48,48},"Cancel")||pso_back(p)){p->actions&=~(1u<<PSO_BACK);return -1;}
 return 0;
}
int pso_color_dialog(Pso *p,SDL_Rect r,SDL_Color *draft,PsoTextEntry *entry,PsoTextBuffer *hex,bool hsv){
 if(!p||!draft||!entry||!hex||r.w<420||r.h<500)return 0;
 pso_panel_light(p,r,"COLOR PICKER");
 if(pso_color_picker(p,(SDL_Rect){r.x+24,r.y+80,r.w-48,r.h-270},draft,hsv)){
  char value[16];snprintf(value,sizeof value,"%02X%02X%02X%02X",draft->r,draft->g,draft->b,draft->a);pso_text_buffer_set(hex,value,NULL,NULL);
 }
 pso_text_entry(p,(SDL_Rect){r.x+24,r.y+r.h-178,r.w-48,52},"Hex",entry,hex);
 SDL_Color value;bool valid=pso_color_parse_hex(hex->data,&value);
 pso_widget_enabled(p,valid);
 bool accept=pso_button(p,(SDL_Rect){r.x+24,r.y+r.h-112,r.w-48,48},valid?"OK":"Invalid hex");pso_widget_enabled(p,true);
 if(accept){*draft=value;return 1;}
 if(pso_button(p,(SDL_Rect){r.x+24,r.y+r.h-60,r.w-48,48},"Cancel")||pso_back(p)){p->actions&=~(1u<<PSO_BACK);return -1;}
 return 0;
}
int pso_context_menu(Pso *p,SDL_Rect r,const char *const *items,int count){
 if(!p||!items||count<1||count>32||r.h/count<28)return -2;
 pso_panel(p,r,NULL);int rh=(r.h-16)/count;
 for(int i=0;i<count;i++)if(pso_button(p,(SDL_Rect){r.x+8,r.y+8+i*rh,r.w-16,rh},items[i]))return i;
 if(pso_back(p)){p->actions&=~(1u<<PSO_BACK);return -2;}return -1;
}
