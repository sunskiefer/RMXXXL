#!/usr/bin/env bash
# Build RMXXXL for MPC OS.
#   ./build.sh            Gen1 MPC / Force: armv7-a hard-float, glibc <= 2.31 (also loads on MPC OS 2.x) -> build/arm/
#   ARCH=aarch64 ./build.sh   Gen2 MPC (MPC Live III etc., RK3588): aarch64, glibc <= 2.36 (device has 2.39) -> build/aarch64/
#   MPC_VST=../mpc-vst-plugins ./build.sh
# Needs: python3 + Pillow, a host gcc (for shadow_art), and Zig (pip install ziglang). No Docker.
# Output: build/package/L'Cronx - VST - RMXXXL/  (skin + rmxxxl.so) and build/pluginlist-entry.xml
set -euo pipefail
cd "$(dirname "$0")"
MPC_VST="${MPC_VST:-$PWD/third_party/mpc-vst-plugins}"
ZIG="${ZIG:-python3 -m ziglang}"
python3 tools/gen_params.py
ARCH="${ARCH:-armv7}"
case "$ARCH" in
  armv7)   OUT=build/arm;     TGT="-target arm-linux-gnueabihf.2.31 -mcpu=generic+v7a+vfp3d16-d32-neon+thumb2 -ffp-contract=off" ;;
  aarch64) OUT=build/aarch64; TGT="-target aarch64-linux-gnu.2.36 -mcpu=cortex_a55 -ffp-contract=off" ;;  # A55 = baseline of RK3588's A76+A55
  *) echo "ARCH must be armv7 or aarch64" >&2; exit 1 ;;
esac
mkdir -p build/host "$OUT"
[ -x build/host/shadow_art ] || gcc -O2 -w -I"$MPC_VST/tools/vendor/force-shadow/tools" -x c -o build/host/shadow_art "$MPC_VST/tools/shadow_art.c" -lm
rm -rf build/skin
SHADOW_TITLE_FONT="$PWD/art/fonts/TitilliumWeb-SemiBold.ttf" SHADOW_ART="$PWD/build/host/shadow_art" python3 "$MPC_VST/tools/gen_vst.py" vst.json
python3 tools/apply_knobs.py "build/skin/L'Cronx - VST - RMXXXL/Plugin Skins"   # BLACK / GREY knobs + ticks
python3 tools/post_skin.py "build/skin/L'Cronx - VST - RMXXXL/Plugin Skins" layout.conf   # Titillium text, pads
SRCS=$(python3 -c "import json; print(' '.join(json.load(open('vst.json'))['build']['sources']))")
CFLAGS=$(python3 -c "import json; print(' '.join(json.load(open('vst.json'))['build']['cflags']))")
COMMON="-O2 -fPIC -fvisibility=hidden -ffunction-sections -fdata-sections -w"
OBJS=""
for f in $SRCS; do
  o="$OUT/$(echo "$f" | tr / _).o"
  $ZIG c++ $TGT $COMMON -std=gnu++11 $CFLAGS -Ibuild -I"$MPC_VST/wrapper" -c "$f" -o "$o"
  OBJS="$OBJS $o"
done
$ZIG cc $TGT $COMMON -std=gnu11 -Ibuild -c "$MPC_VST/wrapper/vst2_wrap.c" -o $OUT/vst2_wrap.o
printf '{\n  global: VSTPluginMain;\n  local: *;\n};\n' > $OUT/exports.map
$ZIG c++ $TGT -shared -fPIC -Wl,--no-undefined -Wl,--version-script=$OUT/exports.map -Wl,--gc-sections -Wl,-s \
  $OBJS $OUT/vst2_wrap.o -lm -ldl -lpthread -o $OUT/rmxxxl.so
PKG="build/package/L'Cronx - VST - RMXXXL"
rm -rf build/package && mkdir -p "$PKG"
cp -r "build/skin/L'Cronx - VST - RMXXXL/." "$PKG/"
cp $OUT/rmxxxl.so "$PKG/"
echo "-> $PKG"
