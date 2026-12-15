#!/usr/bin/env bash
# minichlink (書き込みツール) をビルドして <outdir> に置く。
#
#   usage: scripts/build_minichlink.sh <linux|macos|windows> <outdir>
#
#   linux   : ネイティブビルド。libusb は可能なら静的リンク (libudev は動的)。
#             必要: build-essential libusb-1.0-0-dev libudev-dev
#   macos   : libusb を arm64 + x86_64 のユニバーサル静的ライブラリとしてビルドし、
#             minichlink もユニバーサルバイナリにする。必要: Xcode CLT, curl, pkg-config(任意)
#   windows : ch32fun 同梱のビルド済み minichlink.exe + libusb-1.0.dll をそのまま使う。
. "$(dirname "$0")/lib.sh"

TARGET="${1:?usage: build_minichlink.sh <linux|macos|windows> <outdir>}"
OUT="${2:?usage: build_minichlink.sh <linux|macos|windows> <outdir>}"
case "$OUT" in /* | [A-Za-z]:[/\\]*) ;; *) OUT="$PWD/$OUT" ;; esac  # /c/.. と C:/.. (Windows) は絶対パス

SRC="$BUILD_DIR/src/ch32fun"
git_checkout "$CH32FUN_REPO" "$CH32FUN_REF" "$SRC"
MCL="$SRC/minichlink"

rm -rf "$OUT"
mkdir -p "$OUT"

case "$TARGET" in
  linux)
    make -C "$MCL" clean >/dev/null 2>&1 || true
    # Makefile の LDFLAGS (-lpthread -lusb-1.0 -ludev) をコマンドラインで上書きして libusb を静的リンク
    if ! make -C "$MCL" minichlink LDFLAGS="-l:libusb-1.0.a -ludev -lpthread"; then
      log "static libusb link failed; falling back to the default (dynamic) link"
      make -C "$MCL" clean >/dev/null 2>&1 || true
      make -C "$MCL" minichlink
    fi
    install -m 0755 "$MCL/minichlink" "$OUT/minichlink"
    file "$OUT/minichlink" || true
    ldd "$OUT/minichlink" || true
    for f in /usr/share/doc/libusb-1.0-0-dev/copyright /usr/share/doc/libusb-1.0-0/copyright; do
      if [ -f "$f" ]; then cp "$f" "$OUT/LICENSE.libusb"; break; fi
    done
    ;;

  macos)
    export MACOSX_DEPLOYMENT_TARGET="${MACOSX_DEPLOYMENT_TARGET:-11.0}"
    UNIVERSAL="-arch arm64 -arch x86_64"
    LUSB_SRC="$BUILD_DIR/src/libusb-$LIBUSB_VERSION"
    LUSB_PREFIX="$BUILD_DIR/libusb-universal"
    if [ ! -f "$LUSB_PREFIX/lib/libusb-1.0.a" ]; then
      rm -rf "$LUSB_SRC" "$LUSB_PREFIX"
      mkdir -p "$BUILD_DIR/src"
      curl -fsSL -o "$BUILD_DIR/src/libusb.tar.bz2" \
        "https://github.com/libusb/libusb/releases/download/v$LIBUSB_VERSION/libusb-$LIBUSB_VERSION.tar.bz2"
      tar -xjf "$BUILD_DIR/src/libusb.tar.bz2" -C "$BUILD_DIR/src"
      (
        cd "$LUSB_SRC"
        ./configure --prefix="$LUSB_PREFIX" --enable-static --disable-shared \
          --disable-dependency-tracking \
          CFLAGS="$UNIVERSAL -O2 -mmacosx-version-min=$MACOSX_DEPLOYMENT_TARGET"
        make -j"$(sysctl -n hw.ncpu)"
        make install
      )
    fi
    LIBUSB_LIBS="$LUSB_PREFIX/lib/libusb-1.0.a -lobjc"
    if command -v pkg-config >/dev/null 2>&1; then
      # libusb.pc の Libs.private (-lobjc / frameworks) をそのまま使う
      PRIV="$(PKG_CONFIG_PATH="$LUSB_PREFIX/lib/pkgconfig" pkg-config --static --libs-only-other --libs-only-l libusb-1.0 | sed 's/-lusb-1.0//g')"
      LIBUSB_LIBS="$LUSB_PREFIX/lib/libusb-1.0.a $PRIV"
    fi
    make -C "$MCL" clean >/dev/null 2>&1 || true
    # Makefile は ARCH があれば "-arch $(ARCH)" を CFLAGS に入れる → "arm64 -arch x86_64" でユニバーサル
    make -C "$MCL" minichlink \
      ARCH="arm64 -arch x86_64" \
      LIBUSB_INCS="-I$LUSB_PREFIX/include/libusb-1.0" \
      LIBUSB_LIBS="$LIBUSB_LIBS"
    install -m 0755 "$MCL/minichlink" "$OUT/minichlink"
    lipo -info "$OUT/minichlink"
    otool -L "$OUT/minichlink"
    if otool -L "$OUT/minichlink" | grep -q libusb; then
      die "minichlink still links libusb dynamically"
    fi
    ;;

  windows)
    for f in minichlink.exe libusb-1.0.dll; do
      [ -f "$MCL/$f" ] || die "$MCL/$f not found in ch32fun@$CH32FUN_REF"
      cp "$MCL/$f" "$OUT/$f"
    done
    ;;

  *)
    die "unknown target: $TARGET"
    ;;
esac

# ライセンスとバージョン情報を同梱
cp "$SRC/LICENSE" "$OUT/LICENSE.ch32fun"
if [ "$TARGET" = macos ] && [ -f "$LUSB_SRC/COPYING" ]; then
  cp "$LUSB_SRC/COPYING" "$OUT/LICENSE.libusb"
fi
printf 'minichlink from ch32fun %s (%s)\n' "$CH32FUN_REF" "$TARGET" > "$OUT/VERSION.txt"
log "minichlink ($TARGET) -> $OUT"
ls -l "$OUT"
