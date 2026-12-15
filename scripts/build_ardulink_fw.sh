#!/usr/bin/env bash
# Ardulink ファームウェア (Uno R3 / Nano, ATmega328P 16 MHz) をビルドして
# platform/firmware/ardulink/ardulink_atmega328p.hex を作る。
#
#   usage: scripts/build_ardulink_fw.sh [outdir]
#   必要 : avr-gcc avr-libc binutils-avr  (Ubuntu: apt install gcc-avr avr-libc binutils-avr)
. "$(dirname "$0")/lib.sh"

OUT="${1:-$ROOT_DIR/platform/firmware/ardulink}"
case "$OUT" in /* | [A-Za-z]:[/\\]*) ;; *) OUT="$PWD/$OUT" ;; esac  # /c/.. と C:/.. (Windows) は絶対パス
SRC="$BUILD_DIR/src/ardulink-fw"
WORK="$BUILD_DIR/ardulink-fw"

command -v avr-gcc >/dev/null || die "avr-gcc not found"
git_checkout "$ARDULINK_FW_REPO" "$ARDULINK_FW_REF" "$SRC"

# main() を含む .c があるディレクトリをソースディレクトリとする
MAIN_C="$(grep -rlE --include='*.c' '^[[:space:]]*int[[:space:]]+main[[:space:]]*\(' "$SRC" | head -n 1 || true)"
[ -n "$MAIN_C" ] || die "main() not found in Ardulink sources"
FW_DIR="$(dirname "$MAIN_C")"
log "Ardulink sources: ${FW_DIR#"$SRC"/}"

rm -rf "$WORK"
mkdir -p "$WORK" "$OUT"
avr-gcc -DF_CPU=16000000 -Wall -Wextra -O1 -mmcu=atmega328p "$FW_DIR"/*.c -o "$WORK/ardulink.elf"
avr-objcopy -O ihex -R .eeprom "$WORK/ardulink.elf" "$OUT/ardulink_atmega328p.hex"
avr-size "$WORK/ardulink.elf" || true

LIC="$(find "$SRC" -maxdepth 1 -iname 'LICENSE*' | head -n 1 || true)"
if [ -n "$LIC" ]; then
  cp "$LIC" "$OUT/LICENSE.ardulink"
else
  log "warning: no LICENSE file in Ardulink repository (README states MIT-0)"
fi
printf 'Ardulink firmware %s @ %s\n' "$ARDULINK_FW_REPO" "$ARDULINK_FW_REF" > "$OUT/VERSION.txt"
log "-> $OUT/ardulink_atmega328p.hex"
