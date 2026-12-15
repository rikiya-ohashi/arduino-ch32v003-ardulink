#!/usr/bin/env bash
# 同梱ライブラリの全サンプルを arduino-cli でコンパイルする (CI 用 / ローカル確認用)。
# 事前に ardulink-ch32:ch32v003 コアがインストールされていること。
#
#   usage: scripts/compile_examples.sh [arduino-cli のパス]
#   PACKAGER=<名前> で FQBN のパッケージャ部分を変えられる
#   (スケッチブックの hardware/ に置いた開発中のコピーを試すとき用)
. "$(dirname "$0")/lib.sh"

CLI="${1:-arduino-cli}"
P="${PACKAGER:-ardulink-ch32}:ch32v003"
FQBNS=(
  "$P:ch32v003f4"
  "$P:ch32v003j4"
  "$P:ch32v006f8"
)
# クロック / 最適化メニューの組み合わせも 1 つずつ確認
EXTRA_FQBNS=(
  "$P:ch32v003f4:clock=24hsi,opt=o2"
  "$P:ch32v003f4:clock=48hse"
  "$P:ch32v006f8:clock=24hsi,opt=o2"
  "$P:ch32v006f8:clock=48hse"
)

mapfile -t SKETCHES < <(find "$ROOT_DIR/platform/libraries" -path '*/examples/*' -name '*.ino' -exec dirname {} \; | sort -u)
[ "${#SKETCHES[@]}" -gt 0 ] || die "no examples found"

fail=0
compile() {
  local fqbn="$1" sketch="$2"
  log "compile ${sketch#"$ROOT_DIR"/} [$fqbn]"
  if ! "$CLI" compile --fqbn "$fqbn" --warnings default "$sketch"; then
    printf 'FAILED: %s [%s]\n' "$sketch" "$fqbn" >&2
    fail=1
  fi
}

for fqbn in "${FQBNS[@]}"; do
  for sketch in "${SKETCHES[@]}"; do
    compile "$fqbn" "$sketch"
  done
done
for fqbn in "${EXTRA_FQBNS[@]}"; do
  compile "$fqbn" "$ROOT_DIR/platform/libraries/CH32V003_Basics/examples/SerialHello"
done

[ "$fail" -eq 0 ] || die "some examples failed to compile"
log "all examples compiled"
