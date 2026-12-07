/* Optional framebuffer post-process. Included by gles.c; no SDL readback. */
#include "retro_shaders.inc.h"
static void retro_release(PsoGles *g){
    if(g->fx_fbo)glDeleteFramebuffers(1,&g->fx_fbo);
    glDeleteTextures(5,g->fx_tex);
    if(g->fx_blur)glDeleteProgram(g->fx_blur);
    if(g->fx_history)glDeleteProgram(g->fx_history);
    if(g->fx_final)glDeleteProgram(g->fx_final);
    g->fx_fbo=g->fx_blur=g->fx_history=g->fx_final=0;
    memset(g->fx_tex,0,sizeof g->fx_tex);g->fx_w=g->fx_h=g->fx_div=0;g->fx_history_valid=false;
}
static bool retro_prepare(PsoGles *g,int w,int h,int div){
    if(!g->fx_final){g->fx_blur=program(retro_blur_src);g->fx_history=program(retro_history_src);g->fx_final=program(retro_final_src);if(!g->fx_blur||!g->fx_history||!g->fx_final)return false;}
    if(g->fx_w==w&&g->fx_h==h&&g->fx_div==div)return true;
    if(g->fx_fbo)glDeleteFramebuffers(1,&g->fx_fbo);
    glDeleteTextures(5,g->fx_tex);memset(g->fx_tex,0,sizeof g->fx_tex);
    glGenFramebuffers(1,&g->fx_fbo);glGenTextures(5,g->fx_tex);
    int lw=w/div,lh=h/div;if(lw<1)lw=1;if(lh<1)lh=1;
    glActiveTexture(GL_TEXTURE0);
    for(int i=0;i<5;++i){glBindTexture(GL_TEXTURE_2D,g->fx_tex[i]);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,i?lw:w,i?lh:h,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);}
    glBindFramebuffer(GL_FRAMEBUFFER,g->fx_fbo);
    for(int i=1;i<5;++i){glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,g->fx_tex[i],0);if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE){glBindFramebuffer(GL_FRAMEBUFFER,0);return false;}glViewport(0,0,lw,lh);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);}
    glBindFramebuffer(GL_FRAMEBUFFER,0);
    g->fx_w=w;g->fx_h=h;g->fx_div=div;g->fx_history_valid=false;g->fx_ping=0;
    return glGetError()==GL_NO_ERROR;
}
static void retro_texture(GLuint p,const char *name,int unit,GLuint texture){glActiveTexture(GL_TEXTURE0+unit);glBindTexture(GL_TEXTURE_2D,texture);glUniform1i(glGetUniformLocation(p,name),unit);}
static void retro_quad(PsoGles *g,GLuint p){
    glBindBuffer(GL_ARRAY_BUFFER,g->vbo);GLint a=glGetAttribLocation(p,"VertexCoord"),b=glGetAttribLocation(p,"TexCoord");
    if(a<0||b<0)return;
    glEnableVertexAttribArray(a);glEnableVertexAttribArray(b);
    glVertexAttribPointer(a,2,GL_FLOAT,GL_FALSE,4*sizeof(GLfloat),0);glVertexAttribPointer(b,2,GL_FLOAT,GL_FALSE,4*sizeof(GLfloat),(void*)(2*sizeof(GLfloat)));
    glDrawArrays(GL_TRIANGLE_STRIP,0,4);glDisableVertexAttribArray(a);glDisableVertexAttribArray(b);
}
static void retro_target(PsoGles *g,int i,int w,int h){glBindFramebuffer(GL_FRAMEBUFFER,g->fx_fbo);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,g->fx_tex[i],0);glViewport(0,0,w,h);}
static unsigned retro_rng(PsoGles *g){g->fx_rng=g->fx_rng*1664525u+1013904223u;return g->fx_rng;}
static bool retro_process(PsoGles *g,int x,int y,int w,int h){
    PsoRetroFx q=g->fx; pso_retro_normalize(&q);
    uint32_t now=SDL_GetTicks();
    uint32_t elapsed=now-q.power_start;
    if(q.power_cycle&&elapsed>=2200){q.power_cycle=false;g->fx.power_cycle=false;}
    if(!pso_retro_active(&q)){g->fx_history_valid=false;g->fx_next_jitter=0;return true;}
    if(g->fx_failed)return true;
    /* Original framebuffer remains untouched until the final pass. */
    if(!retro_prepare(g,w,h,q.quality))goto fail;
    glBindFramebuffer(GL_FRAMEBUFFER,0);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,g->fx_tex[0]);
    glCopyTexSubImage2D(GL_TEXTURE_2D,0,0,0,x,y,w,h);
    if(glGetError()!=GL_NO_ERROR)goto fail;
    int lw=w/q.quality,lh=h/q.quality;if(lw<1)lw=1;if(lh<1)lh=1;
    if(q.bloom||q.halation){
        GLuint p=g->fx_blur;glUseProgram(p);retro_target(g,1,lw,lh);retro_texture(p,"Scene",0,g->fx_tex[0]);
        f2(p,"Direction",q.bloom_radius/(3.f*w),0);f1(p,"Threshold",q.bloom_threshold/100.f);f1(p,"Extract",1);retro_quad(g,p);
        retro_target(g,2,lw,lh);retro_texture(p,"Scene",0,g->fx_tex[1]);f2(p,"Direction",0,q.bloom_radius/(3.f*h));f1(p,"Extract",0);retro_quad(g,p);
    }
    if(q.persistence){
        GLuint p=g->fx_history;glUseProgram(p);int dst=3+(g->fx_ping^1);retro_target(g,dst,lw,lh);
        retro_texture(p,"Scene",0,g->fx_tex[0]);retro_texture(p,"Previous",1,g->fx_tex[3+g->fx_ping]);
        float dt=(now-g->fx_last)/1000.f;if(dt>1.f)dt=1.f;
        f1(p,"DesktopAlpha",0.f);f1(p,"Decay",g->fx_history_valid?expf(-dt/(q.decay_ms/1000.f)):0.f);retro_quad(g,p);
        g->fx_ping^=1;g->fx_history_valid=true;
    }else g->fx_history_valid=false;
    g->fx_last=now;
    if(glGetError()!=GL_NO_ERROR)goto fail;
    glBindFramebuffer(GL_FRAMEBUFFER,0);glViewport(x,y,w,h);
    GLuint p=g->fx_final;glUseProgram(p);
    retro_texture(p,"Scene",0,g->fx_tex[0]);retro_texture(p,"Bloom",1,g->fx_tex[2]);retro_texture(p,"History",2,g->fx_tex[3+g->fx_ping]);
    f1(p,"DesktopAlpha",g->desktop_alpha?1.f:0.f);f2(p,"Size",w,h);f1(p,"Time",(now%3600000u)/1000.f);
    f1(p,"BloomAmount",q.bloom/100.f);
    f1(p,"Halation",q.halation/100.f);
    f1(p,"Persistence",q.persistence/100.f);
    f1(p,"Ghost",q.ghost/100.f);
    f1(p,"GhostPx",q.ghost_px);
    f1(p,"Noise",q.noise/100.f);
    f1(p,"Grain",q.grain);
    f1(p,"NoiseRate",q.noise_rate);
    f1(p,"Glow",q.glow/100.f);
    f1(p,"GlowSpeed",q.glow_speed/10.f);
    f1(p,"GlowWidth",q.glow_width/100.f);
    f1(p,"Sync",q.sync/100.f);
    f1(p,"SyncRate",q.sync_rate/10.f);
    f1(p,"SyncPx",q.sync_px);
    f1(p,"RGB",q.rgb/100.f);
    f1(p,"RGBX",q.rgb_x);
    f1(p,"RGBY",q.rgb_y);
    f1(p,"Bleed",q.bleed/100.f);
    f1(p,"RandomFlicker",q.flicker/100.f);
    f1(p,"FlickerRate",q.flicker_rate);
    f1(p,"Ambient",q.ambient/100.f);
    f1(p,"Reflection",q.reflection/100.f);
    f1(p,"ReflectionSize",q.reflection_size/100.f);
    f1(p,"Mask",q.mask/100.f);
    f1(p,"MaskType",q.mask_type);
    f1(p,"MaskPitch",q.mask_pitch);
    f1(p,"Interlace",q.interlace/100.f);
    f1(p,"Roll",q.roll/100.f);
    f1(p,"RollSpeed",q.roll_speed/10.f);
    f1(p,"Breathing",q.breathing/100.f);
    f1(p,"Dropout",q.dropout/100.f);
    f1(p,"DropoutRate",q.dropout_rate/10.f);
    if(q.jitter){
        if(!g->fx_next_jitter){g->fx_rng=now^0x9e3779b9u;g->fx_next_jitter=now+1000u*q.jitter_rate;}
        if((int32_t)(now-g->fx_next_jitter)>=0){g->fx_jitter_until=now+(uint32_t)q.jitter_ms;g->fx_jitter_sign=(retro_rng(g)&0x80000000u)?1:-1;g->fx_next_jitter=now+500u*q.jitter_rate+retro_rng(g)%(1000u*q.jitter_rate);}
    }else {g->fx_next_jitter=0;g->fx_jitter_until=0;}
    f1(p,"JitterX",q.jitter && (int32_t)(g->fx_jitter_until-now)>0?q.jitter_px*q.jitter/100.f*g->fx_jitter_sign:0);
    float power=1.f;if(q.power_cycle){if(elapsed<700)power=1-elapsed/700.f;else if(elapsed<1000)power=0;else power=(elapsed-1000)/1200.f;}
    f1(p,"Power",power);retro_quad(g,p);glActiveTexture(GL_TEXTURE0);
    if(glGetError()==GL_NO_ERROR)return true;
    /* Restore the captured unmodified frame if the composite failed. */
    glUseProgram(g->fx_history);retro_texture(g->fx_history,"Scene",0,g->fx_tex[0]);
    retro_texture(g->fx_history,"Previous",1,g->fx_tex[0]);f1(g->fx_history,"DesktopAlpha",g->desktop_alpha?1.f:0.f);f1(g->fx_history,"Decay",0);retro_quad(g,g->fx_history);glActiveTexture(GL_TEXTURE0);
    bool restored=glGetError()==GL_NO_ERROR;g->fx_failed=true;
    fprintf(stderr,"[Retro FX] Composite failed; optional effects disabled\n");return restored;
fail:
    glBindFramebuffer(GL_FRAMEBUFFER,0);glViewport(x,y,w,h);glActiveTexture(GL_TEXTURE0);
    retro_release(g);g->fx_failed=true;while(glGetError()!=GL_NO_ERROR){}
    fprintf(stderr,"[Retro FX] Optional passes unavailable; Dogway retained\n");return true;
}
void pso_gles_retro_settings(PsoGles *g,const PsoRetroFx *q){if(!g||!q)return;g->fx=*q;pso_retro_normalize(&g->fx);}
bool pso_gles_retro_ready(const PsoGles *g){return g&&g->fx_final&&!g->fx_failed;}
