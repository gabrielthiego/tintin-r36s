/* liblog.so falso */
#include <stdarg.h>
#include <stdio.h>
int __android_log_print(int p,const char *t,const char *f,...){
  va_list a; va_start(a,f);
  fprintf(stderr,"[log %d %s] ",p,t?t:""); vfprintf(stderr,f,a); fprintf(stderr,"\n");
  va_end(a); fflush(stderr); return 0;
}
int __android_log_write(int p,const char *t,const char *m){
  fprintf(stderr,"[log %d %s] %s\n",p,t?t:"",m?m:""); fflush(stderr); return 0;
}
int __android_log_vprint(int p,const char *t,const char *f,va_list a){
  fprintf(stderr,"[log %d %s] ",p,t?t:""); vfprintf(stderr,f,a); fprintf(stderr,"\n"); fflush(stderr); return 0;
}
void __android_log_assert(const char *cond,const char *t,const char *f,...){
  fprintf(stderr,"[log assert %s] %s\n",t?t:"",cond?cond:""); fflush(stderr);
}
int __android_log_buf_print(int buf,int p,const char *t,const char *f,...){
  va_list a; va_start(a,f);
  fprintf(stderr,"[log %d %s] ",p,t?t:""); vfprintf(stderr,f,a); fprintf(stderr,"\n");
  va_end(a); fflush(stderr); return 0;
}
