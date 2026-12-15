#!/usr/bin/env python3
"""ボードマネージャ用アーカイブを作る。

  platform : platform/ を <archivePrefix>-<version>.tar.gz にまとめる
             (ルートフォルダ 1 つ、platform.txt の version= を書き換え)
  tool     : ビルド済み minichlink を minichlink-<version>-<tag>.(tar.gz|zip) にまとめる
             (ルートフォルダ minichlink/、実行ファイルは 0755)

usage:
  python3 scripts/package.py platform --version 0.1.0 [--out dist]
  python3 scripts/package.py tool --tag x86_64-linux-gnu --src build/minichlink [--out dist]
"""
import argparse
import io
import json
import re
import stat
import sys
import tarfile
import time
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CONFIG = ROOT / "index-config.json"

SKIP_NAMES = {".DS_Store", "Thumbs.db", "__pycache__", ".git", ".gitignore", ".gitkeep"}
SKIP_SUFFIXES = {".o", ".d", ".a", ".elf", ".map", ".pyc"}
REQUIRED_PLATFORM_FILES = [
    "platform.txt",
    "boards.txt",
    "programmers.txt",
    "cores/ch32v003/Arduino.h",
    "cores/ch32v003/funconfig.h",
    "cores/ch32v003/ch32fun/ch32fun.c",
    "cores/ch32v003/ch32fun/ch32fun.h",
    "cores/ch32v003/ch32fun/ch32fun.ld",
    "cores/ch32v003/ch32fun/ch32v003hw.h",
    "variants/ch32v003f4/pins_arduino.h",
    "variants/ch32v003j4/pins_arduino.h",
]
FIRMWARE = "firmware/ardulink/ardulink_atmega328p.hex"


def load_config() -> dict:
    return json.loads(CONFIG.read_text(encoding="utf-8"))


def iter_files(src: Path):
    for path in sorted(src.rglob("*")):
        rel = path.relative_to(src)
        if any(part in SKIP_NAMES for part in rel.parts):
            continue
        if path.is_file() and path.suffix in SKIP_SUFFIXES:
            continue
        yield path, rel


def add_bytes(tar: tarfile.TarFile, name: str, data: bytes, mode: int, mtime: float) -> None:
    info = tarfile.TarInfo(name)
    info.size = len(data)
    info.mode = mode
    info.mtime = mtime
    info.uid = info.gid = 0
    info.uname = info.gname = ""
    tar.addfile(info, io.BytesIO(data))


def add_dir(tar: tarfile.TarFile, name: str, mtime: float) -> None:
    info = tarfile.TarInfo(name.rstrip("/") + "/")
    info.type = tarfile.DIRTYPE
    info.mode = 0o755
    info.mtime = mtime
    info.uid = info.gid = 0
    tar.addfile(info)


def cmd_platform(args) -> None:
    cfg = load_config()
    src = Path(args.src).resolve()
    out = Path(args.out).resolve()
    out.mkdir(parents=True, exist_ok=True)

    missing = [f for f in REQUIRED_PLATFORM_FILES if not (src / f).is_file()]
    if not args.no_firmware and not (src / FIRMWARE).is_file():
        missing.append(FIRMWARE)
    if missing:
        sys.exit("missing files in platform/ (run scripts/fetch_ch32fun.sh and "
                 "scripts/build_ardulink_fw.sh first):\n  " + "\n  ".join(missing))

    root = f"{cfg['platform']['archivePrefix']}-{args.version}"
    archive = out / f"{root}.tar.gz"
    now = time.time()
    with tarfile.open(archive, "w:gz", format=tarfile.PAX_FORMAT) as tar:
        add_dir(tar, root, now)
        for path, rel in iter_files(src):
            name = f"{root}/{rel.as_posix()}"
            if path.is_dir():
                add_dir(tar, name, now)
                continue
            data = path.read_bytes()
            if rel.as_posix() == "platform.txt":
                text = data.decode("utf-8")
                text, n = re.subn(r"^version=.*$", f"version={args.version}", text,
                                  count=1, flags=re.MULTILINE)
                if n != 1:
                    sys.exit("version= line not found in platform.txt")
                data = text.encode("utf-8")
            add_bytes(tar, name, data, 0o644, now)
    print(archive)


def cmd_tool(args) -> None:
    cfg = load_config()
    tool = cfg["tools"][args.name]
    version = args.version or tool["version"]
    src = Path(args.src).resolve()
    out = Path(args.out).resolve()
    out.mkdir(parents=True, exist_ok=True)
    files = [(p, r) for p, r in iter_files(src) if p.is_file()]
    if not files:
        sys.exit(f"no files in {src}")

    base = f"{args.name}-{version}-{args.tag}"
    root = args.name
    now = time.time()

    def is_exec(rel: Path) -> bool:
        return rel.name == args.name or rel.suffix in {".exe", ".dll", ".so", ".dylib"}

    if args.tag.startswith("windows"):
        archive = out / f"{base}.zip"
        with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED) as zf:
            for path, rel in files:
                zi = zipfile.ZipInfo(f"{root}/{rel.as_posix()}",
                                     date_time=time.localtime(now)[:6])
                mode = 0o755 if is_exec(rel) else 0o644
                zi.external_attr = (stat.S_IFREG | mode) << 16
                zi.compress_type = zipfile.ZIP_DEFLATED
                zf.writestr(zi, path.read_bytes())
    else:
        archive = out / f"{base}.tar.gz"
        with tarfile.open(archive, "w:gz", format=tarfile.PAX_FORMAT) as tar:
            add_dir(tar, root, now)
            for path, rel in files:
                mode = 0o755 if is_exec(rel) else 0o644
                add_bytes(tar, f"{root}/{rel.as_posix()}", path.read_bytes(), mode, now)
    print(archive)


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)

    p = sub.add_parser("platform")
    p.add_argument("--version", required=True)
    p.add_argument("--src", default=str(ROOT / "platform"))
    p.add_argument("--out", default=str(ROOT / "dist"))
    p.add_argument("--no-firmware", action="store_true",
                   help="Ardulink の .hex が無くても続行する (ローカル確認用)")
    p.set_defaults(func=cmd_platform)

    t = sub.add_parser("tool")
    t.add_argument("--name", default="minichlink")
    t.add_argument("--version", help="既定: index-config.json の tools.<name>.version")
    t.add_argument("--tag", required=True, help="例: x86_64-linux-gnu, macos-universal, windows-x64")
    t.add_argument("--src", required=True)
    t.add_argument("--out", default=str(ROOT / "dist"))
    t.set_defaults(func=cmd_tool)

    args = ap.parse_args()
    args.func(args)


if __name__ == "__main__":
    main()
