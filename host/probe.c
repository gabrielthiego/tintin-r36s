/* Tintin R36S contido: dlopen + JNI falso + EGL pbuffer/surfaceless + 60 quadros.
   Modos: 0=so dlopen/simbolos 1=+JNI_OnLoad 2=+Game.nativeInit
          3=+Renderer.nativeInit/Resize/Render x60/Destroy (padrao)
   Sem instalar no menu, sem mexer sistema. Dados: ./sdcard e ./data (shim remapeia). */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dlfcn.h>
#include <stdint.h>
#include <unistd.h>
#include <sys/stat.h>
#include <signal.h>
#include <ucontext.h>
#include <fcntl.h>
#include <signal.h>
#include <ucontext.h>
#include <execinfo.h>
#include <EGL/egl.h>
#include <GLES2/gl2.h>

void *__dso_handle = &__dso_handle;

static void step(const char *s){ printf("\n=== %s ===\n",s); fflush(stdout); }
/* ---------- objetos JNI falsos ---------- */
typedef struct { uint32_t magic; char name[256]; } FakeObj;
#define MAGIC 0x4a4e4901u
static FakeObj *mk(const char *kind,const char *name){
  FakeObj *o=calloc(1,sizeof *o); o->magic=MAGIC;
  snprintf(o->name,sizeof o->name,"%s:%s",kind,name?name:"?"); return o;
}
static const char *nm(void *p){
  FakeObj *o=p; if(o && o->magic==MAGIC) return o->name; return "(null/estranho)";
}
/* string falsa guarda texto depois de "str:" */
static void *mkstr(const char *s){ return mk("str",s?s:""); }
static const char *strval(void *p){ const char *n=nm(p); return strncmp(n,"str:",4)?"":n+4; }

static void *env_table[256];
static void *vm_table[16];
static void *env_ptr = env_table;   /* JNIEnv* aponta p/ tabela */
static void *vm_ptr  = vm_table;

static long generic(void){ return 0; }
static int  j_GetVersion(void){ printf("[jni] GetVersion\n"); return 0x00010006; }
static void *j_FindClass(void *e,const char *n){ printf("[jni] FindClass %s\n",n); fflush(stdout); return mk("class",n); }
static void *j_GetObjectClass(void *e,void *o){ printf("[jni] GetObjectClass %s\n",nm(o)); return mk("class","java/lang/Object"); }
static void *j_GetMethodID(void *e,void *c,const char *n,const char *sig){
  printf("[jni] GetMethodID %s %s %s\n",nm(c),n,sig); fflush(stdout);
  char b[256]; snprintf(b,sizeof b,"%s %s",n,sig); return mk("method",b);
}
static void *j_GetFieldID(void *e,void *c,const char *n,const char *sig){
  printf("[jni] GetFieldID %s %s %s\n",nm(c),n,sig); fflush(stdout);
  char b[256]; snprintf(b,sizeof b,"%s %s",n,sig); return mk("field",b);
}
static void *j_NewStringUTF(void *e,const char *s){ printf("[jni] NewStringUTF \"%s\"\n",s?s:"(null)"); fflush(stdout); return mkstr(s); }
static const char *j_GetStringUTFChars(void *e,void *s,void *isCopy){
  printf("[jni] GetStringUTFChars \"%s\"\n",strval(s)); fflush(stdout);
  if(isCopy) *(uint8_t*)isCopy=0; return strval(s);
}
static int j_GetStringUTFLength(void *e,void *s){ return strlen(strval(s)); }
static int j_GetStringLength(void *e,void *s){ return strlen(strval(s)); }
static void *j_NewGlobalRef(void *e,void *o){ return o?o:mk("obj","global"); }
static void *j_AllocObject(void *e,void *c){ printf("[jni] AllocObject %s\n",nm(c)); return mk("obj",nm(c)); }
static void *j_NewObject(void *e,void *c,void *m,...){ printf("[jni] NewObject %s %s\n",nm(c),nm(m)); fflush(stdout); return mk("obj",nm(c)); }
static int j_RegisterNatives(void *e,void *c,void *methods,int n){
  printf("[jni] RegisterNatives %s n=%d\n",nm(c),n); fflush(stdout); return 0;
}
static int j_GetJavaVM(void *e,void **vm){ *vm=&vm_ptr; printf("[jni] GetJavaVM\n"); return 0; }
static int j_ExceptionCheck(void){ return 0; }
static void *j_ExceptionOccurred(void){ return NULL; }
static int j_PushLocalFrame(void *e,int n){ return 0; }
static void *j_PopLocalFrame(void *e,void *r){ return r; }
static int j_GetArrayLength(void *e,void *a){ printf("[jni] GetArrayLength %s\n",nm(a)); return 0; }
static void *j_NewArray(void *e,int len){ printf("[jni] NewArray len=%d\n",len); return mk("array",""); }
static void *j_GetArrayElements(void *e,void *a,void *isCopy){
  printf("[jni] GetArrayElements %s\n",nm(a)); if(isCopy)*(uint8_t*)isCopy=0;
  return calloc(1024,1);
}
static void j_ReleaseArrayElements(void *e,void *a,void *elems,int mode){ /* nao libera: pode ser reusado */ }
static void j_GetArrayRegion(void *e,void *a,int start,int len,void *buf){ if(buf&&len>0) memset(buf,0,len); }
static void j_SetArrayRegion(void *e,void *a,int start,int len,void *buf){ }
static void *j_GetObjectArrayElement(void *e,void *a,int i){ return mk("obj","elem"); }

/* Call*Method: loga nome e devolve valor plausivel pelo nome/assinatura */
static long call_common(const char *what,void *obj,void *mid){
  const char *m=nm(mid);
  printf("[jni] %s %s -> %s\n",what,nm(obj),m); fflush(stdout);
  if(strstr(m,"anguage")||strstr(m,"ocale")) return strstr(m,"Ljava")?(long)mkstr("en"):0;
  if(strstr(m,"ath")||strstr(m,"irectory")||strstr(m,"older")) return (long)mkstr("./sdcard/gameloft/games/GloftTTSS");
  if(strstr(m,"idth")) return 1280;
  if(strstr(m,"eight")) return 720;
  if(strstr(m,"ersion")) return 1;
  return 0;
}
static long j_CallObjectMethod(void *e,void *o,void *m,...){ return call_common("CallObjectMethod",o,m); }
static long j_CallIntMethod(void *e,void *o,void *m,...){ return call_common("CallIntMethod",o,m); }
static long j_CallBooleanMethod(void *e,void *o,void *m,...){ return call_common("CallBooleanMethod",o,m); }
static long j_CallLongMethod(void *e,void *o,void *m,...){ return call_common("CallLongMethod",o,m); }
static float j_CallFloatMethod(void *e,void *o,void *m,...){ call_common("CallFloatMethod",o,m); return 0.0f; }
static double j_CallDoubleMethod(void *e,void *o,void *m,...){ call_common("CallDoubleMethod",o,m); return 0.0; }
static void j_CallVoidMethod(void *e,void *o,void *m,...){ call_common("CallVoidMethod",o,m); }
static long j_GetObjectField(void *e,void *o,void *f){
  printf("[jni] GetObjectField %s %s\n",nm(o),nm(f)); fflush(stdout);
  if(strstr(nm(f),"Ljava/lang/String;")) return (long)mkstr("");
  return (long)mk("obj",nm(f));
}
static long j_GetIntField(void *e,void *o,void *f){ printf("[jni] GetIntField %s %s\n",nm(o),nm(f)); fflush(stdout); return 0; }
static void j_SetField(void *e,void *o,void *f,...){ printf("[jni] SetField %s %s\n",nm(o),nm(f)); fflush(stdout); }

static int vm_GetEnv(void *vm,void **env,int ver){ *env=&env_ptr; printf("[jni] JavaVM GetEnv ver=%x\n",ver); fflush(stdout); return 0; }
static int vm_Attach(void *vm,void **env,void *args){ *env=&env_ptr; printf("[jni] JavaVM AttachCurrentThread\n"); fflush(stdout); return 0; }
static int vm_Detach(void *vm){ printf("[jni] JavaVM DetachCurrentThread\n"); return 0; }

static void jni_init(void){
  for(int i=0;i<256;i++) env_table[i]=(void*)generic;
  for(int i=0;i<16;i++) vm_table[i]=(void*)generic;
  env_table[4]=(void*)j_GetVersion;
  env_table[6]=(void*)j_FindClass;
  env_table[15]=(void*)j_ExceptionOccurred;
  env_table[19]=(void*)j_PushLocalFrame;
  env_table[20]=(void*)j_PopLocalFrame;
  env_table[21]=(void*)j_NewGlobalRef;
  env_table[25]=(void*)j_NewGlobalRef; /* NewLocalRef */
  env_table[27]=(void*)j_AllocObject;
  env_table[28]=env_table[29]=env_table[30]=(void*)j_NewObject;
  env_table[31]=(void*)j_GetObjectClass;
  env_table[33]=(void*)j_GetMethodID;
  /* Call*Method base 34, passo 3: Obj,Bool,Byte,Char,Short,Int,Long,Float,Double,Void */
  for(int k=0;k<10;k++){
    void *f=(void*)j_CallIntMethod;
    if(k==0) f=(void*)j_CallObjectMethod;
    if(k==1) f=(void*)j_CallBooleanMethod;
    if(k==5) f=(void*)j_CallIntMethod;
    if(k==6) f=(void*)j_CallLongMethod;
    if(k==7) f=(void*)j_CallFloatMethod;
    if(k==8) f=(void*)j_CallDoubleMethod;
    if(k==9) f=(void*)j_CallVoidMethod;
    for(int v=0;v<3;v++){
      env_table[34+3*k+v]=f;          /* CallXMethod */
      env_table[64+3*k+v]=f;          /* CallNonvirtualXMethod (args deslocados, so log) */
      env_table[114+3*k+v]=f;         /* CallStaticXMethod */
    }
  }
  env_table[94]=(void*)j_GetFieldID;
  env_table[95]=(void*)j_GetObjectField;
  for(int i=96;i<=103;i++) env_table[i]=(void*)j_GetIntField;
  for(int i=104;i<=112;i++) env_table[i]=(void*)j_SetField;
  env_table[113]=(void*)j_GetMethodID;   /* GetStaticMethodID */
  env_table[144]=(void*)j_GetFieldID;    /* GetStaticFieldID */
  env_table[145]=(void*)j_GetObjectField;
  for(int i=146;i<=153;i++) env_table[i]=(void*)j_GetIntField;
  for(int i=154;i<=162;i++) env_table[i]=(void*)j_SetField;
  env_table[163]=(void*)j_NewStringUTF;  /* NewString (aprox) */
  env_table[164]=(void*)j_GetStringLength;
  env_table[167]=(void*)j_NewStringUTF;
  env_table[168]=(void*)j_GetStringUTFLength;
  env_table[169]=(void*)j_GetStringUTFChars;
  env_table[171]=(void*)j_GetArrayLength;
  env_table[172]=(void*)j_NewArray;      /* NewObjectArray (len e 2o arg) */
  env_table[173]=(void*)j_GetObjectArrayElement;
  for(int i=175;i<=182;i++) env_table[i]=(void*)j_NewArray;
  for(int i=183;i<=190;i++) env_table[i]=(void*)j_GetArrayElements;
  for(int i=191;i<=198;i++) env_table[i]=(void*)j_ReleaseArrayElements;
  for(int i=199;i<=206;i++) env_table[i]=(void*)j_GetArrayRegion;
  for(int i=207;i<=214;i++) env_table[i]=(void*)j_SetArrayRegion;
  env_table[215]=(void*)j_RegisterNatives;
  env_table[219]=(void*)j_GetJavaVM;
  env_table[222]=(void*)j_GetArrayElements; /* GetPrimitiveArrayCritical */
  env_table[228]=(void*)j_ExceptionCheck;
  vm_table[4]=(void*)vm_Attach;
  vm_table[5]=(void*)vm_Detach;
  vm_table[6]=(void*)vm_GetEnv;
  vm_table[7]=(void*)vm_Attach;
}

/* ---------- EGL pbuffer/surfaceless ---------- */
static EGLDisplay dpy=EGL_NO_DISPLAY; static EGLContext ctx=EGL_NO_CONTEXT; static EGLSurface surf=EGL_NO_SURFACE;
static int egl_init(void){
  if(!getenv("TINTIN_EGL")){ printf("EGL pulado (sem TINTIN_EGL; Mali/GBM trava com ES rodando, probe em D state)\n"); fflush(stdout); return 0; }
  typedef EGLDisplay (*PFNGETPLATFORM)(EGLenum,void*,const EGLint*);
  PFNGETPLATFORM getPlatform=(PFNGETPLATFORM)eglGetProcAddress("eglGetPlatformDisplayEXT");
  const char *ext=eglQueryString(EGL_NO_DISPLAY,EGL_EXTENSIONS);
  printf("EGL client extensions: %s\n",ext?ext:"(null)");
  if(getPlatform && ((ext && strstr(ext,"EGL_MESA_platform_surfaceless")) || (getenv("TINTIN_EGL") && !strcmp(getenv("TINTIN_EGL"),"mesa")))){
    dpy=getPlatform(0x31DD /*EGL_PLATFORM_SURFACELESS_MESA*/,NULL,NULL);
    printf("eglGetPlatformDisplayEXT(surfaceless)=%p err=0x%x\n",(void*)dpy,eglGetError());
  }
  /* GBM com o EmulationStation dono da tela trava em estado D no Mali
     (probe9/probe3, 2026-12-29): so com TINTIN_EGL=gbm, ex. menu parado. */
  if(dpy==EGL_NO_DISPLAY && getPlatform && getenv("TINTIN_EGL") && !strcmp(getenv("TINTIN_EGL"),"gbm")){
    /* Mali/GBM: /dev/dri/renderD128 ou card0 via libgbm */
    void *gbm_lib=dlopen("libgbm.so.1",RTLD_NOW);
    typedef void *(*GbmCreate)(int);
    GbmCreate gbm_create=gbm_lib?(GbmCreate)dlsym(gbm_lib,"gbm_create_device"):NULL;
    const char *devs[]={"/dev/dri/renderD128","/dev/dri/card0",0};
    for(int i=0;devs[i] && dpy==EGL_NO_DISPLAY;i++){
      int fd=open(devs[i],O_RDWR);
      printf("open %s -> %d\n",devs[i],fd);
      if(fd<0||!gbm_create) continue;
      void *gbm=gbm_create(fd);
      printf("gbm_create_device=%p\n",gbm);
      if(gbm){ dpy=getPlatform(0x31D7 /*EGL_PLATFORM_GBM_KHR*/,gbm,NULL);
        printf("eglGetPlatformDisplayEXT(GBM)=%p err=0x%x\n",(void*)dpy,eglGetError()); }
    }
  }
  if(dpy==EGL_NO_DISPLAY){ dpy=eglGetDisplay(EGL_DEFAULT_DISPLAY); printf("eglGetDisplay=%p err=0x%x\n",(void*)dpy,eglGetError()); }
  if(dpy==EGL_NO_DISPLAY) return 0;
  EGLint major,minor;
  if(!eglInitialize(dpy,&major,&minor)){ printf("eglInitialize FALHOU err=0x%x\n",eglGetError()); return 0; }
  printf("EGL %d.%d vendor=%s version=%s\n",major,minor,eglQueryString(dpy,EGL_VENDOR),eglQueryString(dpy,EGL_VERSION));
  eglBindAPI(EGL_OPENGL_ES_API);
  EGLint cfgAttrs[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES2_BIT,
    EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_DEPTH_SIZE,16,EGL_NONE};
  EGLConfig cfg; EGLint n=0;
  if(!eglChooseConfig(dpy,cfgAttrs,&cfg,1,&n)||n<1){
    printf("eglChooseConfig(pbuffer) FALHOU n=%d err=0x%x; tentando sem surface\n",n,eglGetError());
    EGLint a2[]={EGL_SURFACE_TYPE,0,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES2_BIT,EGL_NONE};
    if(!eglChooseConfig(dpy,a2,&cfg,1,&n)||n<1){ printf("eglChooseConfig(sem surface) FALHOU err=0x%x\n",eglGetError()); return 0; }
  }
  EGLint pbAttrs[]={EGL_WIDTH,1280,EGL_HEIGHT,720,EGL_NONE};
  surf=eglCreatePbufferSurface(dpy,cfg,pbAttrs);
  printf("eglCreatePbufferSurface 1280x720=%p err=0x%x\n",(void*)surf,eglGetError());
  EGLint ctxAttrs[]={EGL_CONTEXT_CLIENT_VERSION,2,EGL_NONE};
  ctx=eglCreateContext(dpy,cfg,EGL_NO_CONTEXT,ctxAttrs);
  printf("eglCreateContext GLES2=%p err=0x%x\n",(void*)ctx,eglGetError());
  if(ctx==EGL_NO_CONTEXT) return 0;
  if(!eglMakeCurrent(dpy,surf,surf,ctx)){ printf("eglMakeCurrent FALHOU err=0x%x\n",eglGetError()); return 0; }
  printf("GL_VENDOR=%s\nGL_RENDERER=%s\nGL_VERSION=%s\n",
    glGetString(GL_VENDOR),glGetString(GL_RENDERER),glGetString(GL_VERSION));
  fflush(stdout);
  return 1;
}



/* ---------- SDL2 KMSDRM (rota pixel real, sem EGL/GBM direto) ----------
   TINTIN_SDL=1: dlopen libSDL2 armhf, SDL_VIDEODRIVER=kmsdrm (padrao),
   janela GLES2 640x480 fullscreen; contexto criado pelo SDL/Mali igual
   aos ports que rodam. Nao repete eglGetPlatformDisplay(GBM), que travou
   em D state mesmo com menu parado (2026-12-29). */
static void *sdl_win=NULL; static void *sdl_ctx=NULL;
static void (*sdl_swap)(void*)=NULL;
static int FB_W=1280, FB_H=720;
static int sdl_init(void){
  if(!getenv("TINTIN_SDL")) return 0;
  if(!getenv("SDL_VIDEODRIVER")) setenv("SDL_VIDEODRIVER","kmsdrm",1);
  const char *names[]={"libSDL2-2.0.so.0","libSDL2.so","/usr/lib/arm-linux-gnueabihf/libSDL2-2.0.so.0",0};
  void *lib=NULL;
  for(int i=0;names[i]&&!lib;i++){ lib=dlopen(names[i],RTLD_NOW|RTLD_GLOBAL);
    printf("dlopen %s -> %p err=%s\n",names[i],lib,lib?"":dlerror()); }
  if(!lib) return 0;
  typedef int (*InitFn)(unsigned); typedef const char*(*ErrFn)(void);
  typedef int (*AttrFn)(int,int); typedef void*(*WinFn)(const char*,int,int,int,int,unsigned);
  typedef void*(*CtxFn)(void*); typedef int (*MakeFn)(void*,void*);
  InitFn SDL_Init=(InitFn)dlsym(lib,"SDL_Init");
  ErrFn SDL_GetError=(ErrFn)dlsym(lib,"SDL_GetError");
  AttrFn SDL_GL_SetAttribute=(AttrFn)dlsym(lib,"SDL_GL_SetAttribute");
  WinFn SDL_CreateWindow=(WinFn)dlsym(lib,"SDL_CreateWindow");
  CtxFn SDL_GL_CreateContext=(CtxFn)dlsym(lib,"SDL_GL_CreateContext");
  MakeFn SDL_GL_MakeCurrent=(MakeFn)dlsym(lib,"SDL_GL_MakeCurrent");
  sdl_swap=(void(*)(void*))dlsym(lib,"SDL_GL_SwapWindow");
  if(!SDL_Init||!SDL_CreateWindow||!SDL_GL_CreateContext){ printf("SDL simbolos faltando\n"); return 0; }
  if(SDL_Init(0x20 /*SDL_INIT_VIDEO*/)!=0){ printf("SDL_Init FALHOU: %s\n",SDL_GetError?SDL_GetError():"?"); return 0; }
  /* SDL_GLattr (SDL_video.h aparelho, contagem do enum): RED=0 GREEN=1
     BLUE=2 ALPHA=3 DEPTH=6 MAJOR=17 MINOR=18 PROFILE_MASK=21 (ES=4).
     O codigo antigo punha MAJOR=4 e a janela kmsdrm falhava GBM/EGL;
     bissecao sdldl 2026-12-30: sem atributos funciona, com major=4 nao. */
  if(SDL_GL_SetAttribute){ SDL_GL_SetAttribute(21,4); SDL_GL_SetAttribute(17,2);
    SDL_GL_SetAttribute(18,0); SDL_GL_SetAttribute(6,16);
    SDL_GL_SetAttribute(0,8); SDL_GL_SetAttribute(1,8);
    SDL_GL_SetAttribute(2,8); SDL_GL_SetAttribute(3,8); }
  FB_W=640; FB_H=480;
  sdl_win=SDL_CreateWindow("Tintin",0,0,FB_W,FB_H,0x2|0x1 /*OPENGL|FULLSCREEN*/);
  printf("SDL_CreateWindow kmsdrm %dx%d -> %p err=%s\n",FB_W,FB_H,sdl_win,
    (!sdl_win&&SDL_GetError)?SDL_GetError():"");
  if(!sdl_win) return 0;
  sdl_ctx=SDL_GL_CreateContext(sdl_win);
  printf("SDL_GL_CreateContext -> %p err=%s\n",sdl_ctx,(!sdl_ctx&&SDL_GetError)?SDL_GetError():"");
  if(!sdl_ctx) return 0;
  if(SDL_GL_MakeCurrent) SDL_GL_MakeCurrent(sdl_win,sdl_ctx);
  printf("GL_VENDOR=%s\nGL_RENDERER=%s\nGL_VERSION=%s\n",
    glGetString(GL_VENDOR),glGetString(GL_RENDERER),glGetString(GL_VERSION));
  fflush(stdout);
  return 1;
}

/* SWP depreciado: kernel do aparelho da SIGILL (boost spinlock do jogo).
   Emula swp/swpb no handler e avanca o PC. */
static long swp_count=0;
static void sigill_handler(int sig,siginfo_t *si,void *ucv){
  ucontext_t *uc=ucv;
  unsigned int pc=uc->uc_mcontext.arm_pc;
  unsigned int insn=*(unsigned int*)pc;
  if(sig==SIGILL && (insn&0x0fb00ff0u)==0x01000090u){ /* swp/swpb */
    if(++swp_count<=3){ char b[96]; int n=snprintf(b,sizeof b,"[probe] SWP emulado #%ld pc=%08x\n",swp_count,pc); write(2,b,n); }
    unsigned int *regs=&uc->uc_mcontext.arm_r0;
    int rn=(insn>>16)&15, rd=(insn>>12)&15, rm=insn&15;
    unsigned int addr=(rn==15?pc+8:regs[rn]);
    unsigned int val=(rm==15?pc+8:regs[rm]);
    if(insn&0x00400000u){ unsigned char old=*(unsigned char*)addr;
      *(unsigned char*)addr=(unsigned char)val; regs[rd]=old;
    }else{ unsigned int old=*(unsigned int*)addr;
      *(unsigned int*)addr=val; regs[rd]=old; }
    uc->uc_mcontext.arm_pc=pc+4;
    return;
  }
  char b[320]; int n=snprintf(b,sizeof b,"[probe] sinal %d nao-swp swp_count=%ld pc=%08x insn=%08x lr=%08x sp=%08x r0=%08x r1=%08x r2=%08x r3=%08x ip=%08x si_code=%d si_pid=%d si_addr=%p\n",sig,swp_count,pc,insn,uc->uc_mcontext.arm_lr,uc->uc_mcontext.arm_sp,uc->uc_mcontext.arm_r0,uc->uc_mcontext.arm_r1,uc->uc_mcontext.arm_r2,uc->uc_mcontext.arm_r3,uc->uc_mcontext.arm_ip,si?si->si_code:0,si?(int)si->si_pid:0,si?si->si_addr:0);
  write(2,b,n);
  { void *bt[32]; int nb=backtrace(bt,32); backtrace_symbols_fd(bt,nb,2); }
  { int fd=open("/proc/self/maps",O_RDONLY); char mb[4096]; ssize_t r;
    if(fd>=0){ while((r=read(fd,mb,sizeof mb))>0) write(2,mb,r); close(fd); } }
  _exit(132);
}
static void sigill_init(void){
  struct sigaction sa,old; memset(&sa,0,sizeof sa);
  sa.sa_sigaction=sigill_handler; sa.sa_flags=SA_SIGINFO;
  sigaction(SIGILL,&sa,&old);
  sigaction(SIGABRT,&sa,NULL); sigaction(SIGSEGV,&sa,NULL);
  sigaction(SIGBUS,&sa,NULL); sigaction(SIGFPE,&sa,NULL);
  printf("[probe] handler SIGILL instalado (antigo=%p)\n",(void*)old.sa_sigaction); fflush(stdout);
}

int main(int argc,char **argv){
  int mode=argc>1?atoi(argv[1]):3;
  const char *dir=argc>2?argv[2]:".";
  printf("probe mode=%d dir=%s pid=%d\n",mode,dir,getpid()); fflush(stdout);
  sigill_init();
  if(chdir(dir)!=0) perror("chdir");
  /* pastas que o shim expoe como /sdcard/... e /data/data/<pkg>/... */
  mkdir("sdcard",0777); mkdir("sdcard/gameloft",0777); mkdir("sdcard/gameloft/games",0777);
  mkdir("sdcard/gameloft/games/GloftTTSS",0777); mkdir("data",0777);

  jni_init();
  /* SDL antes das libs do jogo: com shims Bionic globais ja carregados,
     SDL_CreateWindow(kmsdrm) falhava "Can't window GBM/EGL surfaces"
     (2026-12-30); standalone o mesmo SDL/janela/contexto funciona.
     Host de port cria janela/contexto primeiro, depois carrega o jogo. */
  int haveGL_early=-1;
  if(mode>=3 && getenv("TINTIN_SDL")){ step("SDL cedo (antes das libs do jogo)");
    haveGL_early=sdl_init(); printf("haveGL_early=%d\n",haveGL_early); fflush(stdout); }
  const char *libs[]={"./libnativeinterface.so","./libStormGLOFT.so","./libtintin.so"};
  void *handles[3]={0,0,0};
  for(int i=0;i<3;i++){
    step(libs[i]);
    dlerror();
    /* DEEPBIND: simbolos sem versao do jogo (pthread_mutex/cond Bionic 4B,
       stdio __sF, setjmp) tem que ligar nos shims, nao na glibc ja carregada
       pelo probe -- senao glibc escreve 24/48B em objeto Bionic de 4B e
       corrompe o heap (malloc assertion no dlopen do libtintin). */
#ifndef RTLD_DEEPBIND
#define RTLD_DEEPBIND 0x8
#endif
    handles[i]=dlopen(libs[i],RTLD_NOW|RTLD_GLOBAL|RTLD_DEEPBIND);
    printf("dlopen %s -> %p err=%s\n",libs[i],handles[i],dlerror());
    fflush(stdout);
    if(!handles[i] && i==2) return 2;
  }
  void *h=handles[2];
  const char *syms[]={"JNI_OnLoad","JNI_OnUnload",
    "Java_com_gameloft_android_GAND_GloftTTSS_Game_nativeInit",
    "Java_com_gameloft_android_GAND_GloftTTSS_GameRenderer_nativeInit",
    "Java_com_gameloft_android_GAND_GloftTTSS_GameRenderer_nativeResize",
    "Java_com_gameloft_android_GAND_GloftTTSS_GameRenderer_nativeRender",
    "Java_com_gameloft_android_GAND_GloftTTSS_GameRenderer_nativeDestroy",
    "Java_com_gameloft_android_GAND_GloftTTSS_GameGLSurfaceView_nativeOnTouch",
    "Java_com_gameloft_android_GAND_GloftTTSS_Game_nativeOnKeyDown",0};
  step("simbolos libtintin");
  for(int i=0;syms[i];i++) printf("%s=%p\n",syms[i],dlsym(h,syms[i]));
  fflush(stdout);
  if(mode<1){ printf("FIM mode0\n"); return 0; }

  typedef int (*OnLoadFn)(void*,void*);
  OnLoadFn onload=(OnLoadFn)dlsym(h,"JNI_OnLoad");
  if(onload){ step("JNI_OnLoad(JavaVM falso)"); int v=onload(&vm_ptr,NULL);
    printf("JNI_OnLoad retornou 0x%x\n",v); fflush(stdout); }
  /* Storm tambem tem JNI_OnLoad */
  if(handles[1]){ OnLoadFn o2=(OnLoadFn)dlsym(handles[1],"JNI_OnLoad");
    if(o2){ step("libStormGLOFT JNI_OnLoad"); printf("retornou 0x%x\n",o2(&vm_ptr,NULL)); fflush(stdout);} }
  if(mode<2){ printf("FIM mode1\n"); return 0; }

  typedef void (*VoidFn)(void*,void*);
  VoidFn gameInit=(VoidFn)dlsym(h,"Java_com_gameloft_android_GAND_GloftTTSS_Game_nativeInit");
  if(gameInit){ step("Game.nativeInit(env,thiz)"); gameInit(&env_ptr,mk("obj","Game")); printf("Game.nativeInit voltou\n"); fflush(stdout); }
  if(mode<3){ printf("FIM mode2\n"); return 0; }

  step("SDL/EGL");
  int haveGL=(haveGL_early>=0)?haveGL_early:sdl_init();
  if(!haveGL && !getenv("TINTIN_SDL")) haveGL=egl_init();
  printf("haveGL=%d\n",haveGL); fflush(stdout);

  typedef void (*RendererInitFn)(void*,void*,int,int,int,void*);
  typedef void (*ResizeFn)(void*,void*,int,int);
  RendererInitFn rInit=(RendererInitFn)dlsym(h,"Java_com_gameloft_android_GAND_GloftTTSS_GameRenderer_nativeInit");
  ResizeFn rResize=(ResizeFn)dlsym(h,"Java_com_gameloft_android_GAND_GloftTTSS_GameRenderer_nativeResize");
  VoidFn rRender=(VoidFn)dlsym(h,"Java_com_gameloft_android_GAND_GloftTTSS_GameRenderer_nativeRender");
  VoidFn rDestroy=(VoidFn)dlsym(h,"Java_com_gameloft_android_GAND_GloftTTSS_GameRenderer_nativeDestroy");
  void *thiz=mk("obj","GameRenderer");
  if(rInit){ step("GameRenderer.nativeInit(env,thiz,1,1280,720,\"1.0.5\")");
    rInit(&env_ptr,thiz,1,1280,720,mkstr("1.0.5")); printf("nativeInit voltou glErr=0x%x\n",haveGL?glGetError():0); fflush(stdout); }
  if(rResize){ step("nativeResize(1280,720)"); rResize(&env_ptr,thiz,1280,720); printf("nativeResize voltou glErr=0x%x\n",haveGL?glGetError():0); fflush(stdout); }
  if(rRender){
    sigill_init(); /* SDL/jogo podem ter trocado handlers */
    int frames=getenv("TINTIN_FRAMES")?atoi(getenv("TINTIN_FRAMES")):60;
    if(frames<1) frames=60;
    printf("=== nativeRender x%d ===\n",frames); fflush(stdout);
    for(int i=0;i<frames;i++){
      rRender(&env_ptr,thiz);
      /* captura ANTES do swap no ultimo quadro: depois do swap o
         backbuffer e indefinido (a prova de 2026-12-30 saiu por sorte) */
      if(haveGL && i==frames-1 && (surf!=EGL_NO_SURFACE || sdl_win)){
        const int W=FB_W,H=FB_H;
        unsigned char *img=malloc((size_t)W*H*4);
        glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,img);
        printf("glReadPixels(pre-swap) %dx%d glErr=0x%x\n",W,H,glGetError());
        long nz=0; int mn=255,mx=0; long rows_nz[480]={0};
        for(int y=0;y<H;y++) for(int x=0;x<W;x++){
          unsigned char *p=img+((size_t)y*W+x)*4;
          if(p[0]||p[1]||p[2]){ nz++; if(y<480) rows_nz[y]++; }
          for(int k=0;k<3;k++){ if(p[k]<mn)mn=p[k]; if(p[k]>mx)mx=p[k]; } }
        int y0=-1,y1=-1;
        for(int y=0;y<H&&y<480;y++) if(rows_nz[y]>8){ if(y0<0)y0=y; y1=y; }
        printf("quadro: %ld/%d pixels nao-pretos, min=%d max=%d, linhas com imagem(GL y): %d..%d\n",
          nz,W*H,mn,mx,y0,y1);
        FILE *f=fopen("frame.ppm","wb");
        if(f){ fprintf(f,"P6\n%d %d\n255\n",W,H);
          for(int y=H-1;y>=0;y--) for(int x=0;x<W;x++){
            unsigned char *p=img+((size_t)y*W+x)*4; fwrite(p,1,3,f); }
          fclose(f); printf("frame.ppm gravado (pre-swap)\n"); }
        else perror("frame.ppm");
        fflush(stdout); free(img);
      }
      if(haveGL){ if(sdl_swap&&sdl_win) sdl_swap(sdl_win); else glFinish(); }
      if(i<5||i%10==9||i==frames-1) printf("quadro %d ok glErr=0x%x\n",i+1,haveGL?glGetError():0),fflush(stdout);
      usleep(16000);
    }
    printf("%d quadros desenhados (nativeRender voltou %dx)\n",frames,frames); fflush(stdout);
    if(0 && haveGL && (surf!=EGL_NO_SURFACE || sdl_win)){
      const int W=FB_W,H=FB_H;
      unsigned char *img=malloc((size_t)W*H*4);
      glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,img);
      printf("glReadPixels %dx%d glErr=0x%x\n",W,H,glGetError());
      unsigned char *c=img+((size_t)(H/2)*W+W/2)*4;
      printf("pixel centro %d,%d = %d %d %d %d\n",W/2,H/2,c[0],c[1],c[2],c[3]);
      long nz=0; int mn=255,mx=0;
      for(long i=0;i<(long)W*H;i++){ unsigned char *p=img+i*4;
        if(p[0]||p[1]||p[2]) nz++;
        for(int k=0;k<3;k++){ if(p[k]<mn)mn=p[k]; if(p[k]>mx)mx=p[k]; } }
      printf("quadro: %ld/%d pixels nao-pretos, min=%d max=%d\n",nz,W*H,mn,mx);
      FILE *f=fopen("frame.ppm","wb");
      if(f){ fprintf(f,"P6\n%d %d\n255\n",W,H);
        for(int y=H-1;y>=0;y--) for(int x=0;x<W;x++){
          unsigned char *p=img+((size_t)y*W+x)*4; fwrite(p,1,3,f); }
        fclose(f); printf("frame.ppm gravado\n"); }
      else perror("frame.ppm");
      fflush(stdout); free(img);
    }
  }
  if(rDestroy){ step("nativeDestroy"); rDestroy(&env_ptr,thiz); printf("nativeDestroy voltou\n"); fflush(stdout); }
  printf("FIM mode3 OK\n");
  return 0;
}
