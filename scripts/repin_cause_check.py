#!/usr/bin/env python3
"""Every fixture re-pin states its cause (MG-651, RP-170 P4). Standard library only; run with python -I.

    python -I scripts/repin_cause_check.py --range A..B [--repo DIR] [--json]

A re-pin event is a modification (status M) of an existing fixture-class file in a non-merge commit. Fixture class:
files under tests/fixtures/, *oracle*.json, names containing "sha256", regression/library_*.txt, corpus.json, and test
sources (tracked files under tests/ outside tests/fixtures/) whose changed non-comment lines differ only in 16+ digit
hex literals. Each event needs one cause:
  product  the same commit changes src/**, include/** or a CMake file outside tests/;
  trailer  a message line "Re-pin-cause: <MG-n | RP-n | 7-40 hex commit sha>" (any other value is malformed);
  reason   the commit adds a reason entry to that fixture: a "reason" key ("reason": ...) or a line starting with
           "reason:" / "reason=" (optionally after # or //), as corpus.json and the library_vN.txt headers do;
           prose that merely contains the word does not count.
Additions, deletions, renames and merge commits are not events. Exit 0: every event has a cause; 1: violations, one
line each "repin: <sha12> <path>: no cause"; 2: usage error (bad range, not a git repository). Offline, read-only.
"""
import argparse
import json
import re
import subprocess
import sys
from pathlib import PurePosixPath

CAUSE_LINE = re.compile(r"^Re-pin-cause:[ \t]*(.*?)[ \t]*$", re.M)
CAUSE_VALUE = re.compile(r"^(MG-\d+|RP-\d+|[0-9a-f]{7,40})$")
HEX16 = re.compile(r"[0-9A-Fa-f]{16,}")
# A reason entry: a JSON key "reason" or a "reason:" / "reason=" field at the start of a (comment) line.
REASON = re.compile(r"""(["']reason["']\s*:|^\s*(#|//)?\s*reason\s*[:=])""", re.I)
COMMENT = re.compile(r"^\s*(//|#|/\*|\*|--|;)")


class Usage(Exception):
    pass


def git(repo, *args):
    r = subprocess.run(["git", "-C", repo, "-c", "core.quotepath=off", *args], capture_output=True)
    if r.returncode != 0:
        raise Usage(f"git {' '.join(args)}: {r.stderr.decode('utf-8', 'replace').strip()}")
    return r.stdout.decode("utf-8", "replace")


def is_product(path: str) -> bool:
    name = PurePosixPath(path).name
    if path.startswith(("src/", "include/")):
        return True
    return (name == "CMakeLists.txt" or name.endswith(".cmake") or name == "CMakePresets.json") and \
        not path.startswith("tests/")


def is_fixture_file(path: str) -> bool:
    name = PurePosixPath(path).name
    return (path.startswith("tests/fixtures/") or ("oracle" in name and name.endswith(".json")) or "sha256" in name
            or re.search(r"(^|/)regression/library_[^/]*\.txt$", path) is not None or name == "corpus.json")


def diff_lines(repo, sha, path):
    out = git(repo, "show", "--format=", "--unified=0", "--no-color", sha, "--", path)
    removed, added = [], []
    for line in out.splitlines():
        if line.startswith(("---", "+++")):
            continue
        if line.startswith("-"):
            removed.append(line[1:])
        elif line.startswith("+"):
            added.append(line[1:])
    return removed, added


def hex_only_change(removed, added) -> bool:
    """True when every changed non-comment line differs only in 16+ digit hex literals (strict RP-170 rule)."""
    r = [x for x in removed if not COMMENT.match(x)]
    a = [x for x in added if not COMMENT.match(x)]
    if not r or not a or len(r) != len(a):
        return False
    if not all(HEX16.search(x) for x in r + a):
        return False
    return sorted(HEX16.sub("#", x) for x in r) == sorted(HEX16.sub("#", x) for x in a)


def events(repo, rev_range):
    shas = git(repo, "rev-list", "--reverse", "--no-merges", rev_range).split()
    for sha in shas:
        status = git(repo, "diff-tree", "--no-commit-id", "-r", "--name-status", "--no-renames", "--root", sha)
        changes = [line.split("\t", 1) for line in status.splitlines() if "\t" in line]
        paths = [p for _, p in changes]
        message = git(repo, "log", "-1", "--format=%B", sha)
        trailers = [m.group(1) for m in CAUSE_LINE.finditer(message)]
        trailer_ok = any(CAUSE_VALUE.match(v) for v in trailers)
        product = any(is_product(p) for p in paths)
        for st, path in changes:
            if st != "M":
                continue
            candidate = is_fixture_file(path)
            removed = added = None
            if not candidate and path.startswith("tests/"):
                removed, added = diff_lines(repo, sha, path)
                candidate = hex_only_change(removed, added)
            if not candidate:
                continue
            if product:
                cause = "product"
            elif trailer_ok:
                cause = "trailer"
            else:
                if added is None:
                    removed, added = diff_lines(repo, sha, path)
                cause = "reason" if any(REASON.search(x) for x in added) else None
            yield {"commit": sha, "path": path, "cause": cause,
                   "malformed_trailer": bool(trailers) and not trailer_ok}


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--range", required=True, help="git revision range, e.g. main..HEAD")
    ap.add_argument("--repo", default=".")
    ap.add_argument("--json", action="store_true")
    try:
        a = ap.parse_args(argv)
    except SystemExit as e:
        return 2 if e.code else 0
    try:
        evs = list(events(a.repo, a.range))
    except Usage as e:
        print(f"repin: usage error: {e}")
        return 2
    bad = [e for e in evs if e["cause"] is None]
    if a.json:
        print(json.dumps({"events": evs, "violations": len(bad)}, indent=2))
    for e in bad:
        hint = " (malformed Re-pin-cause value)" if e["malformed_trailer"] else ""
        print(f"repin: {e['commit'][:12]} {e['path']}: no cause{hint}")
    print(f"repin: {'FAIL' if bad else 'OK'} {len(evs)} re-pin event(s), {len(bad)} without a cause")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
