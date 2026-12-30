#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-only
# Build the kernel for the POCO F4 (munch) and pack the zip for the recovery.
# usage: munch/build.sh [OUTPUT DIRECTORY]      see munch/README.md
set -euo pipefail

cd "$(dirname "$0")/.."

# drivers/kernelsu is a symlink into the BakaSU submodule; a plain
# clone leaves KernelSU/ empty and the build dies in Kconfig.
if [ ! -e drivers/kernelsu/Kconfig ]; then
	if [ -d .git ]; then
		git submodule update --init KernelSU
	else
		echo "KernelSU submodule missing and not a git checkout" >&2
		exit 1
	fi
fi
OUT=$(realpath -m "${1:-out}")
CC=${CC:-clang}
JOBS=${JOBS:-$(nproc)}
AK3_URL=https://github.com/osm0sis/AnyKernel3.git
AK3_COMMIT=41f04bdb4ee30a44e429c2c1131d5e8bb32b15f1
DTS=$OUT/arch/arm64/boot/dts/qcom/sm8250-xiaomi-munch
CONFIGS=arch/arm64/configs

for tool in ${CC##* } ld.lld llvm-objcopy python3 git bc flex bison; do
	command -v "$tool" > /dev/null || { echo "missing tool: $tool" >&2; exit 1; }
done

mk() { make O="$OUT" ARCH=arm64 LLVM=1 CC="$CC" -j"$JOBS" "$@"; }

mkdir -p "$OUT"
./scripts/kconfig/merge_config.sh -m -O "$OUT" $CONFIGS/gki_defconfig \
	$CONFIGS/munch.fragment $CONFIGS/munch-camera.fragment > "$OUT/merge_config.log"
mk olddefconfig
# Same final-config asserts as CI: fail loudly instead of silently
# building a different kernel when the environment differs.
for k in CONFIG_KSU=y CONFIG_KSU_SUSFS=y CONFIG_EFIVAR_FS=y CONFIG_LTO_NONE=y; do
	grep -qx "$k" "$OUT/.config" || { echo "missing $k" >&2; exit 1; }
done
grep -qx '# CONFIG_CFI is not set' "$OUT/.config"
! grep -q '^CONFIG_RUST=y' "$OUT/.config"
[ "$(grep -c '^CONFIG_GKI_HIDDEN_.*=y' "$OUT/.config")" = 14 ]
mk Image qcom/sm8250-xiaomi-munch.dtb

ZIP=$OUT/zip
rm -rf "$ZIP"
mkdir -p "$ZIP/tools"

# KernelPatch for KPM modules, optional
if [ -n "${KPTOOLS:-}" ] && [ -n "${KPIMG:-}" ]; then
	"$KPTOOLS" -p -i "$OUT/arch/arm64/boot/Image" -k "$KPIMG" -o "$ZIP/Image"
else
	cp "$OUT/arch/arm64/boot/Image" "$ZIP/Image"
fi
cp "$DTS-base.dtb" "$ZIP/dtb"
python3 munch/mkdtboimg.py "$DTS-overlay.dtbo" "$ZIP/dtbo.img"

AK3=${AK3:-$OUT/AnyKernel3}
[ -d "$AK3" ] || git clone -q "$AK3_URL" "$AK3"
git -C "$AK3" archive "$AK3_COMMIT" META-INF LICENSE tools/ak3-core.sh tools/busybox tools/magiskboot | tar -x -C "$ZIP"

VERSION=$(cat "$OUT/include/config/kernel.release")
sed "s/@VERSION@/$VERSION/" munch/anykernel.sh > "$ZIP/anykernel.sh"

NAME=$OUT/$VERSION-munch.zip
python3 - "$ZIP" "$NAME" <<'PY'
import os, sys, zipfile
src, name = sys.argv[1:]
with zipfile.ZipFile(name, 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for d, dirs, files in os.walk(src):
        dirs.sort()
        for f in sorted(files):
            p = os.path.join(d, f)
            z.write(p, os.path.relpath(p, src))
PY
echo "done: $NAME"
