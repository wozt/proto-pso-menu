#include "pso_cyber.h"
#include <SDL_ttf.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../demo/cyber_math.h"

enum { PSO_CYBER_ATLAS_GLYPHS=36, PSO_CYBER_MAX_GLYPHS=96, PSO_CYBER_MESSAGES=8,
       PSO_CYBER_MESSAGE_BYTES=96 };
typedef struct {
    SDL_Vertex vertices[4]; SDL_Point center; SDL_Rect fallback;
    float angle, visibility; int row, col; uint32_t seed;
} CyberGlyphGeometry;
struct PsoCyber {
    SDL_Renderer *renderer;
    SDL_Texture *glyphs[PSO_CYBER_MAX_GLYPHS],*atlas; SDL_Surface *atlas_surface; unsigned atlas_revision; int width[PSO_CYBER_MAX_GLYPHS],height[PSO_CYBER_MAX_GLYPHS],glyph_count;
    PsoCyberSettings settings, geometry_settings;
    /* Font glyphs have a smaller opaque core than the authored atlas.  Keep
       centre falloff perceptually aligned without changing the public
       profile value. */
    float glyph_alpha_gain,glyph_center_visibility_scale; int logical_w,logical_h;
    int gx,gy,h_count,v_count,h_rows,v_cols; SDL_Point *horizontal,*vertical;
    CyberGlyphGeometry *glyph_geometry; SDL_Vertex *batch_vertices; int *batch_indices; size_t glyph_capacity,glyph_count_cached;
    SDL_Texture *grid_cache; int grid_w,grid_h,grid_intensity; SDL_Color grid_color; bool grid_cache_valid;
    unsigned grid_revision;
    char messages[PSO_CYBER_MESSAGES][PSO_CYBER_MESSAGE_BYTES]; size_t message_count;
    bool cache_valid,ttf_owned; PsoCyberPalette palette; PsoCyberStats stats;
};
static const char *const default_messages[]={"DISPLAY SYSTEM ONLINE","PIONEER 2 ACCESS RING",
    "RAGOL TELEMETRY READY","WUP THINSERVER READY","CHIQ CALIBRATION MODE","HUNTERS GUILD",
    "RGB FULL RANGE","PSO MENU SYSTEM"};
static void glyphs_destroy(PsoCyber *c){
    for(int i=0;i<PSO_CYBER_MAX_GLYPHS;i++){SDL_DestroyTexture(c->glyphs[i]);c->glyphs[i]=NULL;c->width[i]=c->height[i]=0;}
    SDL_DestroyTexture(c->atlas);c->atlas=NULL;
    SDL_FreeSurface(c->atlas_surface);c->atlas_surface=NULL;
    c->glyph_count=0;
}
static void cache_destroy(PsoCyber *c){
    free(c->horizontal);free(c->vertical);free(c->glyph_geometry);free(c->batch_vertices);free(c->batch_indices);
    SDL_DestroyTexture(c->grid_cache);c->grid_cache=NULL;c->grid_cache_valid=false;
    c->horizontal=NULL;c->vertical=NULL;c->glyph_geometry=NULL;c->batch_vertices=NULL;c->batch_indices=NULL;c->glyph_capacity=c->glyph_count_cached=0;c->cache_valid=false;
}
static bool atlas_load(PsoCyber *c,const char *path){
    SDL_Surface *bmp=SDL_LoadBMP(path);if(!bmp)return false;
    if(bmp->w!=192||bmp->h!=192){SDL_FreeSurface(bmp);return false;}
    SDL_Surface *src=SDL_ConvertSurfaceFormat(bmp,SDL_PIXELFORMAT_RGBA32,0);SDL_FreeSurface(bmp);if(!src)return false;
    if(SDL_LockSurface(src)<0){SDL_FreeSurface(src);return false;}
    for(int y=0;y<src->h;y++){Uint8 *row=(Uint8 *)src->pixels+y*src->pitch;for(int x=0;x<src->w;x++){Uint8 alpha=row[x*4];row[x*4]=row[x*4+1]=row[x*4+2]=255;row[x*4+3]=alpha;}}
    SDL_UnlockSurface(src);SDL_Texture *atlas=SDL_CreateTextureFromSurface(c->renderer,src);
    if(!atlas){SDL_FreeSurface(src);return false;}
    SDL_SetTextureBlendMode(atlas,SDL_BLENDMODE_BLEND);
    glyphs_destroy(c);c->atlas=atlas;c->atlas_surface=src;c->glyph_alpha_gain=1.f;c->glyph_center_visibility_scale=1.f;c->atlas_revision++;for(int i=0;i<PSO_CYBER_ATLAS_GLYPHS;i++)c->width[i]=c->height[i]=32;c->glyph_count=PSO_CYBER_ATLAS_GLYPHS;c->cache_valid=false;return true;
}
static const char *const glyph_set_text[PSO_CYBER_GLYPH_SET_COUNT]={
    [PSO_CYBER_GLYPH_SET_LATIN]="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789!@#$%^&*()-_=+[]{};:,.?/\\|<>~`",
    [PSO_CYBER_GLYPH_SET_CYRILLIC]="АБВГДЕЁЖЗИЙКЛМНОПРСТУФХЦЧШЩЪЫЬЭЮЯабвгдеёжзийклмнопрстуфхцчшщъыьэюя",
    [PSO_CYBER_GLYPH_SET_GREEK]="ΑΒΓΔΕΖΗΘΙΚΛΜΝΞΟΠΡΣΤΥΦΧΨΩαβγδεζηθικλμνξοπρστυφχψω",
    [PSO_CYBER_GLYPH_SET_JAPANESE]="あいうえおかきくけこさしすせそたちつてとなにぬねのはひふへほまみむめもやゆよらりるれろわをんアイウエオカキクケコサシスセソタチツテトナニヌネノハヒフヘホマミムメモヤユヨラリルレロワヲン",
    [PSO_CYBER_GLYPH_SET_CHINESE]="天地玄黃宇宙洪荒日月盈昃辰宿列張寒來暑往秋收冬藏龍鳳虎龜山川河海風雲雷電星辰光明未來世界和平資訊系統網絡能量機械探索軌道",
    [PSO_CYBER_GLYPH_SET_KOREAN]="가나다라마바사아자차카타파하거너더러머버서어저처커터퍼허고노도로모보소오조초코토포호구누두루무부수우주추쿠투푸후",
    [PSO_CYBER_GLYPH_SET_THAI]="กขฃคฅฆงจฉชซฌญฎฏฐฑฒณดตถทธนบปผฝพฟภมยรฤลฦวศษสหฬอฮกางขาวคมดาวดินฟ้าลมไฟน้ำใจไทยรัก",
    [PSO_CYBER_GLYPH_SET_ARABIC]="ابتثجحخدذرزسشصضطظعغفقكلمنهويشمسقمرنجمةفضاءنظامشبكةطاقة",
    [PSO_CYBER_GLYPH_SET_HEBREW]="אבגדהוזחטיכלמנסעפצקרשתשלוםאורכוכבמערכתרשתאנרגיהעולם",
    [PSO_CYBER_GLYPH_SET_DEVANAGARI]="अआइईउऊऋएऐओऔकखगघङचछजझञटठडढणतथदधनपफबभमयरलवशषसहभारतआकाशताराजालऊर्जा",
    [PSO_CYBER_GLYPH_SET_ARMENIAN]="ԱԲԳԴԵԶԷԸԹԺԻԼԽԾԿՀՁՂՃՄՅՆՇՈՉՊՋՌՍՎՏՐՑՒՓՔՕՖՀայաստանաստղերկինքնաշխարհ",
    [PSO_CYBER_GLYPH_SET_GEORGIAN]="აბგდევზთიკლმნოპჟრსტუფქღყშჩცძწჭხჯჰსაქართველოვარსკვლავიცაენერგია",
    [PSO_CYBER_GLYPH_SET_ETHIOPIC]="ሀለሐመሠረሰሸቀበተቸኀነኘአከኸወዐዘዠየደጀገጠጨጰጸፀፈፐኢትዮጵያሰማይኮከብኃይል",
    [PSO_CYBER_GLYPH_SET_RUNIC]="ᚠᚢᚦᚩᚱᚳᚷᚹᚻᚾᛁᛄᛇᛈᛉᛋᛏᛒᛖᛗᛚᛜᛞᛟᚪᚫᚣᚤᛡᛠ",
};

static size_t utf8_next(const char *text,char out[5],Uint32 *codepoint){
    const unsigned char *s=(const unsigned char *)text;size_t n=0;Uint32 cp=0;
    if(!s[0])return 0;
    if(s[0]<0x80){n=1;cp=s[0];}
    else if((s[0]&0xe0)==0xc0&&(s[1]&0xc0)==0x80){n=2;cp=((Uint32)(s[0]&0x1f)<<6)|(s[1]&0x3f);}
    else if((s[0]&0xf0)==0xe0&&(s[1]&0xc0)==0x80&&(s[2]&0xc0)==0x80){n=3;cp=((Uint32)(s[0]&0x0f)<<12)|((Uint32)(s[1]&0x3f)<<6)|(s[2]&0x3f);}
    else if((s[0]&0xf8)==0xf0&&(s[1]&0xc0)==0x80&&(s[2]&0xc0)==0x80&&(s[3]&0xc0)==0x80){n=4;cp=((Uint32)(s[0]&0x07)<<18)|((Uint32)(s[1]&0x3f)<<12)|((Uint32)(s[2]&0x3f)<<6)|(s[3]&0x3f);}
    else return 1;
    SDL_memcpy(out,text,n);out[n]='\0';if(codepoint)*codepoint=cp;return n;
}

/* Projected font glyphs get much smaller at the centre of the Cyber surface.
 * SDL_ttf establishes the main weight; a configurable one-pixel orthogonal
 * alpha expansion keeps thin bitmap strokes legible without changing either
 * atlas source. */
static void glyph_tile_embolden(SDL_Surface *tile,int stroke_weight){
    if(!tile||tile->w!=32||tile->h!=32||SDL_LockSurface(tile)<0)return;
    if(stroke_weight<0)stroke_weight=0;
    if(stroke_weight>100)stroke_weight=100;
    int edge_percent=stroke_weight<=50?0:(stroke_weight-50)*2;
    Uint8 alpha[32*32];
    for(int y=0;y<32;y++)for(int x=0;x<32;x++)alpha[y*32+x]=((Uint8 *)tile->pixels)[y*tile->pitch+x*4+3];
    for(int y=0;y<32;y++)for(int x=0;x<32;x++){
        Uint8 a=alpha[y*32+x];
        Uint8 edge=0;
        if(x>0&&alpha[y*32+x-1]>edge)edge=alpha[y*32+x-1];
        if(x<31&&alpha[y*32+x+1]>edge)edge=alpha[y*32+x+1];
        if(y>0&&alpha[(y-1)*32+x]>edge)edge=alpha[(y-1)*32+x];
        if(y<31&&alpha[(y+1)*32+x]>edge)edge=alpha[(y+1)*32+x];
        edge=(Uint8)((edge*edge_percent+50)/100);if(edge>a)a=edge;
        if(a){Uint8 *pixel=(Uint8 *)tile->pixels+y*tile->pitch+x*4;pixel[0]=pixel[1]=pixel[2]=255;pixel[3]=a;}
    }
    SDL_UnlockSurface(tile);
}

static bool font_load_text(PsoCyber *c,const char *path,const char *characters,int stroke_weight,int unicode_gain){
    TTF_Font *font=path&&*path?TTF_OpenFont(path,30):NULL;if(!font||!characters){if(font)TTF_CloseFont(font);return false;}
    if(stroke_weight<0)stroke_weight=0;
    if(stroke_weight>100)stroke_weight=100;
    if(unicode_gain<100)unicode_gain=100;
    if(unicode_gain>300)unicode_gain=300;
    TTF_SetFontStyle(font,stroke_weight>=50?TTF_STYLE_BOLD:TTF_STYLE_NORMAL);
    SDL_Texture *next[PSO_CYBER_MAX_GLYPHS]={0};int widths[PSO_CYBER_MAX_GLYPHS]={0},heights[PSO_CYBER_MAX_GLYPHS]={0};int count=0;
    for(const char *s=characters;*s&&count<PSO_CYBER_MAX_GLYPHS;){
        char text[5]={0};Uint32 codepoint=0;size_t n=utf8_next(s,text,&codepoint);if(!n)break;s+=n;
        if(!codepoint||!TTF_GlyphIsProvided32(font,codepoint))continue;
        SDL_Surface *surface=TTF_RenderUTF8_Blended(font,text,(SDL_Color){255,255,255,255});
        if(!surface)continue;
        SDL_Surface *tile=SDL_CreateRGBSurfaceWithFormat(0,32,32,32,SDL_PIXELFORMAT_RGBA32);
        if(!tile){SDL_FreeSurface(surface);continue;}
        SDL_FillRect(tile,NULL,0);
        SDL_Rect destination={(32-surface->w)/2,(32-surface->h)/2,surface->w,surface->h};
        SDL_BlitSurface(surface,NULL,tile,&destination);
        SDL_FreeSurface(surface);
        glyph_tile_embolden(tile,stroke_weight);
        next[count]=SDL_CreateTextureFromSurface(c->renderer,tile);
        SDL_FreeSurface(tile);
        if(!next[count])continue;
        SDL_SetTextureBlendMode(next[count],SDL_BLENDMODE_BLEND);
        widths[count]=heights[count]=32;
        count++;
    }
    TTF_CloseFont(font);if(count<16){for(int i=0;i<count;i++)SDL_DestroyTexture(next[i]);return false;}
    glyphs_destroy(c);for(int i=0;i<count;i++){c->glyphs[i]=next[i];c->width[i]=widths[i];c->height[i]=heights[i];}c->glyph_count=count;
    /* Font rasters cover fewer opaque pixels than the hand-authored atlas.
     * Normalize the source gain so one Glyph intensity setting has a similar
     * perceived brightness for every selectable alphabet. */
    c->glyph_alpha_gain=unicode_gain/100.f;
    /* Measurement against the two sources: atlas centre visibility 15 is
       equivalent to 38 for a font raster.  Apply the source correction here,
       so a profile retains one stable user-facing value across glyph sets. */
    c->glyph_center_visibility_scale=38.f/15.f;
    c->cache_valid=false;return true;
}
static bool font_load(PsoCyber *c,const char *path){return font_load_text(c,path,glyph_set_text[PSO_CYBER_GLYPH_SET_LATIN],75,210);}
bool pso_cyber_set_messages(PsoCyber *c,const char *const *messages,size_t count){
    if(!c)return false;
    if(!messages||count==0){messages=default_messages;count=PSO_CYBER_MESSAGES;}
    if(count>PSO_CYBER_MESSAGES)return false;
    for(size_t i=0;i<count;i++){if(!messages[i]||strlen(messages[i])>=PSO_CYBER_MESSAGE_BYTES)return false;}
    memset(c->messages,0,sizeof c->messages);for(size_t i=0;i<count;i++)snprintf(c->messages[i],PSO_CYBER_MESSAGE_BYTES,"%s",messages[i]);c->message_count=count;return true;
}
PsoCyber *pso_cyber_create(SDL_Renderer *renderer,const char *fallback_font){
    if(!renderer)return NULL;
    PsoCyber *c=calloc(1,sizeof *c);
    if(!c)return NULL;
    c->ttf_owned=TTF_WasInit()==0;
    if(c->ttf_owned&&TTF_Init()<0){free(c);return NULL;}
    c->renderer=renderer;c->settings=pso_cyber_defaults();c->glyph_alpha_gain=1.f;c->glyph_center_visibility_scale=1.f;c->palette=(PsoCyberPalette){{2,7,13,255},{13,72,168,255},{26,128,112,255}};
    pso_cyber_set_messages(c,NULL,0);const char *font=SDL_getenv("PSO_GLYPH_FONT");
    if(font&&*font&&font_load(c,font))return c;
    if(font&&*font)fprintf(stderr,"[Cyber] Cannot open glyph font: %s\n",font);
    const char *atlas=SDL_getenv("PSO_GLYPH_ATLAS");char local[4096];char *pref=NULL;
    if(!atlas||!*atlas){pref=SDL_GetPrefPath("wozt","proto-pso-menu");if(pref){int n=SDL_snprintf(local,sizeof local,"%spso-glyph-reference-0948.bmp",pref);if(n>=0&&(size_t)n<sizeof local)atlas=local;}}
    bool loaded=atlas&&*atlas&&atlas_load(c,atlas);if(loaded)fprintf(stderr,"[Cyber] Glyph atlas loaded: %s\n",atlas);SDL_free(pref);
    if(!loaded&&!font_load(c,fallback_font)){pso_cyber_destroy(c);return NULL;}if(!loaded)fprintf(stderr,"[Cyber] Reference atlas unavailable; using font fallback\n");return c;
}
void pso_cyber_destroy(PsoCyber *c){if(!c)return;cache_destroy(c);glyphs_destroy(c);if(c->ttf_owned)TTF_Quit();free(c);}
bool pso_cyber_load_atlas(PsoCyber *c,const char *path){return c&&path&&atlas_load(c,path);}
bool pso_cyber_load_font(PsoCyber *c,const char *path){return c&&path&&font_load(c,path);}
bool pso_cyber_load_glyph_set(PsoCyber *c,PsoCyberGlyphSet set,const char *path){
    return pso_cyber_load_glyph_set_tuned(c,set,path,75,210);
}
bool pso_cyber_load_glyph_set_tuned(PsoCyber *c,PsoCyberGlyphSet set,const char *path,int stroke_weight,int unicode_gain){
    return c&&path&&set>=PSO_CYBER_GLYPH_SET_LATIN&&set<PSO_CYBER_GLYPH_SET_COUNT&&font_load_text(c,path,glyph_set_text[set],stroke_weight,unicode_gain);
}
void pso_cyber_configure(PsoCyber *c,const PsoCyberSettings *settings){if(!c||!settings)return;if(c->settings.grid_intensity!=settings->grid_intensity){c->grid_cache_valid=false;c->grid_revision++;}c->settings=*settings;}
const PsoCyberSettings *pso_cyber_settings(const PsoCyber *c){return c?&c->settings:NULL;}
void pso_cyber_palette(PsoCyber *c,const PsoCyberPalette *palette){if(!c||!palette)return;if(SDL_memcmp(&c->palette.grid,&palette->grid,sizeof palette->grid)!=0){c->grid_cache_valid=false;c->grid_revision++;}c->palette=*palette;}
void pso_cyber_get_palette(const PsoCyber *c,PsoCyberPalette *out){if(out)*out=c?c->palette:(PsoCyberPalette){{2,7,13,255},{13,72,168,255},{26,128,112,255}};}
static bool same_geometry(const PsoCyberSettings *a,const PsoCyberSettings *b){return a->cell==b->cell&&a->curvature==b->curvature&&a->vertical_curvature==b->vertical_curvature&&a->vertical_fov==b->vertical_fov&&a->glyph_scale==b->glyph_scale;}
static bool project(const PsoCyber *c,float x,float y,SDL_Point *out){float px,py;if(!cyber_project_reference_fov(x,y,c->settings.curvature,c->settings.vertical_curvature,c->settings.vertical_fov,&px,&py))return false;*out=(SDL_Point){(int)lroundf(px),(int)lroundf(py)};return true;}
static bool project_float(const PsoCyber *c,float x,float y,float *px,float *py){return cyber_project_reference_fov(x,y,c->settings.curvature,c->settings.vertical_curvature,c->settings.vertical_fov,px,py);}
static bool cache_build(PsoCyber *c){
    int cell=c->settings.cell>=24&&c->settings.cell<=80?c->settings.cell:64,ratio=2;float pitch=cell/(float)ratio;
    int gx=(int)ceilf(1440.f/pitch),gy=(int)ceilf(810.f/pitch),h_count=2*gx+1,v_count=2*gy+1,h_rows=2*gy+1,v_cols=2*gx+1;
    size_t hn=(size_t)h_rows*h_count,vn=(size_t)v_cols*v_count,gcap=(size_t)((gx+ratio-1)/ratio*2+1)*((gy+ratio-1)/ratio*2+1);
    SDL_Point *horizontal=malloc(hn*sizeof *horizontal),*vertical=malloc(vn*sizeof *vertical);CyberGlyphGeometry *glyphs=calloc(gcap,sizeof *glyphs);SDL_Vertex *batch=malloc(gcap*4*sizeof *batch);int *indices=malloc(gcap*6*sizeof *indices);
    if(!horizontal||!vertical||!glyphs||!batch||!indices){free(horizontal);free(vertical);free(glyphs);free(batch);free(indices);return false;}
    for(int row=-gy;row<=gy;row++){SDL_Point *line=horizontal+(size_t)(row+gy)*h_count;float y=540.f+row*pitch;for(int i=-gx;i<=gx;i++)if(!project(c,960.f+i*pitch,y,&line[i+gx]))line[i+gx]=(SDL_Point){-9999,-9999};}
    for(int col=-gx;col<=gx;col++){SDL_Point *line=vertical+(size_t)(col+gx)*v_count;float x=960.f+col*pitch;for(int i=-gy;i<=gy;i++)if(!project(c,x,540.f+i*pitch,&line[i+gy]))line[i+gy]=(SDL_Point){-9999,-9999};}
    int glyph_gx=(gx+ratio-1)/ratio,glyph_gy=(gy+ratio-1)/ratio;size_t n=0;float scale=c->settings.glyph_scale>=20&&c->settings.glyph_scale<=100?c->settings.glyph_scale/100.f:.45f;
    for(int row=-glyph_gy;row<=glyph_gy;row++)for(int col=-glyph_gx;col<=glyph_gx;col++){
        CyberGlyphGeometry *g=&glyphs[n];float x=960.f+col*cell,y=540.f+row*cell;SDL_Point p;if(!project(c,x,y,&p)||p.x<-160||p.x>2080||p.y<-160||p.y>1240)continue;
        int aspect=c->glyph_count?c->width[0]-c->height[0]:0;float gw=cell*scale,gh=gw;if(aspect>0)gh*=c->height[0]/(float)c->width[0];else if(aspect<0)gw*=c->width[0]/(float)c->height[0];
        static const float u[4]={0,1,1,0},t[4]={0,0,1,1};bool ok=true;
        for(int i=0;i<4;i++){float px,py;if(!project_float(c,x+(u[i]-.5f)*gw,y+(t[i]-.5f)*gh,&px,&py)){ok=false;break;}g->vertices[i]=(SDL_Vertex){.position={px,py},.color={c->palette.glyph.r,c->palette.glyph.g,c->palette.glyph.b,255},.tex_coord={u[i],t[i]}};}
        if(!ok)continue;
        float xx,xy,yx,yy;
        if(!cyber_reference_basis(x,y,c->settings.curvature,c->settings.vertical_curvature,c->settings.vertical_fov,&xx,&xy,&yx,&yy))continue;
        int dw=(int)lroundf(gw*hypotf(xx,xy)),dh=(int)lroundf(gh*hypotf(yx,yy));if(dw<1)dw=1;if(dh<1)dh=1;
        g->center=p;g->fallback=(SDL_Rect){p.x-dw/2,p.y-dh/2,dw,dh};g->angle=atan2f(xy,xx)*57.2957795f;g->row=row+256;g->col=col+256;g->seed=cyber_hash((uint32_t)(g->row*4096+g->col+1));n++;
    }
    cache_destroy(c);c->horizontal=horizontal;c->vertical=vertical;c->glyph_geometry=glyphs;c->batch_vertices=batch;c->batch_indices=indices;c->glyph_capacity=gcap;c->glyph_count_cached=n;c->gx=gx;c->gy=gy;c->h_count=h_count;c->v_count=v_count;c->h_rows=h_rows;c->v_cols=v_cols;c->geometry_settings=c->settings;c->cache_valid=true;c->grid_revision++;c->stats.geometry_rebuilds++;c->stats.glyphs=(unsigned)n;c->stats.grid_points=(unsigned)(hn+vn);c->stats.cache_bytes=hn*sizeof *horizontal+vn*sizeof *vertical+gcap*sizeof *glyphs+gcap*4*sizeof *batch+gcap*6*sizeof *indices;return true;
}
static void draw_grid_line(PsoCyber *c,const SDL_Point *points,int count){
    for(int i=0;i<count-1;i+=5){int end=i+5;if(end>=count)end=count-1;if(abs(points[i].x)>5000||abs(points[i].y)>5000||abs(points[end].x)>5000||abs(points[end].y)>5000)continue;const SDL_Point m=points[(i+end)/2];int a=(int)lroundf(c->settings.grid_intensity*2.55f*cyber_grid_visibility(m.x,m.y));if(a<=0)continue;SDL_SetRenderDrawColor(c->renderer,c->palette.grid.r,c->palette.grid.g,c->palette.grid.b,(Uint8)a);SDL_RenderDrawLines(c->renderer,points+i,end-i+1);}
}
static unsigned draw_grid(PsoCyber *c){unsigned calls=0;for(int row=0;row<c->h_rows;row++){draw_grid_line(c,c->horizontal+(size_t)row*c->h_count,c->h_count);calls+=(unsigned)((c->h_count-1+4)/5);}for(int col=0;col<c->v_cols;col++){draw_grid_line(c,c->vertical+(size_t)col*c->v_count,c->v_count);calls+=(unsigned)((c->v_count-1+4)/5);}return calls;}
static bool draw_cached_grid(PsoCyber *c,int w,int h,unsigned *calls){
    SDL_RendererInfo info={0};SDL_GetRendererInfo(c->renderer,&info);
    if((info.flags&SDL_RENDERER_SOFTWARE)||!SDL_RenderTargetSupported(c->renderer)||w<1||h<1)return false;
    if(!c->grid_cache||c->grid_w!=w||c->grid_h!=h){SDL_DestroyTexture(c->grid_cache);c->grid_cache=SDL_CreateTexture(c->renderer,SDL_PIXELFORMAT_RGBA8888,SDL_TEXTUREACCESS_TARGET,w,h);c->grid_w=w;c->grid_h=h;c->grid_cache_valid=false;if(!c->grid_cache)return false;SDL_SetTextureBlendMode(c->grid_cache,SDL_BLENDMODE_BLEND);}
    if(!c->grid_cache_valid){SDL_Texture *target=SDL_GetRenderTarget(c->renderer);Uint8 r,g,b,a;SDL_BlendMode blend;SDL_GetRenderDrawColor(c->renderer,&r,&g,&b,&a);SDL_GetRenderDrawBlendMode(c->renderer,&blend);if(SDL_SetRenderTarget(c->renderer,c->grid_cache)!=0)return false;SDL_SetRenderDrawBlendMode(c->renderer,SDL_BLENDMODE_NONE);SDL_SetRenderDrawColor(c->renderer,0,0,0,0);SDL_RenderClear(c->renderer);SDL_SetRenderDrawBlendMode(c->renderer,SDL_BLENDMODE_BLEND);*calls+=draw_grid(c);SDL_SetRenderTarget(c->renderer,target);SDL_SetRenderDrawColor(c->renderer,r,g,b,a);SDL_SetRenderDrawBlendMode(c->renderer,blend);c->grid_intensity=c->settings.grid_intensity;c->grid_color=c->palette.grid;c->grid_cache_valid=true;}
    if(SDL_RenderCopy(c->renderer,c->grid_cache,NULL,NULL)!=0)return false;
    (*calls)++;
    return true;
}
static int character_index(char c){return c>='A'&&c<='Z'?c-'A':c>='0'&&c<='9'?26+c-'0':-1;}
static int glyph_index(const PsoCyber *c,const CyberGlyphGeometry *g,uint32_t epoch){
    if(c->settings.messages&&g->row%5==1&&c->message_count){const char *text=c->messages[(unsigned)(g->row/5)%c->message_count];size_t pos=((size_t)g->col+(size_t)(epoch/12))%strlen(text);int i=character_index(text[pos]);if(i>=0&&i<c->glyph_count)return i;}
    return c->glyph_count?(int)(cyber_hash(g->seed^cyber_hash(epoch))%(uint32_t)c->glyph_count):0;
}
static bool cache_ensure(PsoCyber *c,int *out_w,int *out_h){
    if(!c||!c->renderer)return false;
    int w=0,h=0;SDL_RenderGetLogicalSize(c->renderer,&w,&h);
    if(!c->cache_valid||!same_geometry(&c->settings,&c->geometry_settings)||w!=c->logical_w||h!=c->logical_h){c->logical_w=w;c->logical_h=h;if(!cache_build(c))return false;}
    if(out_w)*out_w=w;
    if(out_h)*out_h=h;
    return true;
}

bool pso_cyber_grid(PsoCyber *c,PsoCyberGrid *out){
    int w=0,h=0;
    if(out)*out=(PsoCyberGrid){0};
    if(!out||!cache_ensure(c,&w,&h))return false;
    *out=(PsoCyberGrid){.horizontal=c->horizontal,.vertical=c->vertical,
        .horizontal_rows=c->h_rows,.horizontal_points=c->h_count,
        .vertical_columns=c->v_cols,.vertical_points=c->v_count,
        .logical_width=w,.logical_height=h,
        .color=c->palette.grid,.intensity=c->settings.grid_intensity,
        .revision=c->grid_revision};
    return true;
}

static int glyph_center_visibility(const PsoCyber *c){
    int center=(int)lroundf(c->settings.center_visibility*c->glyph_center_visibility_scale);
    return center<1?1:(center>100?100:center);
}
static size_t glyph_batch_build(PsoCyber *c,double seconds){
    if(!c||!c->atlas||!c->atlas_surface||!c->settings.glyphs)return 0;
    double cycle=fmod(seconds*1000.0/(c->settings.refresh_ms>=60?c->settings.refresh_ms:320),1048576.0);
    const int indices[]={0,1,2,0,2,3};size_t batched=0;
    for(size_t n=0;n<c->glyph_count_cached;n++){
        CyberGlyphGeometry *g=&c->glyph_geometry[n];double t=cycle+(g->seed&65535u)/65536.0;
        uint32_t epoch=(uint32_t)floor(t);CyberPhase phase=cyber_phase(t-floor(t),c->settings.hold_percent,c->settings.blank_percent);
        int index=glyph_index(c,g,epoch+(uint32_t)phase.next);if(phase.alpha<=0)continue;
        float visibility=cyber_visibility(g->center.x,g->center.y,glyph_center_visibility(c));
        float opacity=c->settings.glyph_intensity/100.f*c->glyph_alpha_gain;if(opacity>1.f)opacity=1.f;
        int alpha=(int)lroundf(255.f*opacity*visibility*phase.alpha);if(alpha<=0)continue;
        float u=(index%6)/6.f,v=(index/6)/6.f;
        for(int i=0;i<4;i++){c->batch_vertices[batched*4+i]=g->vertices[i];c->batch_vertices[batched*4+i].color=(SDL_Color){c->palette.glyph.r,c->palette.glyph.g,c->palette.glyph.b,(Uint8)alpha};c->batch_vertices[batched*4+i].tex_coord.x=u+g->vertices[i].tex_coord.x/6.f;c->batch_vertices[batched*4+i].tex_coord.y=v+g->vertices[i].tex_coord.y/6.f;}
        for(int i=0;i<6;i++)c->batch_indices[batched*6+i]=(int)(batched*4+indices[i]);
        batched++;
    }
    return batched;
}

bool pso_cyber_glyph_batch(PsoCyber *c,double seconds,PsoCyberGlyphBatch *out){
    int w=0,h=0;if(out)*out=(PsoCyberGlyphBatch){0};
    if(!out||!cache_ensure(c,&w,&h))return false;
    size_t count=glyph_batch_build(c,seconds);if(!count)return false;
    *out=(PsoCyberGlyphBatch){.atlas=c->atlas_surface,.vertices=c->batch_vertices,.indices=c->batch_indices,
        .vertex_count=(int)(count*4),.index_count=(int)(count*6),.logical_width=w,.logical_height=h,.atlas_revision=c->atlas_revision};
    return true;
}

bool pso_cyber_render_layers(PsoCyber *c,double seconds,unsigned layers){
    int w=0,h=0;
    if(!cache_ensure(c,&w,&h))return false;
    SDL_BlendMode blend;SDL_GetRenderDrawBlendMode(c->renderer,&blend);
    SDL_SetRenderDrawBlendMode(c->renderer,SDL_BLENDMODE_BLEND);
    if(layers&PSO_CYBER_LAYER_CLEAR){
        SDL_Color b=c->palette.background;
        SDL_SetRenderDrawColor(c->renderer,(Uint8)((b.r*b.a+127)/255),(Uint8)((b.g*b.a+127)/255),(Uint8)((b.b*b.a+127)/255),b.a);
        SDL_RenderClear(c->renderer);
    }
    c->stats.last_draw_calls=0;c->stats.last_glyph_draws=0;
    if(layers&PSO_CYBER_LAYER_GRID){if(!draw_cached_grid(c,w,h,&c->stats.last_draw_calls))c->stats.last_draw_calls+=draw_grid(c);}
    if((layers&PSO_CYBER_LAYER_GLYPHS)&&c->settings.glyphs&&c->glyph_count){double cycle=fmod(seconds*1000.0/(c->settings.refresh_ms>=60?c->settings.refresh_ms:320),1048576.0);const int indices[]={0,1,2,0,2,3};size_t batched=0;float opacity=c->settings.glyph_intensity/100.f*c->glyph_alpha_gain;if(opacity>1.f)opacity=1.f;
        for(size_t n=0;n<c->glyph_count_cached;n++){CyberGlyphGeometry *g=&c->glyph_geometry[n];double t=cycle+(g->seed&65535u)/65536.0;uint32_t epoch=(uint32_t)floor(t);CyberPhase phase=cyber_phase(t-floor(t),c->settings.hold_percent,c->settings.blank_percent);int index=glyph_index(c,g,epoch+(uint32_t)phase.next);SDL_Texture *tex=c->glyphs[index];if((!c->atlas&&!tex)||phase.alpha<=0)continue;float visibility=cyber_visibility(g->center.x,g->center.y,glyph_center_visibility(c));int alpha=(int)lroundf(255.f*opacity*visibility*phase.alpha);if(alpha<=0)continue;
            if(c->atlas){
                float u=(index%6)/6.f,v=(index/6)/6.f;
                for(int i=0;i<4;i++){c->batch_vertices[batched*4+i]=g->vertices[i];c->batch_vertices[batched*4+i].color=(SDL_Color){c->palette.glyph.r,c->palette.glyph.g,c->palette.glyph.b,(Uint8)alpha};c->batch_vertices[batched*4+i].tex_coord.x=u+g->vertices[i].tex_coord.x/6.f;c->batch_vertices[batched*4+i].tex_coord.y=v+g->vertices[i].tex_coord.y/6.f;}
                for(int i=0;i<6;i++)c->batch_indices[batched*6+i]=(int)(batched*4+indices[i]);
                batched++;
                continue;
            }
            for(int i=0;i<4;i++)g->vertices[i].color=(SDL_Color){c->palette.glyph.r,c->palette.glyph.g,c->palette.glyph.b,(Uint8)alpha};
#if SDL_VERSION_ATLEAST(2,0,18)
            if(SDL_RenderGeometry(c->renderer,tex,g->vertices,4,indices,6)==0){c->stats.last_draw_calls++;c->stats.last_glyph_draws++;continue;}
#endif
            SDL_SetTextureColorMod(tex,c->palette.glyph.r,c->palette.glyph.g,c->palette.glyph.b);SDL_SetTextureAlphaMod(tex,(Uint8)alpha);SDL_RenderCopyEx(c->renderer,tex,NULL,&g->fallback,g->angle,NULL,SDL_FLIP_NONE);c->stats.last_draw_calls++;c->stats.last_glyph_draws++;
        }
        if(c->atlas&&batched){
#if SDL_VERSION_ATLEAST(2,0,18)
            if(SDL_RenderGeometry(c->renderer,c->atlas,c->batch_vertices,(int)(batched*4),c->batch_indices,(int)(batched*6))==0){c->stats.last_draw_calls++;c->stats.last_glyph_draws+=(unsigned)batched;}
#endif
        }
    }
    SDL_SetRenderDrawBlendMode(c->renderer,blend);return true;
}
bool pso_cyber_render(PsoCyber *c,double seconds){return pso_cyber_render_layers(c,seconds,PSO_CYBER_LAYER_ALL);}
void pso_cyber_stats(const PsoCyber *c,PsoCyberStats *out){if(!out)return;*out=c?c->stats:(PsoCyberStats){0};}
