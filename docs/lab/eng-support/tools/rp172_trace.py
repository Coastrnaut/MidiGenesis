"""RP-172: run one Python check in-process under cProfile plus an audit hook (research tool, read-only).

Usage: python -I rp172_trace.py --name NAME --out-dir DIR [--unittest] -- SCRIPT [ARGS...]

Writes DIR/NAME.prof (cProfile), DIR/NAME.trace.json (wall time, exit code, audit counts) and DIR/NAME.out.txt
(captured stdout/stderr of the in-process run). Audit counts: file opens (total, unique, by top-level directory),
subprocess launches (total, git, python, pwsh/powershell, other) with their first argv words, directory listings
(os.scandir/os.listdir) and glob calls. Only the process itself is traced: grandchildren are counted as launches.
With --unittest the SCRIPT is loaded as a unittest module and all its cases run serially in this process, which
replaces the 4-worker split of tests/scripts/mg_unittest_parallel.py so every checker launch is visible.
(That wrapper was removed by MG-969 on 2026-12-07; the description records RP-172's measurement setup.)
"""
from __future__ import annotations

import argparse
import collections
import contextlib
import cProfile
import io
import json
import os
import runpy
import sys
import time
from pathlib import Path


def main() -> int:
    if "--" not in sys.argv:
        print(__doc__)
        return 2
    cut = sys.argv.index("--")
    ap = argparse.ArgumentParser()
    ap.add_argument("--name", required=True)
    ap.add_argument("--out-dir", required=True)
    ap.add_argument("--unittest", action="store_true")
    ap.add_argument("--repo", default=str(Path(__file__).resolve().parents[4]))
    opts = ap.parse_args(sys.argv[1:cut])
    target = Path(sys.argv[cut + 1]).resolve()
    args = sys.argv[cut + 2:]
    out_dir = Path(opts.out_dir)
    out_dir.mkdir(parents=True, exist_ok=True)
    repo = Path(opts.repo).resolve()

    opens: collections.Counter[str] = collections.Counter()
    launches: list[list[str]] = []
    listings = collections.Counter()
    globs = 0
    active = [True]

    def rel_top(p: str) -> str:
        try:
            r = Path(p).resolve().relative_to(repo)
        except Exception:
            return "<outside repo>"
        parts = r.parts
        if not parts:
            return "."
        if parts[0] in ("docs", "tests", ".autonomy") and len(parts) > 2:
            return "/".join(parts[:2])
        return parts[0]

    def hook(event: str, eargs):
        nonlocal globs
        if not active[0]:
            return
        if event == "open":
            path = eargs[0]
            if isinstance(path, (str, bytes, os.PathLike)) and not isinstance(path, int):
                opens[os.fsdecode(path)] += 1
        elif event == "subprocess.Popen":
            argv = eargs[1]
            if isinstance(argv, (str, bytes)):
                # On Windows the audit event carries the command line already joined by list2cmdline.
                argv = os.fsdecode(argv).replace('"', "").split()
            launches.append([os.fsdecode(a) if isinstance(a, (bytes, os.PathLike)) else str(a) for a in (argv or [])])
        elif event in ("os.scandir", "os.listdir"):
            listings[rel_top(os.fsdecode(eargs[0]) if eargs and eargs[0] is not None else ".")] += 1
        elif event.startswith("glob.glob"):
            globs += 1

    sys.addaudithook(hook)
    prof = cProfile.Profile()
    buf = io.StringIO()
    code = 0
    start = time.perf_counter()
    old_argv = sys.argv[:]
    sys.argv = [str(target)] + args
    try:
        with contextlib.redirect_stdout(buf), contextlib.redirect_stderr(buf):
            prof.enable()
            try:
                if opts.unittest:
                    import unittest
                    sys.path.insert(0, str(target.parent))
                    import importlib.util
                    spec = importlib.util.spec_from_file_location(target.stem, target)
                    mod = importlib.util.module_from_spec(spec)
                    sys.modules[target.stem] = mod
                    spec.loader.exec_module(mod)
                    suite = unittest.defaultTestLoader.loadTestsFromModule(mod)
                    res = unittest.TextTestRunner(stream=buf, verbosity=2).run(suite)
                    code = 0 if res.wasSuccessful() else 1
                else:
                    runpy.run_path(str(target), run_name="__main__")
            except SystemExit as exc:
                code = exc.code if isinstance(exc.code, int) else (0 if exc.code is None else 1)
            except BaseException as exc:  # noqa: BLE001 - record any crash as the verdict
                buf.write(f"\nrp172_trace: exception {type(exc).__name__}: {exc}\n")
                code = 99
            finally:
                prof.disable()
    finally:
        sys.argv = old_argv
    wall = time.perf_counter() - start
    active[0] = False
    prof.dump_stats(str(out_dir / f"{opts.name}.prof"))
    (out_dir / f"{opts.name}.out.txt").write_text(buf.getvalue(), encoding="utf-8")

    def kind(argv: list[str]) -> str:
        if not argv:
            return "other"
        exe = Path(argv[0]).name.lower()
        if exe.startswith("git"):
            return "git"
        if exe.startswith("python") or exe == Path(sys.executable).name.lower():
            return "python"
        if exe.startswith(("pwsh", "powershell")):
            return "powershell"
        if exe.startswith("cmake"):
            return "cmake"
        return "other"

    by_kind = collections.Counter(kind(a) for a in launches)
    first_words = collections.Counter(
        " ".join([Path(a[0]).name] + [w for w in a[1:4] if not w.startswith(("C:", "c:", "/"))][:2]) for a in launches if a)
    by_dir = collections.Counter()
    for p, n in opens.items():
        by_dir[rel_top(p)] += n
    trace = {
        "name": opts.name, "target": str(target), "args": args, "unittest": opts.unittest,
        "wall_s": round(wall, 2), "exit_code": code,
        "opens_total": sum(opens.values()), "opens_unique": len(opens),
        "opens_by_dir": dict(by_dir.most_common(12)),
        "most_reopened": [[p, n] for p, n in opens.most_common(8)],
        "launches_total": len(launches), "launches_by_kind": dict(by_kind),
        "launch_heads": dict(first_words.most_common(10)),
        "listings_total": sum(listings.values()), "listings_by_dir": dict(listings.most_common(8)),
        "globs": globs,
    }
    (out_dir / f"{opts.name}.trace.json").write_text(json.dumps(trace, indent=1), encoding="utf-8")
    print(json.dumps({k: trace[k] for k in ("name", "wall_s", "exit_code", "opens_total", "launches_total",
                                             "listings_total")}))
    return 0


if __name__ == "__main__":
    sys.exit(main())
