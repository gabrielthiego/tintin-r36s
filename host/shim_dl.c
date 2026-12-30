/* libdl.so falso: dlopen/dlsym/dlclose @LIBC (Storm) -> reais.
   Fora do shim libc p/ o real_sym de la poder usar dlsym real. */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stddef.h>
#include <unistd.h>
#include <string.h>
static void *real_dl(const char *n){
  /* dlvsym nao e exportado por shim nenhum: liga no real */
  return dlvsym(RTLD_NEXT,n,"GLIBC_2.4");
}
void *dlopen(const char *path,int mode){
  typedef void *(*Fn)(const char*,int);
  Fn f=(Fn)real_dl("dlopen");
  if(path){ const char *pre="[shim-dl] dlopen "; write(2,pre,strlen(pre)); write(2,path,strlen(path)); write(2,"\n",1); }
  return f?f(path,mode|0x8 /*RTLD_DEEPBIND*/):NULL;
}
void *dlsym(void *h,const char *name){
  typedef void *(*Fn)(void*,const char*);
  Fn f=(Fn)real_dl("dlsym");
  return f?f(h,name):NULL;
}
int dlclose(void *h){
  typedef int (*Fn)(void*);
  Fn f=(Fn)real_dl("dlclose");
  return f?f(h):-1;
}
char *dlerror(void){
  typedef char *(*Fn)(void);
  Fn f=(Fn)real_dl("dlerror");
  return f?f():NULL;
}
