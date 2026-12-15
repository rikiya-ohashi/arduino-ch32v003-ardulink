#!/usr/bin/env python3
"""リリースするプラットフォームのバージョン文字列を出力する。

- タグ vX.Y.Z のビルド      -> X.Y.Z  (platform.txt の version と一致しなければエラー)
- それ以外 (main, PR など)  -> <platform.txt の version>-dev.<GITHUB_RUN_NUMBER>

usage: python3 scripts/version.py [--ref refs/tags/v0.1.0]
"""
import argparse
import os
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SEMVER = re.compile(r"^\d+\.\d+\.\d+(?:-[0-9A-Za-z.-]+)?$")


def platform_version() -> str:
    text = (ROOT / "platform" / "platform.txt").read_text(encoding="utf-8")
    m = re.search(r"^version=(\S+)\s*$", text, re.MULTILINE)
    if not m:
        sys.exit("version= not found in platform/platform.txt")
    return m.group(1)


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--ref", default=os.environ.get("GITHUB_REF", ""))
    args = ap.parse_args()

    base = platform_version()
    if args.ref.startswith("refs/tags/v"):
        version = args.ref[len("refs/tags/v"):]
        if not SEMVER.match(version):
            sys.exit(f"tag {args.ref!r} is not vMAJOR.MINOR.PATCH")
        core = version.split("-", 1)[0]
        if core != base.split("-", 1)[0]:
            sys.exit(f"tag version {version} does not match platform.txt version {base}; "
                     "update platform/platform.txt before tagging")
    else:
        version = f"{base}-dev.{os.environ.get('GITHUB_RUN_NUMBER', '0')}"
    print(version)


if __name__ == "__main__":
    main()
