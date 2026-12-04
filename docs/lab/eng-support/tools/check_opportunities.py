"""RP-177 deliverable checker (standard library only; run with `python -I`).

Usage:
  python -I docs/lab/eng-support/tools/check_opportunities.py [merged.md]
  python -I docs/lab/eng-support/tools/check_opportunities.py --theme docs/lab/eng-support/opportunities-a.md
  python -I docs/lab/eng-support/tools/check_opportunities.py --self-test

Default mode checks the merged file docs/lab/eng-support/opportunities.md (entries `## OPP-NN`).
`--theme <file>` checks a theme file (entries `## <X>-NN`, X in A-D).
Rules follow specs/rp-177-engineering-opportunities/contracts/opportunity-entry.md and tasks.md T002.
Exit 0 on pass, 1 on failure; counts are always printed.
"""

from __future__ import annotations

import argparse
import json
import re
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[4]
DEFAULT_MERGED = Path("docs/lab/eng-support/opportunities.md")
LEDGER_PROPOSAL = Path("docs/lab/round6/ledger-proposal.json")

THEME_KEYS = ["Theme", "Novelty", "Sources", "Code gap", "Change", "Acceptance test", "Size", "Placement",
              "Dedup", "Constraints", "Risks"]
MERGED_KEYS = THEME_KEYS + ["From", "Score"]

THEME_MIN_ENTRIES = 4
MERGED_MIN_NEW = 12
HANDOFF_TASKS = 8
MAX_QUOTE_WORDS = 15  # quotes must have fewer words than this

THEME_HEAD = re.compile(r"^## ([A-D])-(\d{2})\b")
MERGED_HEAD = re.compile(r"^## OPP-(\d{2})\b")
BULLET = re.compile(r"^- ([A-Za-z][A-Za-z ]*?):\s*(.*)$")
SUB_BULLET = re.compile(r"^\s{2,}- (.*)$")
R6_ID = re.compile(r"\bR6-(\d{3})\b")
QUOTE = re.compile(r"\"([^\"\n]+)\"|“([^”\n]+)”")
PATH_LINE = re.compile(r"`([^`\s:]+(?:/[^`\s:]+)*\.[A-Za-z0-9_]+):(\d+)(?:-(\d+))?`")
CODE_SPAN = re.compile(r"`[^`\n]*`")
SIZE = re.compile(r"^(S|M|L)\b(.*)$")
PARTS = re.compile(r"parts:\s*[^)\s]", re.IGNORECASE)
SCORE_NUM = re.compile(r"(-?\d+(?:\.\d+)?)")
CONSTRAINT = re.compile(r"\bC([1-6])\s+ok\b")


class Entry:
    def __init__(self, ident: str, line: int):
        self.ident = ident
        self.line = line
        self.fields: dict[str, str] = {}
        self.sources: list[str] = []


def parse_entries(lines: list[str], head: re.Pattern) -> list[Entry]:
    entries: list[Entry] = []
    cur: Entry | None = None
    in_sources = False
    last_key: str | None = None
    for no, raw in enumerate(lines, 1):
        line = raw.rstrip("\n")
        if line.startswith("#"):
            m = head.match(line)
            cur = Entry(line[3:].split()[0], no) if m else None
            if cur:
                entries.append(cur)
            in_sources = False
            last_key = None
            continue
        if cur is None:
            continue
        b = BULLET.match(line)
        if b:
            key, val = b.group(1).strip(), b.group(2).strip()
            last_key = key if key not in cur.fields else None
            cur.fields.setdefault(key, val)
            in_sources = key == "Sources"
            continue
        s = SUB_BULLET.match(line)
        if s and in_sources:
            cur.sources.append(s.group(1).strip())
            continue
        if line.startswith(" ") and line.strip() and last_key and not in_sources:
            # Wrapped continuation of a single-line field.
            cur.fields[last_key] = cur.fields[last_key] + " " + line.strip()
            continue
        if line.strip() and not line.startswith(" "):
            in_sources = False
            last_key = None
    return entries


def load_r6_ids(root: Path) -> set[str]:
    p = root / LEDGER_PROPOSAL
    data = json.loads(p.read_text(encoding="utf-8"))
    ids: set[str] = set()
    for feat in data.get("features", []):
        for k in ("id", "r6_id", "placeholder_id"):
            v = feat.get(k) if isinstance(feat, dict) else None
            if isinstance(v, str) and R6_ID.fullmatch(v):
                ids.add(v)
    if not ids:  # fall back to every R6 id mentioned in the proposal
        ids = {"R6-" + m for m in R6_ID.findall(p.read_text(encoding="utf-8"))}
    return ids


def count_lines(path: Path) -> int:
    with path.open("rb") as fh:
        data = fh.read()
    n = data.count(b"\n")
    if data and not data.endswith(b"\n"):
        n += 1
    return n


def check_text(text: str, mode: str, root: Path) -> tuple[list[str], dict[str, int]]:
    fails: list[str] = []
    lines = text.splitlines()
    head = MERGED_HEAD if mode == "merged" else THEME_HEAD
    keys = MERGED_KEYS if mode == "merged" else THEME_KEYS
    entries = parse_entries(lines, head)
    counts = {"entries": len(entries), "new_entries": 0, "source_lines": 0, "quotes": 0, "r6_refs": 0,
              "path_refs": 0}

    # Entry-level rules.
    scores: list[tuple[str, float]] = []
    for e in entries:
        where = f"{e.ident} (line {e.line})"
        for k in keys:
            if k == "Sources":
                if "Sources" not in e.fields:
                    fails.append(f"{where}: missing key Sources")
                continue
            if not e.fields.get(k):
                fails.append(f"{where}: missing or empty key {k}")
        # Sources: >= 2 lines, non-empty locator, distinct work keys.
        counts["source_lines"] += len(e.sources)
        good_keys = []
        for s in e.sources:
            parts = [p.strip() for p in s.split("|")]
            if len(parts) < 2 or not parts[0] or not parts[1]:
                fails.append(f"{where}: source line without work key or locator: {s[:60]}")
                continue
            good_keys.append(parts[0])
        if len(set(good_keys)) < 2:
            fails.append(f"{where}: needs >= 2 source lines with distinct work keys (has {len(set(good_keys))})")
        # Code gap: backticked path:line or absent: note.
        gap = e.fields.get("Code gap", "")
        if gap and not PATH_LINE.search(gap) and "absent:" not in gap:
            fails.append(f"{where}: Code gap has neither `path:line` nor an absent: note")
        # Size.
        size = e.fields.get("Size", "")
        if size:
            m = SIZE.match(size)
            if not m:
                fails.append(f"{where}: Size must be S, M or L (got {size[:20]!r})")
            elif m.group(1) == "L" and not PARTS.search(size):
                fails.append(f"{where}: Size L must list parts")
        # Constraints C1..C6 ok.
        cons = e.fields.get("Constraints", "")
        if cons:
            okset = set(CONSTRAINT.findall(cons))
            missing = [f"C{i}" for i in range(1, 7) if str(i) not in okset]
            if missing:
                fails.append(f"{where}: Constraints lacks 'ok' for {', '.join(missing)}")
        placement = e.fields.get("Placement", "")
        if placement and not placement.lower().startswith("strengthens"):
            counts["new_entries"] += 1
        if mode == "merged" and e.fields.get("Score"):
            m = SCORE_NUM.search(e.fields["Score"])
            if not m:
                fails.append(f"{where}: Score has no number")
            else:
                scores.append((e.ident, float(m.group(1))))

    # File-level rules.
    if mode == "theme":
        if len(entries) < THEME_MIN_ENTRIES:
            fails.append(f"theme file has {len(entries)} candidates, needs >= {THEME_MIN_ENTRIES}")
    else:
        if counts["new_entries"] < MERGED_MIN_NEW:
            fails.append(f"{counts['new_entries']} entries not placed as strengthens, needs >= {MERGED_MIN_NEW}")
        for (a, sa), (b, sb) in zip(scores, scores[1:]):
            if sb > sa:
                fails.append(f"score order: {b} ({sb}) ranks below {a} ({sa})")
        handoff = None
        for i, line in enumerate(lines):
            if line.startswith("## ") and "engineering handoff" in line.lower():
                handoff = i
                break
        if handoff is None:
            fails.append("missing '## Engineering handoff' section")
        else:
            tasks = 0
            for line in lines[handoff + 1:]:
                if line.startswith("## ") or line.startswith("# "):
                    break
                if re.search(r"\bTask:", line):
                    tasks += 1
            counts["handoff_tasks"] = tasks
            if tasks != HANDOFF_TASKS:
                fails.append(f"handoff section has {tasks} Task: lines, needs exactly {HANDOFF_TASKS}")

    # Quotes (outside code spans): fewer than 15 words.
    for no, line in enumerate(lines, 1):
        for m in QUOTE.finditer(CODE_SPAN.sub("", line)):
            q = m.group(1) or m.group(2)
            counts["quotes"] += 1
            if len(q.split()) >= MAX_QUOTE_WORDS:
                fails.append(f"line {no}: quote has {len(q.split())} words (must be < {MAX_QUOTE_WORDS})")

    # R6 ids must exist.
    try:
        r6 = load_r6_ids(root)
    except (OSError, ValueError) as exc:
        r6 = None
        fails.append(f"cannot read {LEDGER_PROPOSAL}: {exc}")
    for no, line in enumerate(lines, 1):
        for m in R6_ID.finditer(line):
            counts["r6_refs"] += 1
            rid = "R6-" + m.group(1)
            if r6 is not None and rid not in r6:
                fails.append(f"line {no}: {rid} not in {LEDGER_PROPOSAL.as_posix()}")

    # Backticked path:line must exist with at least that many lines.
    for no, line in enumerate(lines, 1):
        for m in PATH_LINE.finditer(line):
            counts["path_refs"] += 1
            rel, a, b = m.group(1), int(m.group(2)), m.group(3)
            need = max(a, int(b)) if b else a
            p = root / rel
            if not p.is_file():
                fails.append(f"line {no}: {rel} does not exist in the tree")
                continue
            have = count_lines(p)
            if have < need:
                fails.append(f"line {no}: {rel} has {have} lines, cited line {need}")
    return fails, counts


def run(path: Path, mode: str, root: Path) -> int:
    if not path.is_file():
        print(f"FAIL: {path} not found")
        return 1
    fails, counts = check_text(path.read_text(encoding="utf-8"), mode, root)
    print(f"{mode} {path.as_posix()}: " + ", ".join(f"{k}={v}" for k, v in counts.items())
          + f", failures={len(fails)}")
    for f in fails:
        print("FAIL: " + f)
    print("PASS" if not fails else "FAILED")
    return 0 if not fails else 1


# ---------------------------------------------------------------- self-test

def _entry(ident: str, mode: str, **over: str) -> str:
    f = {
        "Theme": "A",
        "Novelty": "nearest R6-001; not in the read literature",
        "Code gap": "`src/x.cpp:3` (67611a81) - gap",
        "Change": "add a thing",
        "Acceptance test": "ctest passes; metric >= 0.5",
        "Size": "M",
        "Placement": "Round 7 backlog proposal",
        "Dedup": "inspected R6-001 -> new",
        "Constraints": "C1 ok (x); C2 ok; C3 ok; C4 ok; C5 ok; C6 ok",
        "Risks": "may be slow",
        "From": "A-01",
        "Score": "4.0",
    }
    f.update(over)
    srcs = over.get("_sources", "  - key1 | sec 2 | cache/a | counted | \"short quote here\"\n"
                                "  - key2 | table 1 | cache/b | open\n")
    out = [f"## {ident} title", ""]
    for k in (MERGED_KEYS if mode == "merged" else THEME_KEYS):
        if k == "Sources":
            out.append("- Sources:")
            out.append(srcs.rstrip("\n"))
            continue
        if f.get(k) is None:
            continue
        out.append(f"- {k}: {f[k]}")
    return "\n".join(out) + "\n\n"


def _theme(n: int = 4, **over: str) -> str:
    body = "# RP-177 opportunities, theme A\n\n"
    for i in range(1, n + 1):
        body += _entry(f"A-{i:02d}", "theme", **(over if i == 1 else {}))
    return body


def _merged(n: int = 12, tasks: int = 8, scores: list[float] | None = None, **over: str) -> str:
    scores = scores or [10.0 - i * 0.1 for i in range(n)]
    body = "# RP-177 merged\n\n## Summary\n\n## Ranked directions\n\n"
    for i in range(1, n + 1):
        o = dict(over) if i == 1 else {}
        o.setdefault("Score", f"{scores[i - 1]:.2f}")
        body += _entry(f"OPP-{i:02d}", "merged", **o)
    body += "## Engineering handoff\n\n" + "".join(f"{i}. Task: brief {i}\n" for i in range(1, tasks + 1))
    return body


def self_test() -> int:
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        (root / "docs/lab/round6").mkdir(parents=True)
        (root / LEDGER_PROPOSAL).write_text(json.dumps({"features": [{"id": "R6-001"}, {"id": "R6-002"}]}),
                                            encoding="utf-8")
        (root / "src").mkdir()
        (root / "src/x.cpp").write_text("a\nb\nc\nd\n", encoding="utf-8")

        long_q = "\"" + " ".join(["word"] * 15) + "\""
        cases = [
            # (name, mode, text, expect_pass, expected failure substring)
            ("good theme", "theme", _theme(), True, ""),
            ("good merged", "merged", _merged(), True, ""),
            ("good absent gap + L parts", "theme",
             _theme(**{"Code gap": "absent: grep -rn foo src", "Size": "L (parts: a <= 3 h; b <= 3 h)"}), True, ""),
            ("missing key", "theme", _theme(Risks=None), False, "missing or empty key Risks"),
            ("merged missing Score", "merged", _merged(Score=""), False, "missing or empty key Score"),
            ("one source", "theme", _theme(_sources="  - key1 | sec 2 | cache/a | counted\n"), False,
             "distinct work keys"),
            ("duplicate work keys", "theme",
             _theme(_sources="  - key1 | sec 2 | a | counted\n  - key1 | sec 3 | a | counted\n"), False,
             "distinct work keys"),
            ("empty locator", "theme",
             _theme(_sources="  - key1 |  | a | counted\n  - key2 | sec 1 | b | open\n"), False,
             "without work key or locator"),
            ("long quote", "theme", _theme(Change=f"use {long_q}"), False, "quote has 15 words"),
            ("unknown R6", "theme", _theme(Dedup="inspected R6-999 -> new"), False, "R6-999 not in"),
            ("missing path", "theme", _theme(**{"Code gap": "`src/nope.cpp:1` - gap"}), False, "does not exist"),
            ("line past end", "theme", _theme(**{"Code gap": "`src/x.cpp:9` - gap"}), False, "cited line 9"),
            ("gap without path or absent", "theme", _theme(**{"Code gap": "somewhere in src"}), False,
             "neither `path:line`"),
            ("bad size", "theme", _theme(Size="XL"), False, "Size must be S, M or L"),
            ("L without parts", "theme", _theme(Size="L"), False, "Size L must list parts"),
            ("constraint not ok", "theme", _theme(Constraints="C1 ok; C2 ok; C3 ok; C4 ok; C5 ok"), False,
             "lacks 'ok' for C6"),
            ("wrapped constraints line", "theme", _theme(Constraints="C1 ok; C2 ok; C3 ok; C4 ok; C5 ok;\n  C6 ok"), True,
             ""),
            ("too few theme entries", "theme", _theme(n=3), False, "needs >= 4"),
            ("too few new entries", "merged", _merged(n=11), False, "needs >= 12"),
            ("strengthens not counted", "merged", _merged(Placement="strengthens R6-002"), False, "needs >= 12"),
            ("score order", "merged", _merged(scores=[9.0, 9.5] + [8.0 - i * 0.1 for i in range(10)]), False,
             "score order"),
            ("handoff task count", "merged", _merged(tasks=7), False, "7 Task: lines"),
        ]
        bad = 0
        for name, mode, text, expect_pass, needle in cases:
            fails, _ = check_text(text, mode, root)
            ok = (not fails) if expect_pass else any(needle in f for f in fails)
            if not ok:
                bad += 1
                print(f"SELF-TEST FAIL: {name}: expected {'pass' if expect_pass else needle!r}, got {fails}")
        print(f"self-test: {len(cases)} cases, {len(cases) - bad} ok, {bad} failed")
        return 0 if bad == 0 else 1


def main(argv: list[str]) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("file", nargs="?", help="merged file (default docs/lab/eng-support/opportunities.md)")
    ap.add_argument("--theme", metavar="FILE", help="check a theme file instead")
    ap.add_argument("--self-test", action="store_true", help="run inline good/bad fixtures")
    ap.add_argument("--root", default=str(ROOT), help="repository root (default: derived from script path)")
    a = ap.parse_args(argv)
    if a.self_test:
        return self_test()
    root = Path(a.root)
    if a.theme:
        p = Path(a.theme)
        return run(p if p.is_absolute() else root / p, "theme", root)
    p = Path(a.file) if a.file else DEFAULT_MERGED
    return run(p if p.is_absolute() else root / p, "merged", root)


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
