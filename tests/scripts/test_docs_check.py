#!/usr/bin/env python3
"""MG-300 negative self-test for scripts/docs_check.py (standard library only, run with `python -I`).

  python -I tests/scripts/test_docs_check.py MIDIGENESIS_EXE

Builds small documentation trees in temporary directories, plants one defect class per tree and requires the
checker to report exactly that class (exit 1); a clean tree must pass (exit 0) and a missing tool must exit 2.
Removed-model terms come from scripts/scope_check.py (never written literally here).
Prints `docs check selftest: all N defects detected` on success.
"""
import hashlib
import importlib.util
import json
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
CHECKER = REPO / "scripts" / "docs_check.py"


def removed_term():
    spec = importlib.util.spec_from_file_location("mg_scope_check", REPO / "scripts" / "scope_check.py")
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod.TERMS[0]


def run(exe, root, only, extra=()):
    r = subprocess.run([sys.executable, "-I", str(CHECKER), "--midigenesis", str(exe), "--root", str(root),
                        "--only", only, *extra], capture_output=True, text=True, timeout=600)
    return r.returncode, r.stdout + r.stderr


def strategy_count(exe):
    """Independent count: number of catalog rows (tab-separated), not the summary line the checker reads."""
    r = subprocess.run([str(exe), "catalog"], capture_output=True, text=True, timeout=120)
    return sum(1 for ln in r.stdout.splitlines() if ln.count("\t") >= 3)


def write(root, rel, text):
    p = root / rel
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_text(text, encoding="utf-8")


def make_sample(exe, root, sha=None, committed_bytes=None):
    args = ["generate", "--preset", "ambient", "--form", "a:4", "--seed", "11", "--out", "{out}"]
    with tempfile.TemporaryDirectory() as tmp:
        out = Path(tmp) / "s.mid"
        subprocess.run([str(exe)] + [str(out) if a == "{out}" else a for a in args], check=True, capture_output=True)
        data = out.read_bytes()
    (root / "docs/samples").mkdir(parents=True, exist_ok=True)
    (root / "docs/samples/s1.mid").write_bytes(committed_bytes if committed_bytes is not None else data)
    samples = [{"id": f"s{i}", "title": "t", "file": "s1.mid", "args": args, "seed": 11,
                "sha256": sha or hashlib.sha256(data).hexdigest(), "bytes": len(data)} for i in range(3)]
    write(root, "docs/samples/samples.json", json.dumps({"schema": "midigenesis.samples", "version": 1, "samples": samples}))


CLEAN_README = """# Clean

See [guide](docs/guides/g.md#second-heading) and [top](#clean) and [web](https://example.invalid/x).

```console mg-verify
$ midigenesis generate --preset ambient --form a:4 --seed 5 --out a.mid
wrote a.mid bars=4 ...
$ midigenesis validate a.mid
# comment lines are ignored
$ midigenesis validate does-not-exist.mid
[exit 3]
```

The catalog has <!--count:strategies-->{n} strategies.
"""
GUIDE = "# Guide\n\n## Second heading\n\n```text\n[not a link](missing.md)\n```\n"


def clean_tree(exe, root):
    write(root, "README.md", CLEAN_README.replace("{n}", str(strategy_count(exe))))
    write(root, "docs/guides/g.md", GUIDE + f"\nThe {removed_term()} engine was removed in round 2.\n")
    for sub, rel in (("examples", "docs/mgl/model-reference.md"), ("coverage", "docs/mgl/coverage-matrix.md")):
        (root / rel).parent.mkdir(parents=True, exist_ok=True)
        subprocess.run([str(exe), "mgl", sub, "--out", str(root / rel)], check=True, capture_output=True)
    make_sample(exe, root)


def main() -> int:
    if len(sys.argv) != 2:
        print(__doc__)
        return 2
    exe = Path(sys.argv[1]).resolve()
    if not CHECKER.is_file():
        print(f"FAIL checker missing: {CHECKER}")
        return 1
    failures, detected = [], 0
    term = removed_term()

    with tempfile.TemporaryDirectory(prefix="mg-docs-self-") as tmp:
        base = Path(tmp) / "clean"
        clean_tree(exe, base)
        code, out = run(exe, base, "examples,counts,generated,models,links,samples")
        if code != 0:
            failures.append(f"clean tree must pass, got exit {code}:\n{out}")

        cases = [
            ("DRIFT", "examples", lambda r: edit(r, "README.md", "wrote a.mid bars=4", "wrote a.mid bars=5")),
            ("EXIT", "examples", lambda r: edit(r, "README.md", "[exit 3]", "[exit 0]")),
            ("FOREIGN", "examples", lambda r: edit(r, "README.md", "$ midigenesis validate a.mid", "$ cmd /c echo hi")),
            ("COUNT", "counts", lambda r: edit(r, "README.md", "-->", "-->1")),
            ("COUNT-KIND", "counts", lambda r: edit(r, "README.md", "count:strategies", "count:widgets")),
            ("GENERATED", "generated", lambda r: append(r, "docs/mgl/coverage-matrix.md", "stale line\n")),
            ("MODEL", "models", lambda r: append(r, "docs/guides/g.md", f"Use the {term} engine for melodies.\n")),
            ("LINK", "links", lambda r: append(r, "docs/guides/g.md", "[gone](nowhere.md)\n")),
            ("ANCHOR", "links", lambda r: edit(r, "README.md", "#second-heading", "#third-heading")),
            ("SAMPLE", "samples", lambda r: make_sample(exe, r, committed_bytes=b"MThd-not-the-sample")),
            ("SAMPLE", "samples", lambda r: make_sample(exe, r, sha="0" * 64)),
        ]
        for i, (cls, only, plant) in enumerate(cases):
            root = Path(tmp) / f"case{i}"
            shutil.copytree(base, root)
            plant(root)
            code, out = run(exe, root, only)
            classes = {ln.split(" ", 1)[0] for ln in out.splitlines() if ln and not ln.startswith("docs check")}
            if code == 1 and cls in classes:
                detected += 1
            else:
                failures.append(f"{cls}: not detected (exit {code}):\n{out}")

        code, out = run(Path(tmp) / "no-such.exe", base, "examples")
        if code == 2:
            detected += 1
        else:
            failures.append(f"missing tool must exit 2, got {code}: {out}")

    for f in failures:
        print("FAIL", f)
    if failures:
        return 1
    print(f"docs check selftest: all {detected} defects detected")
    return 0


def edit(root, rel, old, new):
    p = root / rel
    text = p.read_text(encoding="utf-8")
    assert old in text, (rel, old)
    p.write_text(text.replace(old, new, 1), encoding="utf-8")


def append(root, rel, text):
    p = root / rel
    p.write_text(p.read_text(encoding="utf-8") + text, encoding="utf-8")


if __name__ == "__main__":
    sys.exit(main())
