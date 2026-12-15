#!/usr/bin/env python3
"""package_ardulink-ch32_index.json を生成する。

dist/ にあるアーカイブ (package.py の出力) の SHA-256 とサイズを計算し、
index-config.json の情報と合わせてボードマネージャ用インデックスを作る。
--existing を渡すと既存インデックスにマージする (同じバージョンは置き換え)。

usage:
  python3 scripts/gen_index.py --version 0.1.0 \
      --base-url https://github.com/OWNER/REPO/releases/download/v0.1.0/ \
      --repo OWNER/REPO [--dist dist] [--existing old.json] --output out.json
"""
import argparse
import hashlib
import json
import re
import sys
import urllib.request
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
USER_AGENT = "ardulink-ch32-index-generator"


def sha256_file(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def remote_size(url: str, expected_sha256: str = "") -> int:
    """HEAD で Content-Length を取得。取れなければダウンロードして数える (SHA-256 も照合)。"""
    req = urllib.request.Request(url, method="HEAD", headers={"User-Agent": USER_AGENT})
    try:
        with urllib.request.urlopen(req, timeout=60) as resp:
            length = resp.headers.get("Content-Length")
            if length and int(length) > 0:
                return int(length)
    except Exception as exc:  # noqa: BLE001
        print(f"  HEAD failed for {url}: {exc}; downloading", file=sys.stderr)
    req = urllib.request.Request(url, headers={"User-Agent": USER_AGENT})
    h = hashlib.sha256()
    size = 0
    with urllib.request.urlopen(req, timeout=600) as resp:
        for chunk in iter(lambda: resp.read(1 << 20), b""):
            h.update(chunk)
            size += len(chunk)
    if expected_sha256 and h.hexdigest() != expected_sha256.lower():
        sys.exit(f"SHA-256 mismatch for {url}: {h.hexdigest()} != {expected_sha256}")
    return size


def subst(value, repo: str):
    if isinstance(value, str):
        return value.replace("{repo}", repo)
    if isinstance(value, dict):
        return {k: subst(v, repo) for k, v in value.items() if not k.startswith("_")}
    if isinstance(value, list):
        return [subst(v, repo) for v in value]
    return value


def version_key(version: str):
    """semver 風の比較キー (0.1.0-dev.3 < 0.1.0)。"""
    core, _, pre = version.partition("-")
    nums = [int(x) if x.isdigit() else 0 for x in core.split(".")]
    pre_parts = []
    for p in pre.split(".") if pre else []:
        pre_parts.append((0, int(p), "") if p.isdigit() else (1, 0, p))
    return (nums, 0 if pre else 1, pre_parts)


def build_tools(cfg: dict, dist: Path, base_url: str):
    tools = []
    # 外部配布のコンパイラ (xPack)
    gcc = cfg["tools"]["riscv-none-elf-gcc"]
    systems = []
    size_cache = {}
    for s in gcc["systems"]:
        url = s["url"]
        if url not in size_cache:
            size_cache[url] = int(s["size"]) if "size" in s else remote_size(url, s["sha256"])
            print(f"  {url.rsplit('/', 1)[-1]}: {size_cache[url]} bytes", file=sys.stderr)
        systems.append({
            "host": s["host"],
            "url": url,
            "archiveFileName": url.rsplit("/", 1)[-1],
            "checksum": "SHA-256:" + s["sha256"].lower(),
            "size": str(size_cache[url]),
        })
    tools.append({"name": "riscv-none-elf-gcc", "version": gcc["version"], "systems": systems})

    # CI でビルドした minichlink
    mcl = cfg["tools"]["minichlink"]
    optional = set(mcl.get("optionalHosts", []))
    systems = []
    for host, tag in mcl["hosts"].items():
        candidates = [dist / f"minichlink-{mcl['version']}-{tag}{ext}" for ext in (".tar.gz", ".zip")]
        archive = next((c for c in candidates if c.is_file()), None)
        if archive is None:
            if host not in optional:
                sys.exit(f"minichlink archive for {host} not found: {candidates[0].name} / .zip")
            print(f"  warning: no minichlink archive for {host} ({tag}); host skipped", file=sys.stderr)
            continue
        systems.append({
            "host": host,
            "url": base_url + archive.name,
            "archiveFileName": archive.name,
            "checksum": "SHA-256:" + sha256_file(archive),
            "size": str(archive.stat().st_size),
        })
    if not systems:
        sys.exit("no minichlink archives found in " + str(dist))
    tools.append({"name": "minichlink", "version": mcl["version"], "systems": systems})
    return tools


def build_platform(cfg: dict, dist: Path, base_url: str, version: str, repo: str, packager: str):
    pcfg = cfg["platform"]
    archive = dist / f"{pcfg['archivePrefix']}-{version}.tar.gz"
    if not archive.is_file():
        sys.exit(f"platform archive not found: {archive}")
    deps = [{"packager": packager, "name": name, "version": t["version"]}
            for name, t in cfg["tools"].items()]
    deps += [dict(d) for d in pcfg.get("externalToolsDependencies", [])]
    return {
        "name": pcfg["name"],
        "architecture": pcfg["architecture"],
        "version": version,
        "category": pcfg.get("category", "Contributed"),
        "url": base_url + archive.name,
        "archiveFileName": archive.name,
        "checksum": "SHA-256:" + sha256_file(archive),
        "size": str(archive.stat().st_size),
        "help": subst(pcfg.get("help", {}), repo),
        "boards": [dict(b) for b in pcfg["boards"]],
        "toolsDependencies": deps,
    }


def merge(existing: dict, package: dict) -> dict:
    """既存インデックスに今回の platform / tools を追加 (同じ版は置き換え)。"""
    old_pkg = next((p for p in existing.get("packages", []) if p.get("name") == package["name"]), None)
    if old_pkg is None:
        return {"packages": [package]}
    new_platform = package["platforms"][0]
    platforms = [p for p in old_pkg.get("platforms", [])
                 if not (p.get("architecture") == new_platform["architecture"]
                         and p.get("version") == new_platform["version"])]
    platforms.append(new_platform)
    platforms.sort(key=lambda p: version_key(p["version"]))

    tools = list(old_pkg.get("tools", []))
    for t in package["tools"]:
        tools = [o for o in tools if not (o.get("name") == t["name"] and o.get("version") == t["version"])]
        tools.append(t)
    tools.sort(key=lambda t: (t["name"], version_key(t["version"])))

    merged = dict(package)
    merged["platforms"] = platforms
    merged["tools"] = tools
    others = [p for p in existing["packages"] if p.get("name") != package["name"]]
    return {"packages": others + [merged]}


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--config", default=str(ROOT / "index-config.json"))
    ap.add_argument("--dist", default=str(ROOT / "dist"))
    ap.add_argument("--version", required=True)
    ap.add_argument("--base-url", required=True, help="アーカイブの置き場所 (末尾 / 付き)")
    ap.add_argument("--repo", required=True, help="OWNER/REPO (websiteURL / help 用)")
    ap.add_argument("--existing", help="マージ元の既存インデックス (無ければ新規作成)")
    ap.add_argument("--output", required=True)
    args = ap.parse_args()

    if not re.match(r"^\d+\.\d+\.\d+(?:-[0-9A-Za-z.-]+)?$", args.version):
        sys.exit(f"invalid version: {args.version}")
    base_url = args.base_url if args.base_url.endswith("/") else args.base_url + "/"
    cfg = json.loads(Path(args.config).read_text(encoding="utf-8"))
    dist = Path(args.dist)
    pkg_cfg = subst(cfg["package"], args.repo)
    packager = pkg_cfg["name"]

    package = dict(pkg_cfg)
    package["platforms"] = [build_platform(cfg, dist, base_url, args.version, args.repo, packager)]
    package["tools"] = build_tools(cfg, dist, base_url)

    index = {"packages": [package]}
    if args.existing and Path(args.existing).is_file():
        index = merge(json.loads(Path(args.existing).read_text(encoding="utf-8")), package)

    out = Path(args.output)
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(json.dumps(index, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    print(out)


if __name__ == "__main__":
    main()
