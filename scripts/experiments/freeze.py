"""Frozen experiment entries: read docs/lab/round6/experiments-r6.md and keep frozen.json (add-only).

  python -I scripts/experiments/freeze.py --check [--root DIR]
  python -I scripts/experiments/freeze.py --write [--root DIR]

frozen.json records the sha256 of every experiment entry and of the claim-table rules. --write adds new entries and
records the rules hash once; it refuses (exit 7) to change a recorded value, and (MG-705) to add an entry whose
frozen n gives power below 0.8 unless it is labelled precision-only with a target half-width. The runner uses the
same functions.

MG-709: --write also regenerates the multiplicity registry (multiplicity_registry.json: one confirmatory Holm family
per claim reason holding the primaries of the contrast entries that name it, one exploratory BH family per contrast
entry) and records its sha256 in frozen.json; a new entry with a bad claim family is refused, and --check refuses a
hand-edited registry or a changed one without a deviation entry. Adjustment itself runs once in R6-090 (statistics package).

MG-708: --write refuses a new contrast entry whose null branch (not n/a) declares no equivalence margin
(`margin <number>`, in the unit of the primary estimate).
"""
import argparse
import hashlib
import json
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))  # python -I leaves the script directory off sys.path
import stats  # noqa: E402  (MG-705 power gate)


def no_error_dialogs():
    """Windows: no system error dialogs for this process and every child it starts (the mode is inherited). Under load
    a child can fail to start with 0xc0000142 (DLL init failed) and Windows would show a modal "Application Error" box
    that blocks the test until someone clicks OK; with this mode the child just exits nonzero. Runs at import, so every
    harness module that imports freeze (runner, evidence, studio, corpus, validity, tests/r6 helpers) gets it."""
    if sys.platform == "win32":
        import ctypes
        k = ctypes.windll.kernel32
        k.SetErrorMode(k.GetErrorMode() | 0x0001 | 0x0002 | 0x8000)  # FAILCRITICALERRORS, NOGPFAULTERRORBOX, NOOPENFILEERRORBOX


no_error_dialogs()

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

REGISTRY = "scripts/experiments/multiplicity_registry.json"
REGISTRY_SCHEMA = "midigenesis.r6.multiplicity_registry.v1"
LEVEL = 0.05  # Holm alpha of the confirmatory families and BH q of the exploratory ones
FAMILY_ID = re.compile(r"^C\d\d-R\d+$")
P_WORD = re.compile(r"\b(?:p|p_\w+|\w+_p)\b")  # a p-value name: p, p_raw, p_value, holm_p, ...
ADJUSTED = re.compile(r"holm|adjust|fdr|q_value", re.I)  # a key naming an adjusted value
CATALOG_ARM = re.compile(r"^catalog:[a-z][a-z0-9 -]*$")  # an arm label naming a studio command (E15), not a value
# Chore C30(a): the label is exempt only as the key of an arm block (a dict value) in the entry that registers catalog
# arms; a number directly under it, or the label in any other entry, is checked like every other key
CATALOG_ARM_ENTRIES = frozenset({"E15"})
REGISTERED_P = re.compile(r"^(?:primary\.p_raw|secondaries\.\d+\.p_raw)$")
# MG-708: the equivalence margin is the first positive number within 12 characters after the word "margin" in the
# null branch, in the unit of the primary estimate
MARGIN = re.compile(r"\bmargin\b[^0-9\n]{0,12}?(\d+(?:\.\d+)?|\.\d+)", re.I)
NOT_APPLICABLE = re.compile(r"^\s*(?:n/a|not applicable)\b", re.I)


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
        self.margin = margin_of(self.paper["null"])  # MG-708, None when not declared
        # a contrast entry has an inferential primary; censuses and checks skip the method gate
        self.confirmatory = self.weight == "contrast"


def margin_of(text):
    """The declared equivalence margin of a null branch (MG-708), or None."""
    for m in MARGIN.finditer(text or ""):
        if float(m.group(1)) > 0:
            return float(m.group(1))
    return None


def entry_margin_problem(e):
    """MG-708: a new contrast entry whose null branch can happen must declare its margin before the run."""
    null = (e.paper.get("null") or "").strip()
    if e.confirmatory and null and not NOT_APPLICABLE.match(null) and e.margin is None:
        return "null branch names no equivalence margin (margin <number>, unit of the primary estimate)"
    return None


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
    return out + registry_problems(root, frozen, entries)


def entry_family_problems(e) -> list:
    """Freeze-time refusals of a new entry's claim family (MG-709)."""
    out = []
    if e.confirmatory:
        if not e.family:
            out.append("contrast entry without a claim family")
        elif not FAMILY_ID.match(e.family):
            out.append(f"claim family {e.family} is not a claim-reason id (Cxx-Rn)")
        elif e.family not in e.moves:
            out.append(f"claim family {e.family} is not among its moves ({', '.join(e.moves) or 'none'})")
    elif e.family:
        out.append(f"claim family {e.family} on a {e.weight or 'non-contrast'} entry (no inferential p)")
    words = P_WORD.findall(e.support_rule or "")
    if len(words) > 1:
        out.append(f"support predicate names {len(words)} p-values ({', '.join(words)}); the primary has exactly one")
    return out


def registry(entries) -> dict:
    """The multiplicity registry built from the entries' machine-readable fields (never hand-edited)."""
    fams, rows = {}, {}
    for eid in sorted(entries, key=lambda s: int(s[1:])):
        e = entries[eid]
        keys = []
        if e.confirmatory and e.family:
            keys = [f"{eid}.primary"]
            fams.setdefault(e.family, {"kind": "confirmatory", "correction": "holm", "alpha": LEVEL,
                                       "members": []})["members"].append(keys[0])
            fams[f"{eid}:exploratory"] = {"kind": "exploratory", "correction": "bh", "q": LEVEL,
                                          "member_prefix": f"{eid}.secondary."}
        rows[eid] = {"weight": e.weight, "family": e.family if keys else None, "moves": e.moves,
                     "methods": e.methods, "fallback": e.fallback, "support_rule": e.support_rule, "keys": keys}
    return {"schema": REGISTRY_SCHEMA, "source": EXPERIMENTS, "families": fams, "entries": rows}


def registry_text(reg) -> str:
    return json.dumps(reg, indent=2, sort_keys=True) + "\n"


def read_registry(root: Path):
    p = root / REGISTRY
    return json.loads(p.read_text(encoding="utf-8")) if p.is_file() else None


def registry_problems(root: Path, frozen=None, entries=None) -> list:
    """The registry file must equal the one regenerated from the entries, and its sha256 the recorded one (or the
    `new` hash of the last deviation entry, added by hand by the lead for a post-freeze test addition or move)."""
    frozen = read_frozen(root) if frozen is None else frozen
    rec = (frozen or {}).get("multiplicity_registry")
    if not rec:
        return [f"{REGISTRY}: not recorded in {FROZEN}"]
    text = registry_text(registry(entries if entries is not None else load(root)[0]))
    out = []
    p = root / REGISTRY
    if not p.is_file() or read_text_lf(p) != text:
        out.append(f"{REGISTRY}: differs from the registry regenerated from the entries (never hand-edited)")
    got, devs = sha256_text(text), rec.get("deviations") or []
    if got != rec.get("sha256") and not (devs and devs[-1].get("new") == got):
        out.append(f"{REGISTRY}: sha256 {got} != frozen {rec.get('sha256')} and no deviation entry names it")
    return out


def result_p_problems(res, entry, reg) -> list:
    """Result-time refusals (MG-709): a p-value outside the registered keys, a primary with more than one p, a
    secondary p without an id, and any key naming an adjusted value. The runner records raw p only."""
    out, primary_p = [], []
    keyed = bool(((reg or {}).get("entries") or {}).get(entry.id, {}).get("keys"))

    def walk(o, path):
        if isinstance(o, dict):
            for k, v in o.items():
                yield f"{path}{k}", str(k), v
                yield from walk(v, f"{path}{k}.")
        elif isinstance(o, list):
            for i, v in enumerate(o):
                yield from walk(v, f"{path}{i}.")

    catalog_entry = getattr(entry, "id", None) in CATALOG_ARM_ENTRIES
    for path, k, v in walk(res, ""):
        arm_label = catalog_entry and isinstance(v, dict) and CATALOG_ARM.match(k)
        if ADJUSTED.search(k) and not arm_label:
            out.append(f"{path}: adjusted value is not recorded by the runner (raw p only; adjustment runs in R6-090)")
        elif P_WORD.fullmatch(k) and isinstance(v, (int, float)) and not isinstance(v, bool):
            if path.startswith("primary."):
                primary_p.append(path)
            if not (keyed and REGISTERED_P.match(path)):
                out.append(f"{path}: p-value without a registry key")
    if len(primary_p) > 1:
        out.append(f"primary carries {len(primary_p)} p-values ({', '.join(primary_p)}); exactly one is registered")
    secs = res.get("secondaries") if isinstance(res, dict) else None
    for i, s in enumerate(secs if isinstance(secs, list) else []):
        if isinstance(s, dict) and isinstance(s.get("p_raw"), (int, float)) and not isinstance(s.get("id"), str):
            out.append(f"secondaries.{i}.p_raw: secondary p-value without an id")
    return out


def write(root: Path):
    """Add new entries and the rules hash to frozen.json; (exit code, messages). Never changes a recorded hash."""
    frozen = read_frozen(root) or {"schema": SCHEMA, "runner_version": RUNNER_VERSION, "entries": {},
                                   "claim_table_rules": {"path": RULES, "sha256": None}}
    entries, idx = load(root)
    msgs, added = [], []
    for eid, e in entries.items():
        old = frozen["entries"].get(eid)
        if idx.get(eid) != e.sha256:
            return EXIT_REFUSED, [f"{eid}: entry sha256 {e.sha256} != Index {idx.get(eid)}; not frozen"]
        if old is not None and old != e.sha256:
            return EXIT_REFUSED, [f"{eid}: frozen hash {old} would change to {e.sha256}; refused (add-only)"]
        if old is None:
            family = entry_family_problems(e)  # MG-709 (recorded entries are never re-judged)
            margin = entry_margin_problem(e)  # MG-708
            if margin:
                family.append(margin)
            if family:
                return EXIT_REFUSED, [f"{eid}: {family[0]}; not frozen"]
            # MG-705: a new entry whose frozen n gives power below 0.8 is refused unless labelled precision-only
            # with a target half-width (recorded entries are never re-judged).
            problem = stats.freeze_problem(stats.size_entry(e.fields.get(UNITS_FIELD, ""), searches=False))
            if problem:
                return EXIT_REFUSED, [f"{eid}: {problem}; not frozen"]
            frozen["entries"][eid] = e.sha256
            added.append(eid)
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
    code, reg_msgs = write_registry(root, frozen, entries, added)
    if code != EXIT_OK:
        return code, reg_msgs
    msgs += reg_msgs
    frozen["schema"] = SCHEMA
    path = root / FROZEN
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes((json.dumps(frozen, indent=2, sort_keys=True) + "\n").encode("utf-8"))
    return EXIT_OK, msgs


def write_registry(root: Path, frozen, entries, added):
    """Regenerate the registry (MG-709). Without a new entry its hash may change only through a deviation entry; a new
    entry may add families and members but never changes the rows or memberships of recorded entries."""
    reg = registry(entries)
    text, old_reg = registry_text(reg), read_registry(root)
    got = sha256_text(text)
    rec = frozen.get("multiplicity_registry")
    if rec and rec.get("sha256") != got:
        devs = rec.get("deviations") or []
        if not added and not (devs and devs[-1].get("new") == got):
            return EXIT_REFUSED, [f"{REGISTRY}: regenerated sha256 {got} != frozen {rec.get('sha256')}; a post-freeze "
                                  "test addition or move needs a deviation entry; refused"]
        for eid, row in ((old_reg or {}).get("entries") or {}).items():
            if eid not in added and reg["entries"].get(eid) != row:
                return EXIT_REFUSED, [f"{REGISTRY}: row of recorded entry {eid} would change; refused"]
        for fid, fam in ((old_reg or {}).get("families") or {}).items():
            if not set(fam.get("members") or []) <= set((reg["families"].get(fid) or {}).get("members") or []):
                return EXIT_REFUSED, [f"{REGISTRY}: family {fid} would lose a member; refused"]
    (root / REGISTRY).parent.mkdir(parents=True, exist_ok=True)
    (root / REGISTRY).write_bytes(text.encode("utf-8"))
    if rec is None:
        frozen["multiplicity_registry"] = {"path": REGISTRY, "sha256": got, "deviations": []}
        return EXIT_OK, ["recorded the multiplicity registry"]
    if added and rec.get("sha256") != got:
        rec["sha256"] = got
        return EXIT_OK, ["recorded the multiplicity registry with the new entries"]
    return EXIT_OK, []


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
