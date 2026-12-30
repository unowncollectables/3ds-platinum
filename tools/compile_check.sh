#!/usr/bin/env bash
# compile_check.sh [DIR] : compile and link the whole port WITHOUT a ROM (for cloud threads and CI). Needs Docker, git, and network
# for the pinned sources; the compiler itself runs with no network. Makes a scratch tree in DIR (default /tmp/p3ds_check) and never
# touches this checkout. The result is NOT playable (the overlay table that comes from the ROM is dummy data): it only proves that every
# patch applies, every file compiles and the program links. Runs again reuse the tree and redo the patched files.
#   Exit 0 = linked. Logs: DIR/link.log, DIR/platinum3ds/pspoke/.work/tree/logs/
set -euo pipefail
REPO="$(cd "$(dirname "$0")/.." && pwd)"; W="${1:-/tmp/p3ds_check}"; X="$W/platinum3ds"; IMG=devkitpro/devkitarm
mkdir -p "$X"
if [ ! -f "$X/.ready" ]; then
  rm -rf "$X/pspoke"; git clone -q https://github.com/IbrahimIrfan/pspoke "$X/pspoke"
  git -C "$X/pspoke" -c advice.detachedHead=false checkout -q "$(cat "$REPO/pspoke-patches/BASE_COMMIT")"
  for p in "$REPO"/pspoke-patches/0*.patch; do (cd "$X/pspoke" && patch -p1 -s --no-backup-if-mismatch < "$p"); done
  (cd "$X/pspoke" && ./scripts/fetch.sh libntr libntrsystem libntrdwc libntrwifi libvct metang pokeplatinum)
fi
rm -rf "$X/toolchain-3ds" "$X/platinum3ds"; cp -r "$REPO/toolchain-3ds" "$REPO/platinum3ds" "$X/"
cat > "$W/inside.sh" <<'IN'
set -e
export PATH=/workspace/platinum3ds/toolchain-3ds/bin:/opt/devkitpro/devkitARM/bin:/opt/devkitpro/tools/bin:$PATH
export PSPDEV=/workspace/platinum3ds/toolchain-3ds DEVKITPRO=/opt/devkitpro DEVKITARM=/opt/devkitpro/devkitARM
git config --global --add safe.directory '*'
X=/workspace/platinum3ds; R=$X/pspoke; T=$R/.work/tree/test_out; O=$T/native-audio-app/overlays; P=$T/native-probe/pokeplatinum; J=$(nproc)
cd $R
if [ ! -f $X/.ready ]; then
  bash -c 'source scripts/phases.sh; phase_base; phase_generated; qol_header; phase_services; phase_libraries'
  cd $O; python3 generate.py --headers-only; sed -i "s/max_workers=4/max_workers=$J/" build.py
  # the ROM's own overlay bounds: dummies here
  python3 - <<'P'
import json
n=len(json.load(open('modules.json')))
open('rom_bounds.h','w').write('static const unsigned long rom_bounds[][4]={\n'+',\n'.join('{%d,0x02200000u,0x1000u,0x100u}'%i for i in range(n))+'\n};\n')
P
  python3 build.py; python3 internal.py >/dev/null; cp -f libplatinum-overlays.a libplatinum-overlays.a.base
  cp -a source source.orig; cp -a $P $P.orig
  cd $R; ./scripts/p3ds_game.sh
  touch $X/.ready
fi
# game patches on fresh sources
rm -rf $O/source $P; cp -a $O/source.orig $O/source; cp -a $P.orig $P
Q=$R/patches/platinum/qol-overlay-sources.patch; (cd $O/source; patch -p1 -s < $Q)
cp /repo/work_patches/overlays/*.h $O/source/
: > /tmp/list; grep '^+++ ' $Q | sed 's#+++ b/##;s#\t.*##' >> /tmp/list
for p in /repo/work_patches/overlays/*.patch; do
  t=$(grep -m1 '^+++ ' $p | sed 's#+++ b/##;s#\t.*##'); d=$O/source; case $t in include/*) d=$P;; esac
  (cd $d; patch -p1 -s --no-backup-if-mismatch < $p) || { echo "DOES NOT APPLY: $p"; exit 1; }
  echo "$t" >> /tmp/list
done
for p in /repo/work_patches/native/*.patch; do (cd $T; patch -N -p1 -s -r - --no-backup-if-mismatch < $p >/tmp/e 2>&1) || grep -q 'previously applied' /tmp/e || { echo "DOES NOT APPLY: $p"; cat /tmp/e; exit 1; }; done
# compile them (each worker archives into its own copy: psp-ar is not safe in parallel), then put all objects in the real archive
sort -u /tmp/list | grep '\.c$' | grep -v ^include/ | sed 's#__#/#g' > /tmp/files; echo "$(wc -l < /tmp/files) patched game files"
sed 's#^subprocess.run(\[.*psp-ar.*#sys.exit(0)#' $O/rebuild_obj.py > $O/rebuild_noar.py
cd $O; xargs -P $J -n 1 python3 rebuild_noar.py < /tmp/files > /tmp/game.log 2>&1 || { grep -v '^$\|rc 0' /tmp/game.log; echo "GAME FILE FAILED"; exit 1; }
psp-ar r libplatinum-overlays.a $(sed 's#/#__#g;s#\.c$#.o#;s#^#objects/#' /tmp/files)
cd $T/native-audio-app; make -s -j$J $(sed -n 's/^APPOBJS:= *//p' $X/platinum3ds/full/Makefile) > /workspace/app.log 2>&1 || { grep -i error /workspace/app.log; exit 1; }
psp-objcopy --weaken-symbol=getlocalhost offline.o
make -s -C ../native-render-opt native_gpu.o GPU2D_Soft.o >/dev/null 2>&1; make -s -C ../native-stack-render g3_handler.o frontend.o >/dev/null 2>&1
cd $X/platinum3ds/full; make -j$J platinum3ds_full.elf > /workspace/link.log 2>&1 || { grep -E 'error|undefined' /workspace/link.log | cut -c1-300; echo "LINK FAILED"; exit 1; }
arm-none-eabi-size platinum3ds_full.elf; echo "OK: compiles and links"
IN
docker run --rm --network none -v "$W:/workspace" -v "$REPO:/repo:ro" "$IMG" bash /workspace/inside.sh
