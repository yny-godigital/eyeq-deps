#!/usr/bin/env bash
# Nrt5.Native.LinuxArm64/scripts/build-shim.sh
# Rebuild libnrt_csharp_shim.so from the committed SWIG interface, then prove
# that every entry point the managed binding declares is exported.
set -euo pipefail

PKGDIR=$(cd "$(dirname "$0")/.." && pwd)
REPO=$(cd "$PKGDIR/.." && pwd)
OUT="$PKGDIR/runtimes/linux-arm64/native/libnrt_csharp_shim.so"
GEN=${GEN:-/tmp/nrt-shim-gen}
VENDOR_LIB=${VENDOR_LIB:-/tmp/vendor/arm64/lib/libnrt.so}
SWIG=${SWIG:-$HOME/.local/bin/swig}
CXX=${CXX:-aarch64-linux-gnu-g++}

version=$("$SWIG" -version | awk '/^SWIG Version/ {print $3}')
if [ "$version" != "4.2.1" ]; then
  echo "swig 4.2.1 required, found '$version'" >&2
  exit 1
fi
if [ ! -f "$VENDOR_LIB" ]; then
  echo "vendor library missing: $VENDOR_LIB" >&2
  exit 1
fi

mkdir -p "$GEN" "$(dirname "$OUT")"
"$SWIG" -c++ -csharp -directors -namespace nrt -dllimport nrt \
  "-I$PKGDIR/shimsrc/include" -outdir "$GEN" -o "$GEN/nrt_wrap.cxx" "$PKGDIR/shimsrc/nrt.i"

cd "$REPO"
python3 "$PKGDIR/scripts/check-shim-signatures.py" "$GEN"

"$CXX" -shared -fPIC -O2 -s -std=c++17 -I "$PKGDIR/shimsrc/include" \
  -Wl,-soname,libnrt_csharp_shim.so -Wl,--disable-new-dtags -Wl,-rpath,'$ORIGIN' \
  -o "$OUT" "$GEN/nrt_wrap.cxx" "$VENDOR_LIB"

python3 "$PKGDIR/scripts/check-shim-symbols.py" "$OUT"
echo "wrote $OUT"
