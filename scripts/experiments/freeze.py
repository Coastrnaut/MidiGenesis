"""Frozen experiment entries: read docs/lab/round6/experiments-r6.md and keep frozen.json (add-only).

  python -I scripts/experiments/freeze.py --check [--root DIR]
  python -I scripts/experiments/freeze.py --write [--root DIR]

frozen.json records the sha256 of every experiment entry and of the claim-table rules. --write adds new entries and
records the rules hash once; it refuses (exit 7) to change a recorded value, and (MG-705) to add an entry whose
frozen n gives power below 0.8 unless it is labelled precision-only with a target half-width. The runner uses the
same functions.
"""
import argparse
import hashlib
import json
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))  # python -I leaves the script directory off sys.path
import stats  # noqa: E402  (MG-705 power gate)

RUNNER_VERSION = "r6-runner/1.0.0"  # part of the reuse key of every run manifest
EXPERIMENTS = "docs/lab/round6/experiments-r6.md"
FROZEN = "scripts/experiments/frozen.json"
RULES = "docs/lab/engineering/rounds/round6/claim-table-rules.md"
SCHEMA = "midigenesis.r6.runner_frozen.v1"
CONFIGURATIONS = ("release", "core-release", "fp-fast-probe")
EXIT_OK, EXIT_USAGE, EXIT_REFUSED = 0, 2, 7
UNITS_FIELD = "Units, sample size and power or precision"

INDEX_ROW = re.compile(r"^\| \[(E\d+)\]\(#e\d+\) \|.*\| `([0-9a-f]{64})` \|\s*$", re.M)
FIELD = re.compile(r"^- \*\*(.+?)\*\*: (.*)$")
ENTRY_ID = re.compile(r"^E\d+$")


def read_text_lf(path: Path) -> str:
    return path.read_bytes().decode("utf-8").replace("\r\n", "\n")


def sha256_text(text: str) -> str:
    return hashlib.sha256(text.encode("utf-8")).hexdigest()


def entry_texts(text: str) -> dict:
    """{Exx: text from its `## Exx` line up to the next `## ` line, trailing newlines removed}."""
    lines = text.split("\n")
    out = {}
    for i, line in enumerate(lines):
        m = re.match(r"^## (E\d+)\s*$", line)
        if m:
            j = i + 1
            while j < len(lines) and not lines[j].startswith("## "):
                j += 1
            out[m.group(1)] = "\n".join(lines[i:j]).rstrip("\n")
    return out


def _list(value):
    v = (value or "").strip()
    return [] if not v or v.lower().startswith("none") else [t.strip() for t in v.split(",") if t.strip()]


class Entry:
    """One experiment entry and the fields the runner records."""

    def __init__(self, eid, text, index_sha):
        f = {}
        for line in text.split("\n"):
            m = FIELD.match(line)
            if m:
                f[m.group(1).strip()] = m.group(2).strip()
        family = (f.get("Claim family (Holm)") or "").strip()
        build = f.get("Build configuration per arm") or ""
        self.id, self.number, self.text, self.fields = eid, eid[1:], text, f
        self.sha256 = sha256_text(text)
        self.index_sha256 = index_sha
        self.weight = (f.get("Evidence weight") or "").strip()
        self.family = None if not family or family.lower().startswith("none") or family == "-" else family.split()[0]
        self.moves = _list(f.get("Claim reasons it may move"))
        self.methods = _list(f.get("Methods (R6-127 ids)"))
        self.fallback = (f.get("Fallback method") or "").strip() or None
        self.support_rule = (f.get("Support predicate") or "").strip() or None
        self.configurations = [c for c in CONFIGURATIONS
                               if re.search(r"(?<![\w-])" + re.escape(c) + r"(?![\w-])", build)] or ["release"]
        self.paper = {k: f.get(f"Back to the paper if {k}") for k in ("supported", "null", "contrary")}
        # a contrast entry has an inferential primary; censuses and checks skip the method gate
        self.confirmatory = self.weight == "contrast"


def load(root: Path):
    """(entries by id, Index hashes by id) of the experiments file under root."""
    text = read_text_lf(root / EXPERIMENTS)
    idx = {m.group(1): m.group(2) for m in INDEX_ROW.finditer(text)}
    return {eid: Entry(eid, t, idx.get(eid)) for eid, t in entry_texts(text).items()}, idx


def rules_sha256(root: Path):
    p = root / RULES
    return sha256_text(read_text_lf(p)) if p.is_file() else None


def read_frozen(root: Path):
    p = root / FROZEN
    return json.loads(p.read_text(encoding="utf-8")) if p.is_file() else None


def check(root: Path) -> list:
    """Problems: entry hash vs Index vs frozen, rules hash vs frozen."""
    frozen = read_frozen(root)
    if frozen is None:
        return [f"{FROZEN} missing"]
    entries, idx = load(root)
    out = []
    for eid in sorted(set(idx) | set(entries), key=lambda s: int(s[1:])):
        e = entries.get(eid)
        if e is None:
            out.append(f"{eid}: in the Index but no entry text")
            continue
        if idx.get(eid) != e.sha256:
            out.append(f"{eid}: entry sha256 {e.sha256} != Index {idx.get(eid)}")
        if frozen.get("entries", {}).get(eid) != e.sha256:
            out.append(f"{eid}: entry sha256 {e.sha256} != frozen {frozen.get('entries', {}).get(eid)}")
    got, want = rules_sha256(root), (frozen.get("claim_table_rules") or {}).get("sha256")
    if got is None:
        out.append(f"{RULES} missing")
    elif want != got:
        out.append(f"{RULES}: sha256 {got} != frozen {want}")
    return out


def write(root: Path):
    """Add new entries and the rules hash to frozen.json; (exit code, messages). Never changes a recorded hash."""
    frozen = read_frozen(root) or {"schema": SCHEMA, "runner_version": RUNNER_VERSION, "entries": {},
                                   "claim_table_rules": {"path": RULES, "sha256": None}}
    entries, idx = load(root)
    msgs = []
    for eid, e in entries.items():
        old = frozen["entries"].get(eid)
        if idx.get(eid) != e.sha256:
            return EXIT_REFUSED, [f"{eid}: entry sha256 {e.sha256} != Index {idx.get(eid)}; not frozen"]
        if old is not None and old != e.sha256:
            return EXIT_REFUSED, [f"{eid}: frozen hash {old} would change to {e.sha256}; refused (add-only)"]
        if old is None:
            # MG-705: a new entry whose frozen n gives power below 0.8 is refused unless labelled precision-only
            # with a target half-width (recorded entries are never re-judged).
            problem = stats.freeze_problem(stats.size_entry(e.fields.get(UNITS_FIELD, ""), searches=False))
            if problem:
                return EXIT_REFUSED, [f"{eid}: {problem}; not frozen"]
            frozen["entries"][eid] = e.sha256
            msgs.append(f"added {eid}")
    got = rules_sha256(root)
    rec = frozen.setdefault("claim_table_rules", {"path": RULES, "sha256": None})
    if got is not None:
        if rec.get("sha256") not in (None, got):
            return EXIT_REFUSED, [f"{RULES}: frozen hash {rec['sha256']} would change to {got}; refused (add-only)"]
        if rec.get("sha256") is None:
            rec["sha256"] = got
            msgs.append("recorded claim-table rules")
    rec["path"] = RULES
    frozen["schema"] = SCHEMA
    path = root / FROZEN
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes((json.dumps(frozen, indent=2, sort_keys=True) + "\n").encode("utf-8"))
    return EXIT_OK, msgs


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(prog="freeze.py")
    g = ap.add_mutually_exclusive_group(required=True)
    g.add_argument("--check", action="store_true")
    g.add_argument("--write", action="store_true")
    ap.add_argument("--root")
    try:
        a = ap.parse_args(argv)
    except SystemExit:
        return EXIT_USAGE
    root = Path(a.root).resolve() if a.root else Path(__file__).resolve().parents[2]
    if a.write:
        code, msgs = write(root)
        for m in msgs:
            print(m)
        return code
    probs = check(root)
    for p in probs:
        print("error:", p)
    if probs:
        return EXIT_REFUSED
    print("frozen: OK")
    return EXIT_OK


if __name__ == "__main__":
    sys.exit(main())
