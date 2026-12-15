#!/usr/bin/env bash
# ch32fun を deps.env の固定コミットで取得し、コアが使うファイルだけを
# platform/cores/ch32v003/ch32fun/ にコピーする (このフォルダは Git 管理外)。
#
#   usage: scripts/fetch_ch32fun.sh
. "$(dirname "$0")/lib.sh"

SRC="$BUILD_DIR/src/ch32fun"
DEST="$ROOT_DIR/platform/cores/ch32v003/ch32fun"

git_checkout "$CH32FUN_REPO" "$CH32FUN_REF" "$SRC"

rm -rf "$DEST"
mkdir -p "$DEST"

# コアは再帰的にコンパイルされるので、.c は ch32fun.c だけをコピーする
cp "$SRC/ch32fun/ch32fun.c" "$SRC/ch32fun/ch32fun.ld" "$DEST/"
cp "$SRC"/ch32fun/*.h "$DEST/"
# funconfig.h はコア直下の自前のものを使う
rm -f "$DEST/funconfig.h"

[ -f "$SRC/LICENSE" ] || die "ch32fun LICENSE not found"
cp "$SRC/LICENSE" "$DEST/LICENSE"
git -C "$SRC" rev-parse HEAD > "$DEST/VERSION"

for f in ch32fun.c ch32fun.h ch32fun.ld ch32v003hw.h; do
  [ -f "$DEST/$f" ] || die "missing $DEST/$f"
done
log "ch32fun $(cat "$DEST/VERSION") -> platform/cores/ch32v003/ch32fun"
