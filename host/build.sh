#!/bin/sh
# Build no R36S (armhf): shims Bionic + probe. Rodar dentro da pasta do teste.
set -e
cd "$(dirname "$0")"
mkdir -p shims
SHIMLIBS=""; PROBE_EXTRA=""; EGL_L="-lEGL"; GLES_L="-lGLESv2"
if command -v arm-linux-gnueabihf-gcc >/dev/null 2>&1; then
  CC="arm-linux-gnueabihf-gcc -marm -march=armv7-a -mfpu=neon-vfpv4 -mfloat-abi=hard -O2 -Wall"
elif command -v clang-19 >/dev/null 2>&1; then
  # R36S: gcc e aarch64; armhf via clang+lld contra libs multiarch
  CC="clang-19 --target=arm-linux-gnueabihf -marm -march=armv7-a -mfpu=neon-vfpv4 -mfloat-abi=softfp -Iinclude -nostdlib -O2 -Wall -fuse-ld=lld-19 -B/usr/lib/arm-linux-gnueabihf -L/usr/lib/arm-linux-gnueabihf -L/lib/arm-linux-gnueabihf"
  SHIMLIBS="-lc -l:libgcc_s.so.1"
  PROBE_EXTRA="/usr/lib/arm-linux-gnueabihf/crt1.o /usr/lib/arm-linux-gnueabihf/crti.o /usr/lib/arm-linux-gnueabihf/crtn.o -lc -l:libgcc_s.so.1"
else
  CC="gcc -marm -march=armv7-a -mfpu=neon-vfpv4 -mfloat-abi=hard -O2 -Wall"
fi
# libMali (EGL/GLES armhf) e recusado pelo lld: stub de link com simbolos reais,
# soname real; em runtime o loader pega o libMali do sistema.
if [ -e /usr/lib/arm-linux-gnueabihf/libMali.so ] && command -v nm >/dev/null 2>&1; then
  mkdir -p stubs
  nm -D /usr/lib/arm-linux-gnueabihf/libMali.so | awk '$2=="T" && $3 ~ /^egl/ {print ".globl "$3"\n.type "$3",%function\n"$3": bx lr"}' > stubs/egl.s
  nm -D /usr/lib/arm-linux-gnueabihf/libMali.so | awk '$2=="T" && $3 ~ /^gl/  {print ".globl "$3"\n.type "$3",%function\n"$3": bx lr"}' > stubs/gles.s
  $CC -fPIC -shared -o stubs/libEGL.so.1    stubs/egl.s  -Wl,-soname,libEGL.so.1 $SHIMLIBS
  $CC -fPIC -shared -o stubs/libGLESv2.so.2 stubs/gles.s -Wl,-soname,libGLESv2.so.2 $SHIMLIBS
  EGL_L="stubs/libEGL.so.1"; GLES_L="stubs/libGLESv2.so.2"
fi
echo "== CC=$CC =="; file /bin/ls || true
printf 'LIBC { global: *; };\n' > libc.ver
$CC -fPIC -shared -o shims/liblog.so     shim_log.c     -Wl,-soname,liblog.so $SHIMLIBS
$CC -fPIC -shared -o shims/libandroid.so shim_android.c -Wl,-soname,libandroid.so $SHIMLIBS
$CC -fPIC -shared -o shims/libc.so       stubs.c shim_fwd.c        -Wl,-soname,libc.so -Wl,--version-script=libc.ver -ldl -l:libstdc++.so.6 -lpthread $SHIMLIBS
$CC -fPIC -shared -o shims/libm.so       shim_m.c       -Wl,-soname,libm.so -Wl,--version-script=libc.ver -lm -ldl $SHIMLIBS
$CC -fPIC -shared -o shims/libdl.so      shim_dl.c      -Wl,-soname,libdl.so -Wl,--version-script=libc.ver -ldl $SHIMLIBS
$CC -fPIC -shared -o shims/libz.so       empty.c        -Wl,-soname,libz.so -lz $SHIMLIBS || \
  $CC -fPIC -shared -o shims/libz.so     empty.c        -Wl,-soname,libz.so $SHIMLIBS
$CC -fPIC -shared -o shims/libEGL.so     empty.c        -Wl,-soname,libEGL.so $EGL_L $SHIMLIBS
$CC -fPIC -shared -o shims/libGLESv2.so  shim_gles2.c   -Wl,-soname,libGLESv2.so $GLES_L $EGL_L -ldl $SHIMLIBS
$CC -fPIC -shared -o shims/libGLESv1_CM.so empty.c      -Wl,-soname,libGLESv1_CM.so $GLES_L $SHIMLIBS
$CC -fPIC -shared -o shims/libstdc++.so  empty.c        -Wl,-soname,libstdc++.so -lstdc++ $SHIMLIBS || \
  $CC -fPIC -shared -o shims/libstdc++.so empty.c -Wl,-soname,libstdc++.so -l:libstdc++.so.6 $SHIMLIBS
PROBECC=$(echo "$CC" | sed s/softfp/hard/)
$PROBECC -rdynamic -o probe probe.c $PROBE_EXTRA -ldl $EGL_L $GLES_L -lm -lpthread
echo "== shims =="; ls -l shims probe
for f in shims/*.so; do echo "-- $f"; readelf -d "$f" | grep -E 'SONAME|NEEDED' || true; done
# loader armhf recusa soft-float: remenda e_flags dos shims p/ hard-float
# (pontes pcs cuidam dos floats; libs do jogo idem na copia de teste)
python3 -c "
import glob,struct
for f in glob.glob('shims/*.so'):
 d=bytearray(open(f,'rb').read()); fl=struct.unpack('<I',d[36:40])[0]
 d[36:40]=struct.pack('<I',(fl & ~0x200)|0x400); open(f,'wb').write(d)
" || echo PATCH_FLAGS_FALHOU
# libs do jogo na copia de teste: e_flags hard + init/fini 0 -> -1
for f in libtintin.so libStormGLOFT.so libnativeinterface.so; do
  [ -e "$f" ] && python3 patch_libs.py "$f" || true
done
echo BUILD_OK
