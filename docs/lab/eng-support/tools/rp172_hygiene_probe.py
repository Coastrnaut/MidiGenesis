"""RP-172: measure how much tree a whole-root walk visits (read-only).

Usage: python -I rp172_hygiene_probe.py [--root DIR ...] [--out FILE]

Several checkers walk the whole repository root and filter build/, .claude/, out/ only after the walk:
`Path.rglob("CMakeLists.txt")` in scripts/threat_check.py (twice), scripts/arch_check.py and
scripts/guide_facts_check.py, and `file(GLOB_RECURSE "${ROOT}/CMakeLists.txt" ...)` in
tests/cmake/repo_hygiene_test.cmake (a recursive glob descends the whole directory of each pattern). For each root this
tool counts directories and files per top-level entry with os.scandir (no file contents are read), times one
`rglob("CMakeLists.txt")` per top-level entry, and counts `git ls-files` entries and their total bytes (the
hygiene secret scan reads every tracked file). Default roots: this worktree and the shared checkout
(C:/GIT/MidiGenesis), both read-only. Output: JSON to --out (default out/eng-support/rp172/tree_probe.json).

Note 2026-12-05: the three Python checkers named above were ported to C++ (MG-848, MG-849); the probe itself
only walks directories and still runs. Map: docs/lab/process/cpp-tooling-renames.md.
"""
from __future__ import annotations

import argparse
import json
import os
import subprocess
import sys
import time
from pathlib import Path

HERE = Path(__file__).resolve()
WORKTREE = HERE.parents[4]


def count_tree(top: Path) -> tuple[int, int]:
    dirs = files = 0
    stack = [top]
    while stack:
        d = stack.pop()
        try:
            with os.scandir(d) as it:
                for e in it:
                    try:
                        if e.is_dir(follow_symlinks=False):
                            dirs += 1
                            stack.append(Path(e.path))
                        else:
                            files += 1
                    except OSError:
                        pass
        except OSError:
            pass
    return dirs, files


def probe(root: Path) -> dict:
    res = {"root": str(root), "top": {}}
    for e in sorted(root.iterdir(), key=lambda p: p.name):
        if not e.is_dir():
            continue
        t0 = time.perf_counter()
        d, f = count_tree(e)
        t1 = time.perf_counter()
        n_cm = sum(1 for _ in e.rglob("CMakeLists.txt"))
        t2 = time.perf_counter()
        res["top"][e.name] = {"dirs": d, "files": f, "scan_s": round(t1 - t0, 2), "rglob_cmakelists_s": round(t2 - t1, 2),
                              "cmakelists": n_cm}
        print(root.name, e.name, res["top"][e.name], flush=True)
    excl = (".claude", "build", "out", ".git")
    res["total_entries"] = sum(v["dirs"] + v["files"] for v in res["top"].values())
    res["excluded_entries"] = sum(v["dirs"] + v["files"] for k, v in res["top"].items() if k in excl)
    res["rglob_total_s"] = round(sum(v["rglob_cmakelists_s"] for v in res["top"].values()), 2)
    res["rglob_excluded_s"] = round(sum(v["rglob_cmakelists_s"] for k, v in res["top"].items() if k in excl), 2)
    try:
        ls = subprocess.run(["git", "-C", str(root), "-c", "core.quotepath=off", "ls-files", "-z"], capture_output=True,
                            timeout=300).stdout.decode("utf-8", "replace").split("\0")
        ls = [p for p in ls if p]
        size = 0
        for p in ls:
            try:
                size += (root / p).stat().st_size
            except OSError:
                pass
        res["tracked_files"] = len(ls)
        res["tracked_bytes"] = size
        tops = {}
        for p in ls:
            k = p.split("/", 2)
            k = "/".join(k[:2]) if k[0] in ("docs", ".autonomy") and len(k) > 2 else k[0]
            tops[k] = tops.get(k, 0) + 1
        res["tracked_by_top"] = dict(sorted(tops.items(), key=lambda kv: -kv[1])[:12])
    except (OSError, subprocess.SubprocessError) as exc:
        res["tracked_error"] = str(exc)
    return res


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--root", action="append")
    ap.add_argument("--out", default=str(WORKTREE / "out" / "eng-support" / "rp172" / "tree_probe.json"))
    opts = ap.parse_args()
    roots = [Path(r) for r in (opts.root or [str(WORKTREE), "C:/GIT/MidiGenesis"])]
    out = [probe(r.resolve()) for r in roots if r.is_dir()]
    Path(opts.out).parent.mkdir(parents=True, exist_ok=True)
    Path(opts.out).write_text(json.dumps(out, indent=1), encoding="utf-8")
    return 0


if __name__ == "__main__":
    sys.exit(main())
