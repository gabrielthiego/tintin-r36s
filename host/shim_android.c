/* libandroid.so falso: AAsset/ANativeWindow minimos com log */
#include <stdio.h>
#include <stdlib.h>
void *AAssetManager_fromJava(void *e,void *o){ fprintf(stderr,"[android] AAssetManager_fromJava\n"); return (void*)1; }
void *AAssetManager_open(void *m,const char *n,int mode){ fprintf(stderr,"[android] AAssetManager_open %s mode=%d -> NULL\n",n,mode); fflush(stderr); return 0; }
void AAsset_close(void *a){}
int AAsset_read(void *a,void *buf,size_t n){ return -1; }
long AAsset_seek(void *a,long off,int whence){ return -1; }
long AAsset_getLength(void *a){ return 0; }
long AAsset_getRemainingLength(void *a){ return 0; }
const void *AAsset_getBuffer(void *a){ return 0; }
int AAsset_openFileDescriptor(void *a,long *s,long *l){ return -1; }
void *ANativeWindow_fromSurface(void *e,void *s){ return 0; }
void ANativeWindow_acquire(void *w){}
void ANativeWindow_release(void *w){}
int ANativeWindow_getWidth(void *w){ return 640; }
int ANativeWindow_getHeight(void *w){ return 480; }
int ANativeWindow_setBuffersGeometry(void *w,int a,int b,int c){ return 0; }
