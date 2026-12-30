/* forwards: so simbolos @LIBC do libStormGLOFT com semantica identica.
   Demais imports (tintin sem versao) ligam na glibc real via deepbind; */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stddef.h>
static long fwd_dummy(void){return 0;}
static void *fwd_table[61]={[0 ... 60]=(void*)fwd_dummy};
static const char *fwd_names[]={"__cxa_atexit","__cxa_finalize","abort","atoi","basename","calloc","close","exit","free","getenv","getpid","localtime","lrand48","lseek","malloc","memalign","memcmp","memcpy","memset","mmap","mprotect","munmap","printf","pthread_getspecific","pthread_key_create","pthread_key_delete","pthread_setspecific","putchar","puts","qsort","raise","read","readlink","realloc","snprintf","sprintf","srand48","sscanf","strcasecmp","strcat","strchr","strcmp","strcpy","strcspn","strdup","strerror","strftime","strlen","strncat","strncmp","strncpy","strrchr","strspn","strstr","strtok","strtol","strtoll","strtoul","strtoull","time","vsnprintf"};
__attribute__((constructor)) static void fwd_init(void){for(unsigned i=0;i<sizeof fwd_names/sizeof*fwd_names;i++){void*p=dlsym(RTLD_NEXT,fwd_names[i]);if(p)fwd_table[i]=p;}}
__asm__(".globl __cxa_atexit\n.type __cxa_atexit,%function\n__cxa_atexit: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #0]\n1: .word fwd_table-1b");
__asm__(".globl __cxa_finalize\n.type __cxa_finalize,%function\n__cxa_finalize: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #4]\n1: .word fwd_table-1b");
__asm__(".globl abort\n.type abort,%function\nabort: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #8]\n1: .word fwd_table-1b");
__asm__(".globl atoi\n.type atoi,%function\natoi: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #12]\n1: .word fwd_table-1b");
__asm__(".globl basename\n.type basename,%function\nbasename: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #16]\n1: .word fwd_table-1b");
__asm__(".globl calloc\n.type calloc,%function\ncalloc: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #20]\n1: .word fwd_table-1b");
__asm__(".globl close\n.type close,%function\nclose: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #24]\n1: .word fwd_table-1b");
__asm__(".globl exit\n.type exit,%function\nexit: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #28]\n1: .word fwd_table-1b");
__asm__(".globl free\n.type free,%function\nfree: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #32]\n1: .word fwd_table-1b");
__asm__(".globl getenv\n.type getenv,%function\ngetenv: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #36]\n1: .word fwd_table-1b");
__asm__(".globl getpid\n.type getpid,%function\ngetpid: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #40]\n1: .word fwd_table-1b");
__asm__(".globl localtime\n.type localtime,%function\nlocaltime: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #44]\n1: .word fwd_table-1b");
__asm__(".globl lrand48\n.type lrand48,%function\nlrand48: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #48]\n1: .word fwd_table-1b");
__asm__(".globl lseek\n.type lseek,%function\nlseek: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #52]\n1: .word fwd_table-1b");
__asm__(".globl malloc\n.type malloc,%function\nmalloc: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #56]\n1: .word fwd_table-1b");
__asm__(".globl memalign\n.type memalign,%function\nmemalign: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #60]\n1: .word fwd_table-1b");
__asm__(".globl memcmp\n.type memcmp,%function\nmemcmp: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #64]\n1: .word fwd_table-1b");
__asm__(".globl memcpy\n.type memcpy,%function\nmemcpy: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #68]\n1: .word fwd_table-1b");
__asm__(".globl memset\n.type memset,%function\nmemset: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #72]\n1: .word fwd_table-1b");
__asm__(".globl mmap\n.type mmap,%function\nmmap: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #76]\n1: .word fwd_table-1b");
__asm__(".globl mprotect\n.type mprotect,%function\nmprotect: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #80]\n1: .word fwd_table-1b");
__asm__(".globl munmap\n.type munmap,%function\nmunmap: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #84]\n1: .word fwd_table-1b");
__asm__(".globl printf\n.type printf,%function\nprintf: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #88]\n1: .word fwd_table-1b");
__asm__(".globl pthread_getspecific\n.type pthread_getspecific,%function\npthread_getspecific: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #92]\n1: .word fwd_table-1b");
__asm__(".globl pthread_key_create\n.type pthread_key_create,%function\npthread_key_create: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #96]\n1: .word fwd_table-1b");
__asm__(".globl pthread_key_delete\n.type pthread_key_delete,%function\npthread_key_delete: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #100]\n1: .word fwd_table-1b");
__asm__(".globl pthread_setspecific\n.type pthread_setspecific,%function\npthread_setspecific: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #104]\n1: .word fwd_table-1b");
__asm__(".globl putchar\n.type putchar,%function\nputchar: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #108]\n1: .word fwd_table-1b");
__asm__(".globl puts\n.type puts,%function\nputs: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #112]\n1: .word fwd_table-1b");
__asm__(".globl qsort\n.type qsort,%function\nqsort: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #116]\n1: .word fwd_table-1b");
__asm__(".globl raise\n.type raise,%function\nraise: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #120]\n1: .word fwd_table-1b");
__asm__(".globl read\n.type read,%function\nread: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #124]\n1: .word fwd_table-1b");
__asm__(".globl readlink\n.type readlink,%function\nreadlink: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #128]\n1: .word fwd_table-1b");
__asm__(".globl realloc\n.type realloc,%function\nrealloc: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #132]\n1: .word fwd_table-1b");
__asm__(".globl snprintf\n.type snprintf,%function\nsnprintf: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #136]\n1: .word fwd_table-1b");
__asm__(".globl sprintf\n.type sprintf,%function\nsprintf: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #140]\n1: .word fwd_table-1b");
__asm__(".globl srand48\n.type srand48,%function\nsrand48: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #144]\n1: .word fwd_table-1b");
__asm__(".globl sscanf\n.type sscanf,%function\nsscanf: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #148]\n1: .word fwd_table-1b");
__asm__(".globl strcasecmp\n.type strcasecmp,%function\nstrcasecmp: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #152]\n1: .word fwd_table-1b");
__asm__(".globl strcat\n.type strcat,%function\nstrcat: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #156]\n1: .word fwd_table-1b");
__asm__(".globl strchr\n.type strchr,%function\nstrchr: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #160]\n1: .word fwd_table-1b");
__asm__(".globl strcmp\n.type strcmp,%function\nstrcmp: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #164]\n1: .word fwd_table-1b");
__asm__(".globl strcpy\n.type strcpy,%function\nstrcpy: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #168]\n1: .word fwd_table-1b");
__asm__(".globl strcspn\n.type strcspn,%function\nstrcspn: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #172]\n1: .word fwd_table-1b");
__asm__(".globl strdup\n.type strdup,%function\nstrdup: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #176]\n1: .word fwd_table-1b");
__asm__(".globl strerror\n.type strerror,%function\nstrerror: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #180]\n1: .word fwd_table-1b");
__asm__(".globl strftime\n.type strftime,%function\nstrftime: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #184]\n1: .word fwd_table-1b");
__asm__(".globl strlen\n.type strlen,%function\nstrlen: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #188]\n1: .word fwd_table-1b");
__asm__(".globl strncat\n.type strncat,%function\nstrncat: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #192]\n1: .word fwd_table-1b");
__asm__(".globl strncmp\n.type strncmp,%function\nstrncmp: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #196]\n1: .word fwd_table-1b");
__asm__(".globl strncpy\n.type strncpy,%function\nstrncpy: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #200]\n1: .word fwd_table-1b");
__asm__(".globl strrchr\n.type strrchr,%function\nstrrchr: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #204]\n1: .word fwd_table-1b");
__asm__(".globl strspn\n.type strspn,%function\nstrspn: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #208]\n1: .word fwd_table-1b");
__asm__(".globl strstr\n.type strstr,%function\nstrstr: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #212]\n1: .word fwd_table-1b");
__asm__(".globl strtok\n.type strtok,%function\nstrtok: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #216]\n1: .word fwd_table-1b");
__asm__(".globl strtol\n.type strtol,%function\nstrtol: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #220]\n1: .word fwd_table-1b");
__asm__(".globl strtoll\n.type strtoll,%function\nstrtoll: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #224]\n1: .word fwd_table-1b");
__asm__(".globl strtoul\n.type strtoul,%function\nstrtoul: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #228]\n1: .word fwd_table-1b");
__asm__(".globl strtoull\n.type strtoull,%function\nstrtoull: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #232]\n1: .word fwd_table-1b");
__asm__(".globl time\n.type time,%function\ntime: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #236]\n1: .word fwd_table-1b");
__asm__(".globl vsnprintf\n.type vsnprintf,%function\nvsnprintf: ldr ip, 1f\n add ip, pc, ip\n ldr pc, [ip, #240]\n1: .word fwd_table-1b");
