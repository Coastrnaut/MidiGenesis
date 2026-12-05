#!/usr/bin/env python3
"""MG-575..MG-577: offline fact checker for the Round 3 guides (standard library only, run with `python -I`).

  python -I scripts/guide_facts_check.py --guide NAME [--root DIR]
  python -I scripts/guide_facts_check.py --self-test [--root DIR]

Every guide carries a `## Source facts` table (Claim | File | Symbol | Test | Code). For the named guide this checks:
  section        every required `##` heading is present
  facts          the facts table exists with the right header and at least the guide's minimum number of rows
  file           each fact's File exists in the repository
  symbol         each fact's Symbol occurs literally in its File
  test           each fact's Test is a registered CTest name (`add_test(NAME x` or `mg_add_qtest(<runner> x` in a tracked
                 CMakeLists.txt or tests/*.cmake) or `<file>::<function>` with `function(` in that file
  code           each fact's Code is a complete double-quoted string literal in src/ or include/ C++ sources
  required-code  every code the guide must explain appears in the Code column
  path           every backticked repository path (src/, include/, tests/, scripts/, docs/, specs/, .autonomy/) exists
  link           every relative Markdown link resolves (anchors must match a heading slug of the target)
  adr            every "ADR 000N" / "ADR R3-000N" names an existing ADR file
  claim          blanket privacy/retention phrases (provider privacy check list) only when attributed to a provider
  secret         no e-mail address, user-profile path or key-shaped text
  wording        none of the words excluded by the repository wording policy
plus the guide-specific rules registered in GUIDES (MG-576 threat items, MG-577 dependency rules).
Output: `ERROR <file>:<line> <class>: <detail>` per finding and a summary line. Exit 0 OK, 1 findings, 2 input error.
No network, no subprocess, no writes.
"""
import argparse
import json
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))  # python -I: make sibling modules importable
import repo_files  # noqa: E402  (git ls-files based enumeration; never walks build trees or worktrees)

REPO = Path(__file__).resolve().parent.parent

GUIDES = {
    "ai-composer": {
        "path": "docs/guides/ai-composer.md",
        "sections": ["## Local or cloud", "## Two composer surfaces", "## Modes", "## Routing roles to providers",
                     "## Task map", "## Consent", "## Cost", "## What is saved and when", "## Interrupted work",
                     "## What real runs have shown", "## Limitations", "## Related guides", "## Source facts"],
        "min_facts": 30,
        "required_codes": ["budget.persistent_refused", "budget.persistent_unavailable", "ws.toolloop.confirmation",
                           "ws.toolloop.not_permitted", "payload.mismatch", "factory.consent_missing"],
        "extra": [],
    },
}

# ---- MG-576: privacy and security guide (threat model alignment, retention promises) ----
REGISTER = "docs/lab/engineering/security/threat-register.json"
THREAT_HEADER = ["Threat", "What could go wrong", "Tests"]
REQUIRED_OLD_THREATS = ("T09", "T10", "T11", "T25")
ROUND3_FIRST_THREAT = 26
RETENTION_PROMISES = ("permanently deleted", "permanently erased", "completely erased", "cannot be recovered",
                      "no copies remain", "no copy remains", "gone forever", "securely erased", "erased everywhere",
                      "deleted everywhere")
RETENTION_QUALIFIERS = ("not", "can remain", "may remain", "cannot reach")


def _section_table(lines, heading):
    """(header, rows) of the first table under `heading`; header None when the section or table is missing."""
    start = next((i for i, ln in enumerate(lines) if ln.strip() == heading), None)
    if start is None:
        return None, []
    header, rows = None, []
    for i in range(start + 1, len(lines)):
        if lines[i].startswith("## "):
            break
        s = lines[i].strip()
        if s.startswith("|"):
            cells = [c.strip() for c in s.strip("|").split("|")]
            if header is None:
                header = cells
            elif not all(re.fullmatch(r":?-{3,}:?", c) for c in cells):
                rows.append((i + 1, cells))
    return header, rows


def threat_rule(text, repo):
    findings = []
    try:
        reg = json.loads(repo.text(REGISTER) or "")
    except ValueError:
        return [(0, "threat", f"{REGISTER} unreadable")]
    tests_of = {}
    for t in reg.get("threats", []):
        tests_of[t["id"]] = {x for m in t.get("mitigations", []) for x in m.get("tests", [])}
    header, rows = _section_table(text.splitlines(), "## Threat model alignment")
    if header != THREAT_HEADER:
        return [(0, "threat", f"threat table header {header} != {THREAT_HEADER}")]
    seen = set()
    for ln, cells in rows:
        if len(cells) != 3:
            findings.append((ln, "threat", "threat row needs 3 cells"))
            continue
        tid = cells[0].strip("` ")
        seen.add(tid)
        if tid not in tests_of:
            findings.append((ln, "threat", f"{tid} is not in {REGISTER}"))
            continue
        cited = TICK_RE.findall(cells[2])
        if not cited:
            findings.append((ln, "threat", f"{tid} cites no test"))
        for test in cited:
            if test not in tests_of[tid]:
                findings.append((ln, "threat", f"{test} is not a register test of {tid}"))
    required = set(REQUIRED_OLD_THREATS) | {t for t in tests_of if re.fullmatch(r"T\d+", t) and int(t[1:]) >= ROUND3_FIRST_THREAT}
    for tid in sorted(required - seen):
        findings.append((0, "threat", f"register threat {tid} has no row in the threat table"))
    return findings


def retention_rule(text, repo):
    findings = []
    for i, ln in enumerate(text.splitlines(), 1):
        low = ln.lower()
        for p in RETENTION_PROMISES:
            if p in low and not any(re.search(r"\b" + re.escape(q) + r"\b", low) for q in RETENTION_QUALIFIERS):
                findings.append((i, "retention", f"retention promise '{p}' without a qualifier"))
    return findings


def _drop_threat_row(text, tid):
    return "\n".join(ln for ln in text.splitlines() if not ln.startswith(f"| {tid} |")) + "\n"


def _replace_threat_cell(text, tid, col, new):
    out = []
    for ln in text.splitlines():
        if ln.startswith(f"| {tid} |"):
            cells = [c.strip() for c in ln.strip().strip("|").split("|")]
            cells[col] = new
            ln = "| " + " | ".join(cells) + " |"
        out.append(ln)
    return "\n".join(out) + "\n"


GUIDES["privacy-security"] = {
    "path": "docs/guides/privacy-security.md",
    "sections": ["## Provider data flow", "## What is sent and what is not", "## Transcripts and retention",
                 "## Archives, backups and exports", "## Credentials", "## Audit records", "## Threat model alignment",
                 "## Limitations", "## Related documents", "## Source facts"],
    "min_facts": 30,
    "required_codes": ["privacy.raw_media", "payload.mismatch", "response.injection", "response.unexpected_tool",
                       "consent.revoked", "net.offline"],
    "extra": [threat_rule, retention_rule],
    "mutations": [
        ("threat", lambda t: t.replace("| T26 |", "| T99 |", 1)),
        ("threat", lambda t: _replace_threat_cell(t, "T27", 2, "`core.not_a_register_test_mg576`")),
        ("threat", lambda t: _drop_threat_row(t, "T28")),
        ("retention", lambda t: t + "\nDeleted transcripts are permanently deleted.\n"),
    ],
}

FACT_HEADER = ["Claim", "File", "Symbol", "Test", "Code"]
PATH_PREFIXES = ("src/", "include/", "tests/", "scripts/", "docs/", "specs/", ".autonomy/")
SRC_SUFFIXES = {".cpp", ".h", ".hpp", ".cc", ".cxx", ".inl"}
TICK_RE = re.compile(r"`([^`\n]+)`")
LINK_RE = re.compile(r"!?\[(?:[^\]\[]|\[[^\]]*\])*\]\(\s*<?([^)\s>]+)>?(?:\s+\"[^\"]*\")?\s*\)")
ADR_RE = re.compile(r"\bADR (R3-)?(\d{4})\b")
EMAIL_RE = re.compile(r"[A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\.[A-Za-z]{2,}")
PROFILE_RE = re.compile(r"[A-Za-z]:[\\/]" + "[Uu]" + r"sers[\\/]|/" + "ho" + r"me/[a-z]|/" + "Us" + r"ers/[A-Za-z]")
KEY_RE = re.compile("sk" + r"-ant-[A-Za-z0-9]{3,}-[A-Za-z0-9_-]{20,}")
WORDING = ("pat" + "ent", "ip " + "policy")
ATTRIB_RE = re.compile(r"\b(states?|stated|says|said|calls|according to|describes|documents)\b|\"", re.I)
# Private copy of the blanket phrase list of the provider privacy check (tools/repo_check/checks/provider_privacy.cpp,
# formerly scripts/provider_privacy_check.py; MG-848 ported that check to C++). Keep both lists identical.
BLANKET = ("zero retention", "zero data retention", "zero-retention", "zero-data-retention", "never stored",
           "never retained", "never logged", "never kept", "never saved", "fully private", "completely private",
           "100% private", "totally private", "entirely private", "private by design", "guaranteed privacy",
           "privacy guaranteed", "guaranteed private", "no data leaves", "no data ever leaves", "nothing leaves",
           "never leaves", "nothing is stored", "nothing is retained", "nothing is kept", "stays on this computer",
           "stay on this computer", "stays on your computer", "stay on your computer", "stays local", "stay local",
           "stays on the device", "stay on the device", "not used for training")
FALLBACK_BLANKET = ("zero retention", "never stored", "fully private", "never leaves", "stays on this computer")


def load_blanket(root: Path):
    """The full blanket list when root holds the provider privacy check (the repository); the minimal list otherwise
    (planted self-test roots), as when the list was loaded from scripts/provider_privacy_check.py."""
    if (root / "tools" / "repo_check" / "checks" / "provider_privacy.cpp").is_file():
        return BLANKET
    return FALLBACK_BLANKET


class Repo:
    """Read-only, cached view of the repository facts the rules need."""

    def __init__(self, root: Path):
        self.root = root
        self._tests = None
        self._literals = None
        self._texts = {}

    def text(self, rel: str):
        if rel not in self._texts:
            p = self.root / rel
            try:
                self._texts[rel] = p.read_text(encoding="utf-8", errors="replace") if p.is_file() else None
            except OSError:
                self._texts[rel] = None
        return self._texts[rel]

    def exists(self, rel: str) -> bool:
        return (self.root / rel).exists()

    def tests(self) -> set:
        if self._tests is None:
            names = set()
            files = repo_files.find(self.root, names="CMakeLists.txt")
            files += list((self.root / "tests").glob("*.cmake"))
            files += list((self.root / "tests" / "repo_check").rglob("*.cmake"))  # MG-836 mg_add_repo_check batches
            for cm in files:
                rel = cm.relative_to(self.root).as_posix()
                if rel.startswith(("build/", ".claude/", "out/")):
                    continue
                t = cm.read_text(encoding="utf-8", errors="replace")
                names.update(re.findall(r"(?:add_test|mg_add_repo_check)\s*\(\s*NAME\s+([A-Za-z0-9_.\-]+)", t))
                # mg_add_qtest(<runner> <name> ...): the first argument is the test runner (tests/cmake/MidiGenesisTestRunners.cmake).
                names.update(re.findall(r"mg_add_qtest\s*\(\s*(?:mg_\w+_tests\s+)?([A-Za-z0-9_.\-]+)", t))
            # tests/CMakeLists.txt registers every tests/{unit,qt,gui}/test_*.cpp under its stem (file(GLOB) loops).
            for sub in ("unit", "qt", "gui"):
                names.update(p.stem for p in (self.root / "tests" / sub).glob("test_*.cpp"))
            self._tests = names
        return self._tests

    def literals(self) -> set:
        if self._literals is None:
            lits = set()
            for d in ("src", "include"):
                for p in (self.root / d).rglob("*"):
                    if p.suffix in SRC_SUFFIXES and p.is_file():
                        lits.update(re.findall(r'"([A-Za-z0-9_.\-]+)"', p.read_text(encoding="utf-8", errors="replace")))
            self._literals = lits
        return self._literals

    def test_exists(self, ref: str) -> bool:
        if "::" in ref:
            f, fn = ref.split("::", 1)
            t = self.text(f)
            return t is not None and re.search(r"\b" + re.escape(fn) + r"\s*\(", t) is not None
        return ref in self.tests()


def slug(heading: str) -> str:
    s = heading.strip().lower()
    s = re.sub(r"[^\w\- ]", "", s)
    return s.replace(" ", "-")


def headings(text: str) -> set:
    return {slug(m.group(1)) for m in re.finditer(r"^#{1,6}\s+(.+?)\s*$", text, re.M)}


def strip_tick(cell: str) -> str:
    cell = cell.strip()
    m = re.fullmatch(r"`([^`]*)`", cell)
    return m.group(1).strip() if m else cell


def fact_rows(lines):
    """Yields (lineno, cells) for the rows of the `## Source facts` table; header problems are returned separately."""
    start = None
    for i, ln in enumerate(lines):
        if ln.strip() == "## Source facts":
            start = i
            break
    if start is None:
        return None, []
    rows, header, i = [], None, start + 1
    while i < len(lines) and not lines[i].startswith("## "):
        ln = lines[i].strip()
        if ln.startswith("|"):
            cells = [c.strip() for c in ln.strip("|").split("|")]
            if header is None:
                header = cells
            elif not all(re.fullmatch(r":?-{3,}:?", c) for c in cells):
                rows.append((i + 1, cells))
        i += 1
    return header, rows


def check_guide(name: str, text: str, repo: Repo, blanket) -> list:
    cfg = GUIDES[name]
    gpath = cfg["path"]
    findings = []

    def err(line, cls, detail):
        findings.append((line, cls, detail))

    lines = text.splitlines()
    present = {ln.strip() for ln in lines if ln.startswith("## ")}
    for sec in cfg["sections"]:
        if sec not in present:
            err(0, "section", f"missing heading '{sec}'")

    header, rows = fact_rows(lines)
    codes_seen = set()
    nfacts = 0
    if header is None:
        err(0, "facts", "no '## Source facts' table")
    elif header != FACT_HEADER:
        err(0, "facts", f"facts header {header} != {FACT_HEADER}")
    else:
        for ln, cells in rows:
            if len(cells) != 5:
                err(ln, "facts", f"row has {len(cells)} cells, expected 5")
                continue
            claim, f, sym, test, code = cells[0], strip_tick(cells[1]), strip_tick(cells[2]), strip_tick(cells[3]), strip_tick(cells[4])
            nfacts += 1
            if not claim:
                err(ln, "facts", "empty claim")
            t = repo.text(f)
            if t is None:
                err(ln, "file", f"'{f}' does not exist")
            elif not sym or sym not in t:
                err(ln, "symbol", f"'{sym}' not found in {f}")
            if not test or not repo.test_exists(test):
                err(ln, "test", f"'{test}' is not a registered test or file::function")
            if code and code != "-":
                for c in [x.strip().strip("`") for x in code.split(",")]:
                    codes_seen.add(c)
                    if c not in repo.literals():
                        err(ln, "code", f"'{c}' is not a string literal in src/ or include/")
        if nfacts < cfg["min_facts"]:
            err(0, "facts", f"{nfacts} facts, at least {cfg['min_facts']} required")
    for c in cfg["required_codes"]:
        if c not in codes_seen:
            err(0, "required-code", f"'{c}' must appear in the Code column")

    in_fence = False
    paths = links = 0
    for i, ln in enumerate(lines, 1):
        if ln.lstrip().startswith("```"):
            in_fence = not in_fence
            continue
        low = ln.lower()
        for tok in TICK_RE.findall(ln):
            tok = tok.strip()
            p = tok.split("::", 1)[0]
            if p.startswith(PATH_PREFIXES) and not any(ch in p for ch in "*?<> {}"):
                paths += 1
                p = p.rstrip("/")
                if not repo.exists(p):
                    err(i, "path", f"'{p}' does not exist")
        if not in_fence:
            for target in LINK_RE.findall(ln):
                if re.match(r"^[a-z][a-z0-9+.-]*:", target, re.I):
                    continue
                links += 1
                file_part, _, anchor = target.partition("#")
                base = (repo.root / gpath).parent
                tgt_rel = (base / file_part).resolve() if file_part else (repo.root / gpath).resolve()
                try:
                    rel = tgt_rel.relative_to(repo.root.resolve()).as_posix()
                except ValueError:
                    err(i, "link", f"'{target}' leaves the repository")
                    continue
                if file_part and not tgt_rel.exists():
                    err(i, "link", f"'{target}' does not resolve")
                    continue
                if anchor and rel.endswith(".md"):
                    ttext = text if rel == gpath else repo.text(rel)
                    if ttext is None or anchor not in headings(ttext):
                        err(i, "link", f"anchor '#{anchor}' not found in {rel}")
        for r3, num in ADR_RE.findall(ln):
            d = repo.root / ("docs/lab/engineering/rounds/round3/adr" if r3 else "docs/architecture/adr")
            if not list(d.glob(f"{num}-*.md")):
                err(i, "adr", f"ADR {r3}{num} has no file in {d.relative_to(repo.root).as_posix()}")
        for phrase in blanket:
            if phrase in low and not ATTRIB_RE.search(ln):
                err(i, "claim", f"blanket claim '{phrase}' not attributed to a provider")
        if EMAIL_RE.search(ln) or PROFILE_RE.search(ln) or KEY_RE.search(ln):
            err(i, "secret", "e-mail address, user-profile path or key-shaped text")
        for w in WORDING:
            if w in low:
                err(i, "wording", "word excluded by the repository wording policy")

    for extra in cfg["extra"]:
        findings.extend(extra(text, repo))
    stats = {"facts": nfacts, "codes": len(codes_seen), "links": links, "paths": paths}
    return findings, stats


# ---- MG-577: developer architecture guide (dependency rules equal to the architecture checker's input; ADR index) ----
RULES_FILE = "docs/architecture/dependency-rules.json"
RULE_KINDS = {"include_rules": "include", "link_rules": "link", "construct_rules": "construct"}
DEP_HEADER = ["Rule", "Kind", "ADR", "What it forbids"]
ADR_HEADER = ["ADR", "Decision"]
ADR_DIRS = ("docs/architecture/adr", "docs/lab/engineering/rounds/round3/adr")
ARCH_REQUIRED_NAMES = ("core-no-qt", "core-links-no-qt", "workspace-writes-service-only", "workspace-open-hosts-only",
                       "governance.architecture", "governance.edit_paths")


def dependency_rule(text, repo):
    findings = []
    try:
        rules = json.loads(repo.text(RULES_FILE) or "")
    except ValueError:
        return [(0, "dependency", f"{RULES_FILE} unreadable")]
    want = {}
    for key, kind in RULE_KINDS.items():
        for r in rules.get(key, []):
            want[r["id"]] = (kind, r["adr"][:4])
    header, rows = _section_table(text.splitlines(), "## Dependency rules")
    if header != DEP_HEADER:
        return [(0, "dependency", f"dependency table header {header} != {DEP_HEADER}")]
    seen = set()
    for ln, cells in rows:
        if len(cells) != 4:
            findings.append((ln, "dependency", "rule row needs 4 cells"))
            continue
        rid, kind, adr = cells[0].strip("` "), cells[1].strip("` "), cells[2]
        seen.add(rid)
        if rid not in want:
            findings.append((ln, "dependency", f"'{rid}' is not a rule in {RULES_FILE}"))
            continue
        if kind != want[rid][0]:
            findings.append((ln, "dependency", f"'{rid}' is a {want[rid][0]} rule, not '{kind}'"))
        m = re.search(r"\bADR (\d{4})\b", adr)
        if not m or m.group(1) != want[rid][1]:
            findings.append((ln, "dependency", f"'{rid}' belongs to ADR {want[rid][1]}, not '{adr}'"))
    for rid in sorted(set(want) - seen):
        findings.append((0, "dependency", f"rule '{rid}' of {RULES_FILE} has no row"))
    for name in ARCH_REQUIRED_NAMES:
        if name not in text:
            findings.append((0, "dependency", f"the guide must name '{name}'"))
    return findings


def adr_index_rule(text, repo):
    findings = []
    header, rows = _section_table(text.splitlines(), "## ADR index")
    if header != ADR_HEADER:
        return [(0, "adr-index", f"ADR index header {header} != {ADR_HEADER}")]
    base = (repo.root / "docs/guides").resolve()
    linked = set()
    for _, cells in rows:
        for target in LINK_RE.findall(" | ".join(cells)):
            linked.add((base / target.partition("#")[0]).resolve())
    for d in ADR_DIRS:
        for f in sorted((repo.root / d).glob("*.md")):
            if f.resolve() not in linked:
                findings.append((0, "adr-index", f"{f.relative_to(repo.root).as_posix()} is not linked from the ADR index"))
    return findings


def _drop_row_starting(text, prefix):
    return "\n".join(ln for ln in text.splitlines() if not ln.startswith(prefix)) + "\n"


def _first_dep_row_cell(text, col, new):
    out, done, in_dep = [], False, False
    for ln in text.splitlines():
        if ln.startswith("## "):
            in_dep = ln.strip() == "## Dependency rules"
        if in_dep and not done and ln.startswith("| `"):
            cells = [c.strip() for c in ln.strip().strip("|").split("|")]
            cells[col] = new
            ln, done = "| " + " | ".join(cells) + " |", True
        out.append(ln)
    return "\n".join(out) + "\n"


GUIDES["developer-architecture"] = {
    "path": "docs/guides/developer-architecture.md",
    "sections": ["## Layers", "## The one authority: the workspace service", "## Command bus", "## State graphs",
                 "## Render backends", "## Extension contracts", "## Dependency rules", "## ADR index", "## Limitations",
                 "## Related documents", "## Source facts"],
    "min_facts": 30,
    "required_codes": ["ws.service.stale", "ws.queue.full", "ws.command.unknown", "factory.consent_missing",
                       "jobs.queue.full"],
    "extra": [dependency_rule, adr_index_rule],
    "mutations": [
        ("dependency", lambda t: _drop_row_starting(t, "| `core-no-network` |")),
        ("dependency", lambda t: _first_dep_row_cell(t, 0, "`no-such-rule-mg577`")),
        ("dependency", lambda t: _first_dep_row_cell(t, 2, "ADR 0005")),
        ("dependency", lambda t: _first_dep_row_cell(t, 1, "construct")),
        ("adr-index", lambda t: _drop_row_starting(t, "| ADR 0004 |")),
    ],
}


def run(name: str, root: Path) -> int:
    if name not in GUIDES:
        print(f"unknown guide '{name}'; known: {', '.join(sorted(GUIDES))}")
        return 2
    repo = Repo(root)
    text = repo.text(GUIDES[name]["path"])
    if text is None:
        print(f"ERROR {GUIDES[name]['path']}: guide unreadable")
        return 2
    findings, st = check_guide(name, text, repo, load_blanket(root))
    for line, cls, detail in findings:
        print(f"ERROR {GUIDES[name]['path']}:{line} {cls}: {detail}")
    if findings:
        print(f"guide facts {name}: {len(findings)} defects")
        return 1
    print(f"guide facts {name}: OK ({st['facts']} facts, {st['codes']} codes, {st['links']} links, {st['paths']} paths)")
    return 0


def _replace_fact(text: str, col: int, new: str) -> str:
    """Replaces column `col` of the first fact row."""
    lines = text.splitlines()
    header, rows = fact_rows(lines)
    if not rows:
        return text
    ln, cells = rows[0]
    cells = list(cells)
    cells[col] = new
    lines[ln - 1] = "| " + " | ".join(cells) + " |"
    return "\n".join(lines) + "\n"


def _drop_code(text: str, code: str) -> str:
    out = []
    for ln in text.splitlines():
        if ln.startswith("|") and f"`{code}`" in ln:
            continue
        out.append(ln)
    return "\n".join(out) + "\n"


def mutations(name: str, text: str):
    cfg = GUIDES[name]
    first_sec = cfg["sections"][0]
    yield "section", text.replace(first_sec + "\n", "## Renamed section\n", 1)
    yield "file", _replace_fact(text, 1, "`src/does_not_exist_mg575.cpp`")
    yield "symbol", _replace_fact(text, 2, "`noSuchSymbolMg575`")
    yield "test", _replace_fact(text, 3, "`core.no_such_test_mg575`")
    yield "code", _replace_fact(text, 4, "`no.such_code_mg575`")
    yield "required-code", _drop_code(text, cfg["required_codes"][0])
    yield "path", text + "\nSee `src/no_such_dir_mg575/file.cpp`.\n"
    yield "link", text + "\nSee [missing](no-such-guide-mg575.md).\n"
    yield "adr", text + "\nAs ADR 0999 decides.\n"
    yield "claim", text + "\nYour music is fully private.\n"
    yield "secret", text + "\nContact someone" + "@" + "example.com.\n"
    yield "wording", text + "\nA " + "pat" + "ent note.\n"
    for cls, mut in GUIDES[name].get("mutations", []):
        yield cls, mut(text)


def self_test(root: Path) -> int:
    repo = Repo(root)
    blanket = load_blanket(root)
    total, missed = 0, []
    for name, cfg in GUIDES.items():
        text = repo.text(cfg["path"])
        if text is None:
            print(f"MISSED {name}: guide unreadable")
            return 1
        base, _ = check_guide(name, text, repo, blanket)
        if base:
            print(f"MISSED {name}: live guide not clean ({len(base)} findings)")
            return 1
        for cls, mutated in mutations(name, text):
            total += 1
            found, _ = check_guide(name, mutated, repo, blanket)
            if cls not in {c for _, c, _ in found}:
                missed.append(f"{name}:{cls}")
    for m in missed:
        print(f"MISSED {m}")
    if missed:
        return 1
    print(f"guide facts selftest: all {total} defects detected")
    return 0


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--guide")
    ap.add_argument("--self-test", action="store_true")
    ap.add_argument("--root", default=str(REPO))
    a = ap.parse_args()
    root = Path(a.root).resolve()
    if a.self_test:
        return self_test(root)
    if not a.guide:
        ap.print_usage()
        return 2
    return run(a.guide, root)


if __name__ == "__main__":
    sys.exit(main())
