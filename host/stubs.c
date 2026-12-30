/* libc.so falso (Bionic -> glibc armhf) p/ libtintin/libStormGLOFT.
   - simbolos Bionic: __sF, _ctype_, _tolower_tab_, _toupper_tab_, __errno,
     __assert2, cacheflush, strlcpy/strlcat
   - stdio: mapeia &__sF[i] (stdin/out/err do Bionic) p/ FILE* real
   - caminhos: /sdcard/... -> ./sdcard/... ; /data/data/<pkg>/... -> ./data/...
   - pthread_mutex/cond: Bionic=4 bytes, glibc=24/48 -> objeto real via mapa
   - stat/readdir: loga e aproxima (layout Bionic != glibc)
   Compilado como shims/libc.so com version-script LIBC (Storm usa @LIBC). */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <dlfcn.h>
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>
#include <dirent.h>
#include <pthread.h>
#include <sys/stat.h>
#include <ctype.h>

static void slog(const char *fmt,...){
  char buf[1024]; va_list a; va_start(a,fmt);
  int n=vsnprintf(buf,sizeof buf,fmt,a); va_end(a);
  if(n>0){ ssize_t r=write(2,buf,n<(int)sizeof buf?n:(int)sizeof buf-1); (void)r; }
}
static void *real_sym(const char *name){
  void *p=dlsym(RTLD_NEXT,name);
  if(!p) slog("[shim-c] real_sym %s FALHOU %s\n",name,dlerror());
  return p;
}

/* ---------- Bionic: errno / assert / cache / strl ---------- */
extern int *__errno_location(void);
int *__errno(void){ return __errno_location(); }
void __assert2(const char *file,int line,const char *func,const char *expr){
  slog("[shim-c] __assert2 %s:%d %s: %s (nao aborta)\n",file,line,func,expr);
}
int cacheflush(long addr,long size,int flags){
  __builtin___clear_cache((char*)addr,(char*)(addr+size)); return 0;
}
size_t strlcpy(char *dst,const char *src,size_t size){
  size_t n=strlen(src);
  if(size){ size_t c=n<size-1?n:size-1; memcpy(dst,src,c); dst[c]=0; }
  return n;
}
size_t strlcat(char *dst,const char *src,size_t size){
  size_t d=strnlen(dst,size), n=strlen(src);
  if(d<size){ size_t c=n<size-d-1?n:size-d-1; memcpy(dst+d,src,c); dst[d+c]=0; }
  return d+n;
}

/* ---------- Bionic: ctype ---------- */
#define _U 0x01
#define _L 0x02
#define _N 0x04
#define _S 0x08
#define _P 0x10
#define _C 0x20
#define _X 0x40
#define _B 0x80
/* Bionic exporta PONTEIRO: _ctype_ -> tabela, macro (_ctype_+1)[c];
   _tolower_tab_ -> tabela, macro _tolower_tab_[c]. (Array aqui fez o
   isspace interno do libtintin ler flags como ponteiro: 0x20202000.) */
static unsigned char ctype_table[258];
const unsigned char *_ctype_ = ctype_table;
static short tolower_table[512], toupper_table[512];
const short *_tolower_tab_ = tolower_table+128;
const short *_toupper_tab_ = toupper_table+128;
__attribute__((constructor)) static void ctype_init(void){
  for(int i=0;i<256;i++){
    unsigned char f=0;
    if(i>='A'&&i<='Z') f|=_U;
    if(i>='a'&&i<='z') f|=_L;
    if(i>='0'&&i<='9') f|=_N;
    if(i==' '||i=='\t'||i=='\n'||i=='\v'||i=='\f'||i=='\r') f|=_S;
    if(i==' ') f|=_B;
    if(i<32||i==127) f|=_C;
    if((i>='0'&&i<='9')||(i>='a'&&i<='f')||(i>='A'&&i<='F')) f|=_X;
    if(i>32&&i<127&&!(f&(_U|_L|_N))) f|=_P;
    ctype_table[1+i]=f;
  }
  /* manual: tolower/toupper podem ser forward ainda nao inicializado */
  for(int i=-128;i<384;i++){
    int lo=i, up=i;
    if(i>='A'&&i<='Z') lo=i+32;
    if(i>='a'&&i<='z') up=i-32;
    tolower_table[128+i]=(short)lo;
    toupper_table[128+i]=(short)up;
  }
}

/* ---------- Bionic: __sF + stdio ---------- */
#undef getc
#undef putc
#undef feof
#undef ferror
#undef clearerr
struct fake_file { char pad[256]; };
struct fake_file __sF[3];
static FILE *map_file(FILE *f){
  char *p=(char*)f, *base=(char*)__sF;
  if(p>=base && p<base+3*256){
    long off=p-base; int idx=off<60?0:(off<140?1:2); /* stride Bionic ~84-104 */
    return idx==0?stdin:(idx==1?stdout:stderr);
  }
  return f;
}
#define REAL(name) ((__typeof__(&name))real_sym(#name))
int fprintf(FILE *f,const char *fmt,...){
  va_list a; va_start(a,fmt);
  int r=vfprintf(map_file(f),fmt,a); va_end(a); return r;
}
int vfprintf(FILE *f,const char *fmt,va_list a){
  typedef int (*Fn)(FILE*,const char*,va_list);
  return ((Fn)real_sym("vfprintf"))(map_file(f),fmt,a);
}
int fputs(const char *s,FILE *f){ return REAL(fputs)(s,map_file(f)); }
int fputc(int c,FILE *f){ return REAL(fputc)(c,map_file(f)); }
int putc(int c,FILE *f){ return REAL(fputc)(c,map_file(f)); }
int getc(FILE *f){ return REAL(getc)(map_file(f)); }
size_t fread(void *ptr,size_t sz,size_t n,FILE *f){ return REAL(fread)(ptr,sz,n,map_file(f)); }
size_t fwrite(const void *ptr,size_t sz,size_t n,FILE *f){ return REAL(fwrite)(ptr,sz,n,map_file(f)); }
char *fgets(char *s,int n,FILE *f){ return REAL(fgets)(s,n,map_file(f)); }
int fscanf(FILE *f,const char *fmt,...){
  va_list a; va_start(a,fmt);
  typedef int (*Fn)(FILE*,const char*,va_list);
  int r=((Fn)real_sym("vfscanf"))(map_file(f),fmt,a); va_end(a); return r;
}
int fclose(FILE *f){ if(map_file(f)!=f) return 0; return REAL(fclose)(f); }
int fflush(FILE *f){ return REAL(fflush)(f?map_file(f):NULL); }
int fseek(FILE *f,long off,int whence){ return REAL(fseek)(map_file(f),off,whence); }
long ftell(FILE *f){ return REAL(ftell)(map_file(f)); }
int feof(FILE *f){ return REAL(feof)(map_file(f)); }
int ferror(FILE *f){ return REAL(ferror)(map_file(f)); }
void clearerr(FILE *f){ REAL(clearerr)(map_file(f)); }
int fgetpos(FILE *f,fpos_t *pos){ return REAL(fgetpos)(map_file(f),pos); }
int fsetpos(FILE *f,const fpos_t *pos){ return REAL(fsetpos)(map_file(f),pos); }
int setvbuf(FILE *f,char *buf,int mode,size_t sz){ return REAL(setvbuf)(map_file(f),buf,mode,sz); }
int ungetc(int c,FILE *f){ return REAL(ungetc)(c,map_file(f)); }
void rewind(FILE *f){ REAL(rewind)(map_file(f)); }

/* ---------- caminhos ---------- */
static char shim_base[512];
__attribute__((constructor)) static void shim_base_init(void){ if(!getcwd(shim_base,sizeof shim_base)) strcpy(shim_base,"."); }
static const char *remap(const char *path,char *buf,size_t bufsz){
  if(!path) return path;
  const char *pkg="/data/data/com.gameloft.android.GAND.GloftTTSS";
  if(!strcmp(path,"/")) snprintf(buf,bufsz,"%s/sdcard/gameloft/games/GloftTTSS",shim_base);
  else if(!strncmp(path,"/sdcard/",8)) snprintf(buf,bufsz,"%s/sdcard/%s",shim_base,path+8);
  else if(!strcmp(path,"/sdcard")) snprintf(buf,bufsz,"%s/sdcard",shim_base);
  else if(!strncmp(path,pkg,strlen(pkg))) snprintf(buf,bufsz,"%s/data%s",shim_base,path+strlen(pkg));
  else if(!strncmp(path,"/data/",6)) snprintf(buf,bufsz,"%s/data-root/%s",shim_base,path+6);
  else return path;
  slog("[shim-c] caminho %s -> %s\n",path,buf);
  return buf;
}
FILE *fopen(const char *path,const char *mode){
  char b[1024]; const char *p=remap(path,b,sizeof b);
  FILE *r=REAL(fopen)(p,mode);
  slog("[shim-c] fopen %s %s -> %p errno=%d\n",p,mode,(void*)r,r?0:errno);
  return r;
}
FILE *freopen(const char *path,const char *mode,FILE *f){
  char b[1024]; return REAL(freopen)(remap(path,b,sizeof b),mode,map_file(f));
}
int open(const char *path,int flags,...){
  mode_t mode=0;
  if(flags&(O_CREAT|O_TMPFILE)){ va_list a; va_start(a,flags); mode=va_arg(a,mode_t); va_end(a); }
  char b[1024]; const char *p=remap(path,b,sizeof b);
  typedef int (*Fn)(const char*,int,mode_t);
  int r=((Fn)real_sym("open"))(p,flags,mode);
  slog("[shim-c] open %s flags=0x%x -> %d errno=%d\n",p,flags,r,r<0?errno:0);
  return r;
}
int access(const char *path,int mode){
  char b[1024]; const char *p=remap(path,b,sizeof b);
  int r=REAL(access)(p,mode);
  slog("[shim-c] access %s %d -> %d\n",p,mode,r);
  return r;
}
int mkdir(const char *path,mode_t mode){
  char b[1024]; return REAL(mkdir)(remap(path,b,sizeof b),mode);
}
int chdir(const char *path){
  char b[1024]; const char *p=remap(path,b,sizeof b);
  if(p==path && path && path[0]=='/'){
    /* chdir("/") do jogo quebraria os caminhos relativos ./sdcard ./data */
    slog("[shim-c] chdir %s ignorado\n",path); return 0;
  }
  int r=REAL(chdir)(p); slog("[shim-c] chdir %s -> %d\n",p,r); return r;
}
int remove(const char *path){ char b[1024]; return REAL(remove)(remap(path,b,sizeof b)); }
int rename(const char *a,const char *c){
  char b1[1024],b2[1024];
  return REAL(rename)(remap(a,b1,sizeof b1),remap(c,b2,sizeof b2));
}
DIR *opendir(const char *path){
  char b[1024]; const char *p=remap(path,b,sizeof b);
  DIR *r=REAL(opendir)(p);
  slog("[shim-c] opendir %s -> %p errno=%d\n",p,(void*)r,r?0:errno);
  return r;
}
/* readdir: dirent glibc armhf d_name@11, Bionic LP32 d_name@19
   (ino64+off64+reclen+type). Sem converter, o jogo le nome deslocado
   e nao acha shader/level nenhum. */
struct bionic_dirent { unsigned long long d_ino; long long d_off;
  unsigned short d_reclen; unsigned char d_type; char d_name[256]; };
struct dirent *readdir(DIR *d){
  static struct bionic_dirent out;
  struct dirent *r=REAL(readdir)(d);
  if(!r) return NULL;
  memset(&out,0,sizeof out);
  out.d_ino=r->d_ino; out.d_off=r->d_off; out.d_reclen=sizeof out; out.d_type=r->d_type;
  strncpy(out.d_name,r->d_name,sizeof out.d_name-1);
  slog("[shim-c] readdir -> %s type=%d\n",out.d_name,out.d_type);
  return (struct dirent*)&out;
}
int stat(const char *path,struct stat *st){
  char b[1024]; const char *p=remap(path,b,sizeof b);
  struct stat real_st; int r=REAL(stat)(p,&real_st);
  slog("[shim-c] stat %s -> %d size=%lld mode=0%o (layout Bionic aproximado)\n",
       p,r,r?0LL:(long long)real_st.st_size,r?0:real_st.st_mode);
  if(r==0 && st){
    memset(st,0,104); /* glibc armhf stat=104; 128 corrompia chamador do sistema */
    /* espalha campos nos offsets plausiveis do Bionic arm32 */
    unsigned int *w=(unsigned int*)st;
    /* Bionic LP32: dev0 ino8 mode16 nlink20 uid24 gid28 rdev32 pad40
       size48 blksize56 pad60 blocks64 atime72 mtime80 ctime88 ino96 (104B) */
    w[4]=real_st.st_mode; w[5]=1;
    w[12]=(unsigned int)real_st.st_size; w[13]=(unsigned int)(real_st.st_size>>32);
    w[14]=4096; w[16]=(unsigned int)real_st.st_blocks;
    w[2]=(unsigned int)real_st.st_ino; w[24]=(unsigned int)real_st.st_ino;
  }
  return r;
}
int fstat(int fd,struct stat *st){
  struct stat real_st; int r=REAL(fstat)(fd,&real_st);
  slog("[shim-c] fstat fd=%d -> %d size=%lld\n",fd,r,r?0LL:(long long)real_st.st_size);
  if(r==0 && st){
    memset(st,0,104); /* glibc armhf stat=104; 128 corrompia chamador do sistema */ unsigned int *w=(unsigned int*)st;
    w[4]=real_st.st_mode; w[5]=1;
    w[12]=(unsigned int)real_st.st_size; w[13]=(unsigned int)(real_st.st_size>>32);
    w[14]=4096; w[16]=(unsigned int)real_st.st_blocks;
    w[2]=(unsigned int)real_st.st_ino; w[24]=(unsigned int)real_st.st_ino;
  }
  return r;
}
int system(const char *cmd){ slog("[shim-c] system(\"%s\") -> 0 (nao executa)\n",cmd?cmd:""); return 0; }

/* ---------- pthread mutex/cond via mapa ---------- */
#define MAPN 512
static struct { void *key; pthread_mutex_t *m; pthread_cond_t *c; } pmap[MAPN];
static volatile int pmap_spin;
static void pmap_lock_fn(void){ while(__sync_lock_test_and_set(&pmap_spin,1)){} }
static void pmap_unlock_fn(void){ __sync_lock_release(&pmap_spin); }
static void *map_get(void *key,int is_cond,int create){
  pmap_lock_fn();
  void *found=NULL; int slot=-1;
  for(int i=0;i<MAPN;i++){
    if(pmap[i].key==key){ found=is_cond?(void*)pmap[i].c:(void*)pmap[i].m; slot=i; break; }
    if(!pmap[i].key && slot<0) slot=i;
  }
  if(!found && create && slot>=0){
    pmap[slot].key=key;
    /* init REAL via dlsym: pthread_mutex_init daqui e o shim (recursao) */
    if(is_cond){ pmap[slot].c=calloc(1,sizeof(pthread_cond_t));
      ((int(*)(pthread_cond_t*,void*))real_sym("pthread_cond_init"))(pmap[slot].c,NULL); found=pmap[slot].c; }
    else { pmap[slot].m=calloc(1,sizeof(pthread_mutex_t));
      ((int(*)(pthread_mutex_t*,void*))real_sym("pthread_mutex_init"))(pmap[slot].m,NULL); found=pmap[slot].m; }
  }
  pmap_unlock_fn();
  return found;
}
int pthread_mutex_init(pthread_mutex_t *m,const pthread_mutexattr_t *a){
  (void)a; map_get(m,0,1); return 0;
}
int pthread_mutex_destroy(pthread_mutex_t *m){ (void)m; return 0; }
int pthread_mutex_lock(pthread_mutex_t *m){
  pthread_mutex_t *r=map_get(m,0,1);
  typedef int (*Fn)(pthread_mutex_t*);
  return ((Fn)real_sym("pthread_mutex_lock"))(r);
}
int pthread_mutex_trylock(pthread_mutex_t *m){
  pthread_mutex_t *r=map_get(m,0,1);
  typedef int (*Fn)(pthread_mutex_t*);
  return ((Fn)real_sym("pthread_mutex_trylock"))(r);
}
int pthread_mutex_unlock(pthread_mutex_t *m){
  pthread_mutex_t *r=map_get(m,0,1);
  typedef int (*Fn)(pthread_mutex_t*);
  return ((Fn)real_sym("pthread_mutex_unlock"))(r);
}
int pthread_cond_init(pthread_cond_t *c,const pthread_condattr_t *a){ (void)a; map_get(c,1,1); return 0; }
int pthread_cond_destroy(pthread_cond_t *c){ (void)c; return 0; }
int pthread_cond_signal(pthread_cond_t *c){
  pthread_cond_t *r=map_get(c,1,1);
  typedef int (*Fn)(pthread_cond_t*);
  return ((Fn)real_sym("pthread_cond_signal"))(r);
}
int pthread_cond_broadcast(pthread_cond_t *c){
  pthread_cond_t *r=map_get(c,1,1);
  typedef int (*Fn)(pthread_cond_t*);
  return ((Fn)real_sym("pthread_cond_broadcast"))(r);
}
int pthread_cond_wait(pthread_cond_t *c,pthread_mutex_t *m){
  pthread_cond_t *rc=map_get(c,1,1); pthread_mutex_t *rm=map_get(m,0,1);
  typedef int (*Fn)(pthread_cond_t*,pthread_mutex_t*);
  return ((Fn)real_sym("pthread_cond_wait"))(rc,rm);
}
/* Bionic stack canary */
void *__stack_chk_guard = (void*)0x47414941;
void __stack_chk_fail(void){ __builtin_trap(); }

/* ---------- pontes double softfp->hard + layout Bionic ---------- */
#define HARD __attribute__((pcs("aapcs-vfp")))
double strtod(const char *s,char **end){
  typedef double (HARD *Fn)(const char*,char**);
  return ((Fn)real_sym("strtod"))(s,end);
}
double difftime(long a,long b){
  typedef double (HARD *Fn)(long,long);
  return ((Fn)real_sym("difftime"))(a,b);
}
long sysconf(int name){
  /* constantes Bionic != glibc; as que o jogo pode pedir */
  long r;
  switch(name){
    case 39: r=4096; break;                 /* _SC_PAGESIZE Bionic */
    case 96: case 97: r=4; break;           /* NPROCESSORS_CONF/ONLN */
    case 98: case 99: r=262144; break;      /* PHYS/AVPHYS_PAGES ~1GB */
    default: r=-1; break;
  }
  slog("[shim-c] sysconf(%d) -> %ld\n",name,r);
  return r;
}
int sigaction(int sig,const void *act,void *old){
  slog("[shim-c] sigaction(%d) ignorado (layout Bionic != glibc)\n",sig);
  if(old) memset(old,0,32);
  return 0;
}
int pthread_create(pthread_t *th,const pthread_attr_t *attr,void *(*fn)(void*),void *arg){
  if(attr) slog("[shim-c] pthread_create attr Bionic ignorado\n");
  typedef int (*Fn)(pthread_t*,const void*,void*(*)(void*),void*);
  return ((Fn)real_sym("pthread_create"))(th,NULL,fn,arg);
}
/* setjmp/longjmp proprios: jmp_buf Bionic arm32 ~112B, glibc escreve mais.
   Salva r4-r11,sp,lr,d8-d15 = 104B. */
__asm__(
".globl setjmp\n.type setjmp,%function\n"
"setjmp:\n"
" stmia r0!, {r4-r11}\n"
" mov r1, sp\n"
" stmia r0!, {r1, lr}\n"
" vstmia r0!, {d8-d15}\n"
" mov r0, #0\n"
" bx lr\n"
".globl _setjmp\n.set _setjmp, setjmp\n"
".globl sigsetjmp\n.type sigsetjmp,%function\n"
"sigsetjmp:\n"
" stmia r0!, {r4-r11}\n"
" mov r1, sp\n"
" stmia r0!, {r1, lr}\n"
" vstmia r0!, {d8-d15}\n"
" mov r0, #0\n"
" bx lr\n"
".globl longjmp\n.type longjmp,%function\n"
"longjmp:\n"
" ldmia r0!, {r4-r11}\n"
" ldmia r0!, {r2, lr}\n"
" mov sp, r2\n"
" vldmia r0!, {d8-d15}\n"
" movs r0, r1\n"
" moveq r0, #1\n"
" bx lr\n"
".globl _longjmp\n.set _longjmp, longjmp\n"
".globl siglongjmp\n.set siglongjmp, longjmp\n");
/* glibc headers renomeiam fscanf p/ __isoc23_fscanf; jogo pede fscanf@LIBC */
__asm__(".globl fscanf\n.set fscanf, __isoc23_fscanf");
