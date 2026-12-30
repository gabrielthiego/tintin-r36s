/* libm.so falso softfp (Android) -> libm real hard-float (glibc armhf).
   Compilar com -mfloat-abi=softfp: jogo passa float/double em registrador
   comum; funcoes reais declaradas pcs aapcs-vfp recebem em VFP. */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stddef.h>
#define HARD __attribute__((pcs("aapcs-vfp")))
typedef float  (HARD *F1)(float);
typedef float  (HARD *F2)(float,float);
typedef double (HARD *D1)(double);
typedef double (HARD *D2)(double,double);
static void *rs(const char *n){ return dlsym(RTLD_NEXT,n); }
#define WF(name) float name(float x){ return ((F1)rs(#name))(x); }
#define WF2(name) float name(float x,float y){ return ((F2)rs(#name))(x,y); }
#define WD(name) double name(double x){ return ((D1)rs(#name))(x); }
#define WD2(name) double name(double x,double y){ return ((D2)rs(#name))(x,y); }
WF(sinf) WF(cosf) WF(tanf) WF(asinf) WF(acosf) WF(atanf) WF(expf) WF(logf)
WF(sqrtf) WF(ceilf) WF(floorf) WF(truncf) WF(sinhf) WF(coshf) WF(tanhf)
WF2(atan2f) WF2(powf) WF2(fmodf)
WD(sin) WD(cos) WD(tan) WD(asin) WD(acos) WD(atan) WD(exp) WD(exp2) WD(log)
WD(log10) WD(ceil) WD(floor) WD(sinh) WD(cosh)
WD2(atan2) WD2(pow) WD2(fmod)
float frexpf(float x,int *e){ typedef float (HARD *Fn)(float,int*); return ((Fn)rs("frexpf"))(x,e); }
double frexp(double x,int *e){ typedef double (HARD *Fn)(double,int*); return ((Fn)rs("frexp"))(x,e); }
double modf(double x,double *i){ typedef double (HARD *Fn)(double,double*); return ((Fn)rs("modf"))(x,i); }
float modff(float x,float *i){ typedef float (HARD *Fn)(float,float*); return ((Fn)rs("modff"))(x,i); }
float ldexpf(float x,int e){ typedef float (HARD *Fn)(float,int); return ((Fn)rs("ldexpf"))(x,e); }
double ldexp(double x,int e){ typedef double (HARD *Fn)(double,int); return ((Fn)rs("ldexp"))(x,e); }
