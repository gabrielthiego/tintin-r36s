/* libGLESv2.so falso: so o que o Mesa nao exporta com esse nome (OES) */
#define _GNU_SOURCE
#include <stdio.h>
#include <dlfcn.h>
#include <stdlib.h>
static int tracegl(void){ static int v=-1; if(v<0) v=getenv("TINTIN_TRACEGL")?1:0; return v; }
static long trace_n=0;
#define TRACE(name) do{ if(tracegl() && ++trace_n<=400){ fprintf(stderr,"[gl] %s\n",name); fflush(stderr);} }while(0)
typedef void *(*MapRangeFn)(unsigned,int,int,unsigned);
typedef unsigned char (*UnmapFn)(unsigned);
void *glMapBufferOES(unsigned target,unsigned access){
  MapRangeFn f=(MapRangeFn)dlsym(RTLD_DEFAULT,"glMapBufferRange");
  if(!f) f=(MapRangeFn)dlsym(RTLD_DEFAULT,"glMapBufferRangeEXT");
  fprintf(stderr,"[gles2] glMapBufferOES target=0x%x access=0x%x rangeFn=%p\n",target,access,(void*)f); fflush(stderr);
  if(!f) return 0;
  /* tamanho desconhecido: tenta 1MB; se falhar, devolve NULL p/ jogo tratar */
  return f(target,0,1<<20,0x0002 /*GL_MAP_WRITE_BIT*/|0x0008 /*INVALIDATE_BUFFER*/);
}
unsigned char glUnmapBufferOES(unsigned target){
  UnmapFn f=(UnmapFn)dlsym(RTLD_DEFAULT,"glUnmapBuffer");
  if(!f) f=(UnmapFn)dlsym(RTLD_DEFAULT,"glUnmapBufferOES");
  fprintf(stderr,"[gles2] glUnmapBufferOES target=0x%x fn=%p\n",target,(void*)f); fflush(stderr);
  return f?f(target):1;
}
/* Pontes float softfp(jogo)->hard-float(Mesa): compilar softfp. */
#define HARD __attribute__((pcs("aapcs-vfp")))
static void *grs(const char *n){ return dlsym(RTLD_NEXT,n); }
void glClearColor(float r,float g,float b,float a){
  TRACE("glClearColor");
  typedef void (HARD *Fn)(float,float,float,float); ((Fn)grs("glClearColor"))(r,g,b,a); }
void glUniform1f(int loc,float v){
  TRACE("glUniform1f");
  typedef void (HARD *Fn)(int,float); ((Fn)grs("glUniform1f"))(loc,v); }
void glUniform2f(int loc,float a,float b){
  TRACE("glUniform2f");
  typedef void (HARD *Fn)(int,float,float); ((Fn)grs("glUniform2f"))(loc,a,b); }
void glUniform3f(int loc,float a,float b,float c){
  TRACE("glUniform3f");
  typedef void (HARD *Fn)(int,float,float,float); ((Fn)grs("glUniform3f"))(loc,a,b,c); }
void glUniform4f(int loc,float a,float b,float c,float d){
  TRACE("glUniform4f");
  typedef void (HARD *Fn)(int,float,float,float,float); ((Fn)grs("glUniform4f"))(loc,a,b,c,d); }
void glDepthRangef(float n,float f){
  TRACE("glDepthRangef");
  typedef void (HARD *Fn)(float,float); ((Fn)grs("glDepthRangef"))(n,f); }
void glBlendColor(float r,float g,float b,float a){
  TRACE("glBlendColor");
  typedef void (HARD *Fn)(float,float,float,float); ((Fn)grs("glBlendColor"))(r,g,b,a); }
void glPolygonOffset(float f,float u){
  TRACE("glPolygonOffset");
  typedef void (HARD *Fn)(float,float); ((Fn)grs("glPolygonOffset"))(f,u); }
void glLineWidth(float w){
  TRACE("glLineWidth");
  typedef void (HARD *Fn)(float); ((Fn)grs("glLineWidth"))(w); }

/* ---------- GL falso (TINTIN_FAKEGL=1): sem contexto (menu dono da tela,
   GBM trava em D), sucesso fingido p/ provar init/render 60 quadros.
   Conta draw calls; nao desenha pixel nenhum. ---------- */
#include <stdlib.h>
#include <string.h>
static int fakegl(void){ static int v=-1; if(v<0) v=getenv("TINTIN_FAKEGL")?1:0; return v; }
static unsigned fake_id=100;
static long fake_draws=0, fake_clears=0;
#define FWD0(name,ret) ret name(void){ if(fakegl()) return (ret)0; TRACE(#name); typedef ret (*Fn)(void); return ((Fn)grs(#name))(); }
#define VOID1(name,t1) void name(t1 a){ if(fakegl()) return; TRACE(#name); typedef void (*Fn)(t1); ((Fn)grs(#name))(a); }
#define VOID2(name,t1,t2) void name(t1 a,t2 b){ if(fakegl()) return; TRACE(#name); typedef void (*Fn)(t1,t2); ((Fn)grs(#name))(a,b); }
#define VOID3(name,t1,t2,t3) void name(t1 a,t2 b,t3 c){ if(fakegl()) return; TRACE(#name); typedef void (*Fn)(t1,t2,t3); ((Fn)grs(#name))(a,b,c); }
#define VOID4(name,t1,t2,t3,t4) void name(t1 a,t2 b,t3 c,t4 d){ if(fakegl()) return; TRACE(#name); typedef void (*Fn)(t1,t2,t3,t4); ((Fn)grs(#name))(a,b,c,d); }
#define VOID5(name,t1,t2,t3,t4,t5) void name(t1 a,t2 b,t3 c,t4 d,t5 e){ if(fakegl()) return; TRACE(#name); typedef void (*Fn)(t1,t2,t3,t4,t5); ((Fn)grs(#name))(a,b,c,d,e); }
typedef unsigned GLenum; typedef unsigned GLuint; typedef int GLint; typedef int GLsizei;
typedef unsigned char GLboolean; typedef float GLfloat; typedef void GLvoid;
VOID1(glActiveTexture,GLenum) VOID2(glAttachShader,GLuint,GLuint)
VOID3(glBindAttribLocation,GLuint,GLuint,const char*)
VOID2(glBindBuffer,GLenum,GLuint)
/* glBindFramebuffer interceptado abaixo (escala so no FBO da tela) */
VOID2(glBindRenderbuffer,GLenum,GLuint) VOID2(glBindTexture,GLenum,GLuint)
VOID4(glBlendFuncSeparate,GLenum,GLenum,GLenum,GLenum)
VOID4(glBufferData,GLenum,long,const void*,GLenum)
VOID4(glBufferSubData,GLenum,long,long,const void*)
unsigned glCheckFramebufferStatus(GLenum t){ if(fakegl()) return 0x8CD5; TRACE("glCheckFramebufferStatus"); typedef unsigned (*Fn)(GLenum); return ((Fn)grs("glCheckFramebufferStatus"))(t); }
void glClear(unsigned m){ TRACE("glClear"); if(fakegl()){ if(++fake_clears<=3||fake_clears%60==0) fprintf(stderr,"[fakegl] glClear #%ld mask=0x%x draws=%ld\n",fake_clears,m,fake_draws),fflush(stderr); return; } typedef void (*Fn)(unsigned); ((Fn)grs("glClear"))(m); }
VOID1(glCompileShader,GLuint)
void glCompressedTexImage2D(GLenum a,GLint b,GLenum c,GLsizei d,GLsizei e,GLint f,GLsizei g,const void*h){ TRACE("glCompressedTexImage2D"); if(fakegl()) return; typedef void (*Fn)(GLenum,GLint,GLenum,GLsizei,GLsizei,GLint,GLsizei,const void*); ((Fn)grs("glCompressedTexImage2D"))(a,b,c,d,e,f,g,h); }
void glCompressedTexSubImage2D(GLenum a,GLint b,GLint c,GLint d,GLsizei e,GLsizei f,GLenum g,GLsizei h,const void*i){ TRACE("glCompressedTexSubImage2D"); if(fakegl()) return; typedef void (*Fn)(GLenum,GLint,GLint,GLint,GLsizei,GLsizei,GLenum,GLsizei,const void*); ((Fn)grs("glCompressedTexSubImage2D"))(a,b,c,d,e,f,g,h,i); }
GLuint glCreateProgram(void){ TRACE("glCreateProgram"); if(fakegl()) return fake_id++; typedef GLuint (*Fn)(void); return ((Fn)grs("glCreateProgram"))(); }
GLuint glCreateShader(GLenum t){ TRACE("glCreateShader"); if(fakegl()) return fake_id++; typedef GLuint (*Fn)(GLenum); return ((Fn)grs("glCreateShader"))(t); }
VOID1(glCullFace,GLenum)
VOID2(glDeleteBuffers,GLsizei,const GLuint*) VOID2(glDeleteFramebuffers,GLsizei,const GLuint*)
VOID1(glDeleteProgram,GLuint) VOID2(glDeleteRenderbuffers,GLsizei,const GLuint*)
VOID1(glDeleteShader,GLuint) VOID2(glDeleteTextures,GLsizei,const GLuint*)
VOID1(glDepthFunc,GLenum) VOID1(glDepthMask,GLboolean)
VOID1(glDisable,GLenum) VOID1(glDisableVertexAttribArray,GLuint)
void glDrawArrays(GLenum m,GLint f,GLsizei n){ TRACE("glDrawArrays"); if(fakegl()){ if(++fake_draws<=5||fake_draws%100==0) fprintf(stderr,"[fakegl] glDrawArrays #%ld mode=0x%x n=%d\n",fake_draws,m,n),fflush(stderr); return; } typedef void (*Fn)(GLenum,GLint,GLsizei); ((Fn)grs("glDrawArrays"))(m,f,n); }
void glDrawElements(GLenum m,GLsizei n,GLenum t,const void*i){ TRACE("glDrawElements"); if(fakegl()){ if(++fake_draws<=5||fake_draws%100==0) fprintf(stderr,"[fakegl] glDrawElements #%ld mode=0x%x n=%d\n",fake_draws,m,n),fflush(stderr); return; } typedef void (*Fn)(GLenum,GLsizei,GLenum,const void*); ((Fn)grs("glDrawElements"))(m,n,t,i); }
VOID1(glEnable,GLenum) VOID1(glEnableVertexAttribArray,GLuint)
void glFlush(void){ TRACE("glFlush"); if(fakegl()) return; typedef void (*Fn)(void); ((Fn)grs("glFlush"))(); }
VOID4(glFramebufferRenderbuffer,GLenum,GLenum,GLenum,GLuint)
VOID5(glFramebufferTexture2D,GLenum,GLenum,GLenum,GLuint,GLint)
VOID1(glFrontFace,GLenum)
#define GEN(name) void name(GLsizei n,GLuint*p){ TRACE(#name); if(fakegl()){ for(int i=0;i<n;i++) p[i]=fake_id++; return; } typedef void (*Fn)(GLsizei,GLuint*); ((Fn)grs(#name))(n,p); }
GEN(glGenBuffers) GEN(glGenFramebuffers) GEN(glGenRenderbuffers) GEN(glGenTextures)
GLint glGetAttribLocation(GLuint p,const char*n){ TRACE("glGetAttribLocation"); if(fakegl()) return (GLint)(fake_id++%16); typedef GLint (*Fn)(GLuint,const char*); return ((Fn)grs("glGetAttribLocation"))(p,n); }
unsigned glGetError(void){ TRACE("glGetError"); if(fakegl()) return 0; typedef unsigned (*Fn)(void); return ((Fn)grs("glGetError"))(); }
void glGetFloatv(GLenum p,GLfloat*v){ TRACE("glGetFloatv"); if(fakegl()){ if(v) v[0]=0; return; } typedef void (*Fn)(GLenum,GLfloat*); ((Fn)grs("glGetFloatv"))(p,v); }
/* ---------- escala 1280x720 virtual -> tela 640x480 (2026-12-30) ----------
   Jogo so tem gui_1280_720; viewport 1280x720 no fb 640x480 cortava a
   imagem (prova frame-sdl-kmsdrm-20261230). Rota provada da biblioteca:
   layout grande, desenho pequeno com barras. TINTIN_SCALE=letterbox
   (padrao, 640x360 centrado), fill (640x480 esticado) ou off (corta).
   So escala no FBO 0 (tela); passe em FBO proprio (bloom/blur) fica
   no tamanho que o jogo pediu. */
static int scale_mode(void){ static int v=-1;
  if(v<0){ const char *e=getenv("TINTIN_SCALE");
    v=(!e||!strcmp(e,"letterbox"))?1:(!strcmp(e,"fill")?2:0); } return v; }
static GLuint cur_fbo=0;
static GLint virt_vp[4]={0,0,1280,720};
static void scale_rect(const char *what,GLint x,GLint y,GLsizei w,GLsizei h,
                       GLint *ox,GLint *oy,GLsizei *ow,GLsizei *oh){
  *ox=x; *oy=y; *ow=w; *oh=h;
  if(!scale_mode()||cur_fbo!=0) return;
  if(scale_mode()==1){ /* letterbox uniforme 0.5, barra 60 em cima/baixo */
    *ox=x/2; *oy=60+y/2; *ow=(w+1)/2; *oh=(h+1)/2;
  }else{ /* fill: 0.5 x 0.6667 */
    *ox=x/2; *oy=y*2/3; *ow=(w+1)/2; *oh=(h*2+2)/3;
  }
  static long log_n=0;
  if(++log_n<=40){ fprintf(stderr,"[escala] %s fbo=%u %d,%d %dx%d -> %d,%d %dx%d\n",
    what,cur_fbo,x,y,w,h,*ox,*oy,*ow,*oh); fflush(stderr); }
}
void glBindFramebuffer(GLenum t,GLuint f){ TRACE("glBindFramebuffer");
  if(fakegl()) return;
  if(t==0x8D40 /*GL_FRAMEBUFFER*/||t==0x8CA9 /*DRAW_FRAMEBUFFER*/){
    if(f!=cur_fbo){ static long bn=0;
      if(++bn<=40){ fprintf(stderr,"[escala] bind FBO %u (era %u)\n",f,cur_fbo); fflush(stderr); } }
    cur_fbo=f; }
  typedef void (*Fn)(GLenum,GLuint); ((Fn)grs("glBindFramebuffer"))(t,f); }
void glViewport(GLint x,GLint y,GLsizei w,GLsizei h){ TRACE("glViewport");
  if(fakegl()) return;
  if(cur_fbo==0){ virt_vp[0]=x; virt_vp[1]=y; virt_vp[2]=w; virt_vp[3]=h; }
  GLint ox,oy; GLsizei ow,oh; scale_rect("glViewport",x,y,w,h,&ox,&oy,&ow,&oh);
  typedef void (*Fn)(GLint,GLint,GLsizei,GLsizei); ((Fn)grs("glViewport"))(ox,oy,ow,oh); }
void glScissor(GLint x,GLint y,GLsizei w,GLsizei h){ TRACE("glScissor");
  if(fakegl()) return;
  GLint ox,oy; GLsizei ow,oh; scale_rect("glScissor",x,y,w,h,&ox,&oy,&ow,&oh);
  typedef void (*Fn)(GLint,GLint,GLsizei,GLsizei); ((Fn)grs("glScissor"))(ox,oy,ow,oh); }
void glGetIntegerv(GLenum p,GLint*v){ TRACE("glGetIntegerv"); if(fakegl()){ if(v){ if(p==0x0BA2){ v[0]=0; v[1]=0; v[2]=640; v[3]=480; } else v[0]=(p==0x0D33?2048:16); } return; }
  /* jogo le viewport de volta: devolve o virtual que ele pediu */
  if(p==0x0BA2 /*GL_VIEWPORT*/&&v&&scale_mode()&&cur_fbo==0){
    v[0]=virt_vp[0]; v[1]=virt_vp[1]; v[2]=virt_vp[2]; v[3]=virt_vp[3]; return; }
  typedef void (*Fn)(GLenum,GLint*); ((Fn)grs("glGetIntegerv"))(p,v); }
void glGetProgramInfoLog(GLuint p,GLsizei b,GLsizei*l,char*s){ TRACE("glGetProgramInfoLog"); if(fakegl()){ if(s&&b>0)s[0]=0; if(l)*l=0; return; } typedef void (*Fn)(GLuint,GLsizei,GLsizei*,char*); ((Fn)grs("glGetProgramInfoLog"))(p,b,l,s); }
void glGetProgramiv(GLuint p,GLenum n,GLint*v){ TRACE("glGetProgramiv"); if(fakegl()){ if(v)*v=1; return; } typedef void (*Fn)(GLuint,GLenum,GLint*); ((Fn)grs("glGetProgramiv"))(p,n,v); }
void glGetShaderInfoLog(GLuint p,GLsizei b,GLsizei*l,char*s){ TRACE("glGetShaderInfoLog"); if(fakegl()){ if(s&&b>0)s[0]=0; if(l)*l=0; return; } typedef void (*Fn)(GLuint,GLsizei,GLsizei*,char*); ((Fn)grs("glGetShaderInfoLog"))(p,b,l,s); }
void glGetShaderiv(GLuint p,GLenum n,GLint*v){ TRACE("glGetShaderiv"); if(fakegl()){ if(v)*v=1; return; } typedef void (*Fn)(GLuint,GLenum,GLint*); ((Fn)grs("glGetShaderiv"))(p,n,v); }
const unsigned char *glGetString(GLenum n){ TRACE("glGetString"); if(fakegl()) return (const unsigned char*)(n==0x1F02?"OpenGL ES 2.0 FakeGL":n==0x1F00?"Gaia":n==0x1F01?"FakeGL":""); typedef const unsigned char* (*Fn)(GLenum); return ((Fn)grs("glGetString"))(n); }
GLint glGetUniformLocation(GLuint p,const char*n){ TRACE("glGetUniformLocation"); if(fakegl()) return (GLint)(fake_id++%64); typedef GLint (*Fn)(GLuint,const char*); return ((Fn)grs("glGetUniformLocation"))(p,n); }
VOID1(glLinkProgram,GLuint) VOID2(glPixelStorei,GLenum,GLint)
VOID4(glRenderbufferStorage,GLenum,GLenum,GLsizei,GLsizei)
VOID4(glShaderSource,GLuint,GLsizei,const char*const*,const GLint*)
VOID3(glStencilFunc,GLenum,GLint,unsigned)
VOID4(glStencilOpSeparate,GLenum,GLenum,GLenum,GLenum)
void glTexImage2D(GLenum a,GLint b,GLint c,GLsizei d,GLsizei e,GLint f,GLenum g,GLenum h,const void*i){ TRACE("glTexImage2D"); if(fakegl()) return; typedef void (*Fn)(GLenum,GLint,GLint,GLsizei,GLsizei,GLint,GLenum,GLenum,const void*); ((Fn)grs("glTexImage2D"))(a,b,c,d,e,f,g,h,i); }
void glTexSubImage2D(GLenum a,GLint b,GLint c,GLint d,GLsizei e,GLsizei f,GLenum g,GLenum h,const void*i){ TRACE("glTexSubImage2D"); if(fakegl()) return; typedef void (*Fn)(GLenum,GLint,GLint,GLint,GLsizei,GLsizei,GLenum,GLenum,const void*); ((Fn)grs("glTexSubImage2D"))(a,b,c,d,e,f,g,h,i); }
VOID3(glTexParameteri,GLenum,GLenum,GLint)
VOID2(glUniform1i,GLint,GLint)
VOID3(glUniform2fv,GLint,GLsizei,const GLfloat*) VOID3(glUniform3fv,GLint,GLsizei,const GLfloat*)
VOID3(glUniform4fv,GLint,GLsizei,const GLfloat*)
VOID4(glUniformMatrix3fv,GLint,GLsizei,GLboolean,const GLfloat*)
VOID4(glUniformMatrix4fv,GLint,GLsizei,GLboolean,const GLfloat*)
VOID1(glUseProgram,GLuint) VOID1(glValidateProgram,GLuint)
void glVertexAttribPointer(GLuint a,GLint b,GLenum c,GLboolean d,GLsizei e,const void*f){ TRACE("glVertexAttribPointer"); if(fakegl()) return; typedef void (*Fn)(GLuint,GLint,GLenum,GLboolean,GLsizei,const void*); ((Fn)grs("glVertexAttribPointer"))(a,b,c,d,e,f); }
