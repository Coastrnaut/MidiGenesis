"""RP-172: summarise the plain timings and traced profiles (research tool, reads out/eng-support/rp172/ only).

Usage: python -I docs/lab/eng-support/tools/rp172_report.py [--top 12] [--only NAME]

Prints, per check: RP-166 MG-638 seconds, plain wall seconds and exit code, traced wall seconds, file opens
(total/unique and by directory), launches by kind and their heads, directory listings, and the top cumulative
functions of the cProfile run (repository functions and the builtins that dominate: subprocess waits, reads, regex,
directory walks), with primitive call counts. Writes the same text to out/eng-support/rp172/summary.txt.
"""
from __future__ import annotations

import argparse
import io
import json
import pstats
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parents[4]
OUT = REPO / "out" / "eng-support" / "rp172"
KEYS = ("subprocess", "communicate", "_wait", "WaitForSingleObject", "read_text", "read_bytes", "rglob", "glob",
        "scandir", "listdir", "walk", "re.", "findall", "finditer", "search", "match", "json", "loads", "open")


def top_functions(prof: Path, n: int) -> list[str]:
    st = pstats.Stats(str(prof), stream=io.StringIO())
    rows = []
    for (fname, line, func), (cc, nc, tt, ct, _callers) in st.stats.items():
        rows.append((ct, tt, nc, fname, line, func))
    rows.sort(reverse=True)
    total = max((r[0] for r in rows), default=1.0)
    out = []
    for ct, tt, nc, fname, line, func in rows:
        p = Path(fname)
        try:
            rel = p.resolve().relative_to(REPO).as_posix()
            mine = True
        except (ValueError, OSError):
            rel = p.name if fname not in ("~",) else "builtin"
            mine = False
        if not mine and not any(k in (func + fname) for k in KEYS):
            continue
        if func in ("<module>", "main", "run_path", "_run_module_code", "_run_code") and ct > 0.95 * total:
            continue
        out.append(f"  {ct:8.2f}s cum {tt:7.2f}s own {nc:>9} calls  {rel}:{line} {func}")
        if len(out) >= n:
            break
    return out


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--top", type=int, default=12)
    ap.add_argument("--only", default="")
    opts = ap.parse_args()
    plain = json.loads((OUT / "plain.json").read_text(encoding="utf-8")) if (OUT / "plain.json").exists() else {}
    names = list(plain) or sorted(p.name[: -len(".trace.json")] for p in OUT.glob("*.trace.json"))
    lines = []
    for name in names:
        if opts.only and name not in opts.only.split(","):
            continue
        rec = plain.get(name, {})
        p = rec.get("plain", {})
        lines.append(f"== {name}: MG-638 {rec.get('rp166_s')} s | plain {p.get('wall_s')} s exit {p.get('exit_code')}")
        tj = OUT / f"{name}.trace.json"
        if tj.exists():
            t = json.loads(tj.read_text(encoding="utf-8"))
            lines.append(f"  trace {t['wall_s']} s exit {t['exit_code']}; opens {t['opens_total']} ({t['opens_unique']} unique); "
                         f"launches {t['launches_total']} {t['launches_by_kind']}; listings {t['listings_total']}; globs {t['globs']}")
            lines.append(f"  opens by dir {t['opens_by_dir']}")
            lines.append(f"  most reopened {[(Path(a).name, b) for a, b in t['most_reopened'][:5]]}")
            lines.append(f"  launch heads {t['launch_heads']}")
            lines.append(f"  listings by dir {t['listings_by_dir']}")
        pf = OUT / f"{name}.prof"
        if pf.exists():
            lines += top_functions(pf, opts.top)
    text = "\n".join(lines)
    (OUT / "summary.txt").write_text(text + "\n", encoding="utf-8")
    sys.stdout.buffer.write((text + "\n").encode("utf-8", "replace"))
    return 0


if __name__ == "__main__":
    sys.exit(main())
