# shellcheck shell=bash
# 共通ヘルパー。各スクリプトから `. "$(dirname "$0")/lib.sh"` で読み込む。
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
export ROOT_DIR
# 作業フォルダ (ソース取得・中間生成物)。Windows でパスが長すぎる場合は
# BUILD_DIR=/c/tmp/ch32build のように短いパスを指定する。
BUILD_DIR="${BUILD_DIR:-$ROOT_DIR/build}"
export BUILD_DIR

log() { printf '==> %s\n' "$*" >&2; }
die() { printf 'error: %s\n' "$*" >&2; exit 1; }

# deps.env を読み込む (CRLF でも動くように \r を除去)
load_deps() {
  local key value
  while IFS='=' read -r key value || [ -n "$key" ]; do
    key="${key%$'\r'}"; value="${value%$'\r'}"
    case "$key" in ''|'#'*) continue ;; esac
    export "$key=$value"
  done < "$ROOT_DIR/deps.env"
}
load_deps

# git_checkout <repo-url> <ref> <dir>
#   ref (コミット SHA / タグ / ブランチ) を浅く取得してチェックアウトする。
git_checkout() {
  local url="$1" ref="$2" dir="$3"
  if [ -d "$dir/.git" ] && [ "$(git -C "$dir" rev-parse HEAD 2>/dev/null || true)" = "$ref" ]; then
    log "reuse $dir @ $ref"
    return 0
  fi
  log "fetch $url @ $ref"
  rm -rf "$dir"
  mkdir -p "$dir"
  # テンプレート (hooks の sample) は不要。Windows の長いパス対策に core.longpaths を有効化
  git -C "$dir" init -q --template=
  git -C "$dir" config core.longpaths true
  git -C "$dir" remote add origin "$url"
  if git -C "$dir" fetch -q --depth 1 origin "$ref"; then
    git -C "$dir" -c advice.detachedHead=false checkout -q FETCH_HEAD
  else
    log "shallow fetch failed; fetching full history"
    git -C "$dir" fetch -q --tags origin
    git -C "$dir" -c advice.detachedHead=false checkout -q "$ref"
  fi
}
