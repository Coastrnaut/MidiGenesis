"""Validate the Round 6 proposal artefacts (RP-159..RP-162).

Usage: python -I docs/lab/round6/tools/validate_round6.py
Checks ledger-proposal.json (schema parity with a pending Round 5 record, DAG, batches), prompts.md (one section per
feature, brief headings, eight prompts in order), experiments-r6.md (all fields, 1:1 with the proposal), theme and
inventory coverage, and round6-plan.md coverage when present. Autonomy rules (owner 2026-12-03): every feature cost
"offline" with no blocker and no owner-run wording in scope or acceptance, every experiment cost "offline", and every
experiment feature depends (transitively) on the studio CLI core R6-061; each experiment is owned by exactly one
experiment feature and vice versa. Feature and experiment ids may be non-contiguous but must be unique and sorted.
Unresolved predecessors are errors. Review rules (2026-12-03): R6-060 depends on every feature that is not its own
descendant (R6-001 reached transitively); a feature's text may name only R6 ids in its predecessor closure or among its
descendants (errors for the base tables and ids R6-198..R6-205, warnings for block features); readiness entries report
`not estimable`, never 'not distinguished'; exit codes declared by a feature must not redefine the R6-061 table (codes
11+ may be added). Second review (2026-12-03): the R6 ids named in an experiment entry (every field) must lie in its
feature's predecessor closure or among its descendants, like feature text; every entry with a confirmatory primary (an
inferential test, not a census) has the statistics library validation R6-127 in its feature's ancestry.
Rework decisions (lead, 2026-12-03): every entry has an evidence weight (contrast | census | by_construction, D2);
every confirmatory entry names its claim family Cxx, one of its own claims (D5); census entries state no Wilson
interval (D5); the Index sha256 of each entry matches the entry text; an entry whose arms read recorded LLM data has the
recorded-plan corpus loader R6-220 in its feature's ancestry (replaces the E33
replay-census gate); R6-090 (Paper v2 evidence pack, D1) depends on every non-optional experiment feature and on the
studio CLI; round6-plan.md names the pack and has no "shipped instrument" clause. prompts.md (prompt template): the
preamble is rendered exactly once between its markers, its printed sha256 matches, every feature section references that
sha256 and repeats no preamble rule line; the preamble's Qt-free module list equals MG_CORE_MODULES in
src/CMakeLists.txt; each section has the brief, the eight fenced skill prompts in order and the checklist review as step
4.1; the implement prompt's count check equals the number of named tests; experiment sections cite their entry by id and
the entry's sha256. Review 3 (2026-12-03): weights are contrast | census | check | by_construction | reanalysis; the
statistics fields are machine-readable in the tables (methods, fallback, family = a claim reason Cxx-Rn, moves, support
predicate): an inferential entry (weight contrast with a registered test) needs all five; the family is one of its moves;
an entry without an inferential p has no family; a contrast entry without a family and every census, check,
by_construction or reanalysis entry has empty moves; moves are among the entry's own reasons; methods and the fallback
are ids of VALIDATED_METHODS in r6_experiments.py (fallback may be `descriptive`). Two phases (F1): the evidence build
freeze R6-230 depends on every non-optional product feature (kind build touching src/, include/, a CMakeLists file or
the presets) and every experiment feature depends on R6-230; R6-002 (which freezes the claim-table rules) is an
ancestor of every experiment feature; E26's feature R6-087, when present, depends on every other non-optional
experiment feature. Review 4 (2026-12-03): a family is one of the moves when the weight is contrast or reanalysis;
check, census and by_construction entries have no family and no p (no registered test, no p in the support predicate);
every entry declares a build configuration per arm from the named configurations, and E01 uses fp-fast-probe; no
autocreator.md path outside docs/lab/engineering/ and no engineering output path under docs/lab/round6/; R6-230's
direct predecessors cover every build-changing pre-freeze feature; no experiment feature precedes R6-230 and the T30
operator client features (R6-181, R6-182, R6-184, R6-185, R6-196) and the sealed holdout authoring R6-245 do; R6-245
lands before batch 5 and precedes R6-004 and R6-235; optional extensions are outside the batches (no proposal feature
is optional, and no former id named in the Optional extensions table is a feature); R6-060 states the plan's backing
rule word for word with no census backing and no R6-058 renderer; exit codes declared by features use only the R6-061
table (no new codes). Exit 1 on any error.
"""
import hashlib
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
REPO = os.path.dirname(os.path.dirname(os.path.dirname(ROOT)))
PENDING_KEYS = {"id", "name", "phase", "predecessors", "slug", "spec_path", "scope", "acceptance", "state", "attempts",
                "source_revision", "started_utc", "updated_utc", "checks", "evidence", "blocker", "divergence", "notes",
                "real_validation", "next_action"}
EXTRA = {"speckit_prompts", "paper_claims", "theme", "experiments", "evidence_expected", "files", "kind", "cost"}
SKILLS = ["specify", "clarify", "plan", "checklist", "tasks", "analyze", "implement", "converge"]
BRIEF = ["Brief", "Rules", "Predecessors", "Tests"]
WEIGHTS = ("contrast", "census", "check", "by_construction", "reanalysis")
NON_MOVING = ("census", "check", "by_construction", "reanalysis")
PRE_START, PRE_END = "<!-- preamble start -->", "<!-- preamble end -->"
EXP_FIELDS = ["Research question", "Claims and reasons", "Evidence weight", "Claim family (Holm)",
              "Claim reasons it may move", "Features", "Design (arms, baselines, ablations)", "Build configuration per arm",
              "Units, sample size and power or precision", "Primary metric", "Secondary metrics", "Analysis plan",
              "Methods (R6-127 ids)", "Fallback method", "Support predicate", "Stopping rule", "Exclusion rules", "Seeds and pinning", "Cost class", "Falsifier",
              "Back to the paper if supported", "Back to the paper if null", "Back to the paper if contrary"]
SPLIT = re.compile(r"(?<!\\)\|")
HERE = os.path.dirname(os.path.abspath(__file__))
RID = re.compile(r"R6-\d{3}")
STUDIO_CLI = "R6-061"
CALIBRATION = "R6-127"  # statistics library validation (D4)
RECORDED_ROOTS = ("R6-220",)  # recorded-plan corpus loader (D3/D4)
FREEZE = "R6-230"  # evidence build freeze (review 3 F1)
OPERATOR_CLIENT = ("R6-181", "R6-182", "R6-184", "R6-185", "R6-196")  # T30 desktop operator client (review 4)
HOLDOUT_AUTHORING = "R6-245"  # sealed holdout authoring (review 4)
CONFIG_NAMES = ("release", "core-release", "fp-fast-probe")
NO_P_WEIGHTS = ("census", "check", "by_construction")
P_IN_RULE = re.compile(r"\bholm_p\b|\bp\s*[<>=]|\braw_p\b")
ENG_OUTPUT_UNDER_R6 = re.compile(r"docs/lab/round6/(results\b|evidence-build\.json|id-map\.json|claim-table-rules\.md|"
                                 r"evidence-release\b)")
# RP-171 checks (Round 6 prompt dry-run). Research inputs are the only docs/lab/round6/ paths a feature may name (F13).
R6_RESEARCH_INPUTS = ("experiments-r6.md", "prompts.md", "ledger-proposal.json", "round6-plan.md", "inventory.md",
                      "tools/", "ledger.json", "paper-code-mismatches.md",
                      "experiments-path-map.md")  # RP-182: old scripts/r6 path -> current file
R6_PATH = re.compile(r"docs/lab/round6/([A-Za-z0-9_][A-Za-z0-9_./-]*)")
SHARED_OUT = re.compile(r"(\{main\}/)?out/r6-(evidence|holdout)\b")  # F4: shared outputs live in the main checkout
FIELD_COUNT = re.compile(r"\b(\d+)-field\b|\ball (\d+) fields\b")  # F14: experiment entry field count
KEY_PARSER_OWNER = "R6-246"  # F1: owner of the prompt key-parser merge
PROCESS_TOOLING = "R6-250"  # RP-167 process tooling (same early batch)
GOLDENS = "R6-249"  # RP-170 stable goldens: first after the bootstrap, before every build feature editing tests/
STUDIO_CMD = re.compile(r"`(?:midigenesis_ws )?studio ([a-z][a-z-]*)(?: ([a-z][a-z-]*))?")
VERSION_FEATURE = "R6-003"  # F2: produces the `--version --json` fields the runner and the freeze check
BAD_AUTOCREATOR = re.compile(r"(?<!docs/lab/engineering/)\bautocreator\.md")
RUNNER = "R6-002"  # preregistered runner; freezes the claim-table rules before any registered run (review 3 F4)
E26_FEATURE = "R6-087"  # E26 end-to-end rerun (review 3 finding 6)
REASON = re.compile(r"C\d\d-R\d")
CONFIRM = re.compile(r"Wilcoxon|McNemar|permutation test|TOST|one-sided|exact test|binomial test|Cochran|OLS|joint test",
                     re.I)
BANNED = ("owner-run", "owner approval", "owner gate")
errors = []
warnings = []


def err(m):
    errors.append(m)


def warn(m):
    warnings.append(m)


def owned(fid):
    """Features whose text lives in the base tables (r6_features.py) or the review follow-up ids."""
    n = int(fid[3:])
    return n <= 60 or 198 <= n <= 205


def load_tables():
    """Feature text fields from the source tables (the rendered ledger keeps only scope and acceptance)."""
    if HERE not in sys.path:
        sys.path.insert(0, HERE)
    import build_proposal  # noqa: E402  (loads base tables and blocks; renders nothing on import)
    return {"R6-%03d" % f["n"]: f for f in build_proposal.FEATURES}


def feature_text(f):
    parts = [f["scope"], f["accept"], f["hyp"], f["null"], f["fixtures"], f["plan"]]
    parts += [q + " " + a for q, a in f["clarify"]]
    return " ".join(parts)


def studio_exit_table(f):
    """Parse '(0 ok, 2 usage, 3 io, ...)' after 'exit-code table' in the R6-061 scope; {} when absent."""
    m = re.search(r"exit-code table[^(]*\(([^)]*)\)", f["scope"]) if f else None
    if not m:
        return {}
    return {int(c): w.strip().split()[0].split("/")[0] for c, w in re.findall(r"(\d+) ([a-z][a-z /-]*)", m.group(1))}


def confirmatory(fields):
    """An entry has a confirmatory primary when its analysis plan names an inferential test and it is not a census.
    Shared with build_proposal.py, which adds R6-127 (statistics library validation) as a predecessor of every such entry's feature."""
    units = fields.get("Units, sample size and power or precision", "")
    analysis = fields.get("Analysis plan", "")
    if units.startswith("Descriptive census") or analysis.startswith("Descriptive census"):
        return False
    return bool(CONFIRM.search(analysis))


def read(p):
    with open(p, encoding="utf-8") as fh:
        return fh.read()


def gapped_reasons():
    cl, out = None, {}
    for line in read(os.path.join(ROOT, "inventory.md")).splitlines():
        m = re.match(r"### (C\d\d) ", line)
        if m:
            cl = m.group(1)
        m = re.match(r"\| (R\d) \|", line)
        if m and cl:
            cells = SPLIT.split(line.strip())[1:-1]
            out[cl + "-" + m.group(1)] = cells[5].strip()
    return out


SHARED_MODULES = {"scripts/experiments/%s.py" % m for m in ("stats", "corpus", "evidence", "studio", "validity")}  # RP-182


def conflicts(a, b):
    a = [x for x in a if x not in SHARED_MODULES]
    b = [y for y in b if y not in SHARED_MODULES]
    return any(x == y or x.startswith(y.rstrip("/") + "/") or y.startswith(x.rstrip("/") + "/") for x in a for y in b)


RECORDED_RX = re.compile(r"\breplay (arm|stratum|cell)|\(replay\)|replay of stored|recorded (LLM |redacted |Round 5 |"
                         r"MG-286 )?(plans?|responses?|cells?|transcripts?|runs?)\b|cells\.jsonl", re.I)


def entry_hashes(text):
    """Per-entry sha256: UTF-8 text from the `## Exx` line up to, not including, the next `## ` line, trailing newlines
    removed (the rule printed in experiments-r6.md and prompts.md; build_proposal.py computes the same)."""
    out, cur, buf = {}, None, []
    for line in text.split("\n") + ["## END"]:
        if line.startswith("## "):
            if cur:
                out[cur] = hashlib.sha256("\n".join(buf).rstrip("\n").encode("utf-8")).hexdigest()
            m = re.fullmatch(r"## (E\d\d)\s*", line)
            cur, buf = (m.group(1), [line]) if m else (None, [])
        elif cur:
            buf.append(line)
    return out


def core_modules():
    text = read(os.path.join(REPO, "src", "CMakeLists.txt"))
    m = re.search(r"set\(MG_CORE_MODULES ([^)]*)\)", text)
    return m.group(1).split() if m else []


def is_product(kind, files):
    """A product feature can change engine output or CLI behaviour: kind build with files under src/ or include/, a
    CMakeLists file or the CMake presets (shared with build_proposal.finalize_freeze)."""
    return kind == "build" and any(p.startswith(("src/", "include/")) or "CMakeLists" in p or "CMakePresets" in p
                                   for p in files)


def load_experiments():
    if HERE not in sys.path:
        sys.path.insert(0, HERE)
    import build_proposal  # noqa: E402
    return {e["id"]: e for e in build_proposal.EXPERIMENTS}


def validated_methods():
    """VALIDATED_METHODS from r6_experiments.py (the R6-127 method id list), or None while the table lacks it."""
    if HERE not in sys.path:
        sys.path.insert(0, HERE)
    import r6_experiments  # noqa: E402
    v = getattr(r6_experiments, "VALIDATED_METHODS", None)
    return None if v is None else set(v)


def check_stats_contract(exps, flds_by):
    """Review 3 F2/F4 rules on the machine-readable fields of each entry (from the tables)."""
    import build_proposal  # noqa: E402  (already loaded by load_experiments)
    vm = validated_methods()
    if vm is None:
        warn("TODO methods check skipped: r6_experiments.VALIDATED_METHODS not defined yet")
    for x, e in sorted(exps.items()):
        w = e.get("weight") or ""
        fam = e.get("family") or ""
        moves = list(e.get("moves") or [])
        methods = list(e.get("methods") or [])
        fb = e.get("fallback") or ""
        rule = build_proposal.support_rule(e)
        targets = set(e.get("targets") or [])
        flds = flds_by.get(x, {"Units, sample size and power or precision": e.get("units", ""),
                               "Analysis plan": e.get("analysis", "")})
        infer = w == "contrast" and confirmatory(flds)
        if infer:
            miss = [k for k, v in (("methods", methods), ("fallback", fb), ("family", fam), ("support predicate", rule))
                    if not v]
            if miss:
                err("%s has an inferential primary (contrast with a registered test) but lacks %s" % (x, ", ".join(miss)))
        if fam:
            if not infer:
                err("%s has family %s but no inferential p (weight %s%s); only an inferential contrast has a family" % (
                    x, fam, w or "-", "" if w != "contrast" else ", no registered test in the analysis plan"))
            if not REASON.fullmatch(fam):
                err("%s family '%s' is not a claim reason id Cxx-Rn" % (x, fam))
            elif fam not in moves:
                err("%s family %s is not one of its moves (%s)" % (x, fam, ", ".join(moves) or "none"))
        if fam and w in ("contrast", "reanalysis") and fam not in moves:
            err("%s (weight %s) family %s is not in its moves" % (x, w, fam))
        if w in NO_P_WEIGHTS:
            if fam:
                err("%s has weight %s but a family %s (check, census and by_construction entries have no family)" % (
                    x, w, fam))
            if confirmatory(flds) or P_IN_RULE.search(rule or ""):
                err("%s has weight %s but states a p (registered test or p in the support predicate)" % (x, w))
        cfg = e.get("configs") or ""
        names = [p.rsplit(":", 1)[-1].strip() for p in cfg.split(";") if ":" in p]
        if not names:
            err("%s declares no build configuration per arm" % x)
        for n in names:
            if n not in CONFIG_NAMES:
                err("%s build configuration '%s' is not one of %s" % (x, n, ", ".join(CONFIG_NAMES)))
        if x == "E01" and "fp-fast-probe" not in names:
            err("E01's /fp:fast arm does not use the fp-fast-probe configuration")
        if moves and w == "contrast" and not fam:
            err("%s is a contrast without a family but lists moves %s (it cannot move a claim)" % (x, ", ".join(moves)))
        if moves and w in NON_MOVING:
            err("%s has weight %s but lists moves %s (only a contrast with a family moves claims)" % (
                x, w, ", ".join(moves)))
        for m in moves:
            if not REASON.fullmatch(m):
                err("%s move '%s' is not a claim reason id Cxx-Rn" % (x, m))
            elif m not in targets:
                err("%s move %s is not among its claims and reasons" % (x, m))
        if vm is not None:
            for m in methods:
                if m not in vm:
                    err("%s method '%s' is not in VALIDATED_METHODS (R6-127)" % (x, m))
            if fb and fb != "descriptive" and fb not in vm:
                err("%s fallback '%s' is neither descriptive nor in VALIDATED_METHODS (R6-127)" % (x, fb))


POWER_TEST = re.compile(r"Wilcoxon|binomial test|McNemar|\bt test\b|non-inferiority test|permutation test|bootstrap test|"
                        r"descriptive|no inferential test", re.I)
POWER_N = re.compile(r"\bn = [0-9][0-9,]*\b")
THRESHOLD_RX = re.compile(r"at least \w+ reasons newly backed(?: \([^)]*\))?")


def check_rp175(ent, exps, text, ptext, sec, plan):
    """RP-175 fixes (lead, 2026-12-03): power sentences name n and the test; census entries carry no family and no p;
    the round-level threshold text is identical everywhere it appears."""
    import build_proposal  # noqa: E402
    from r6_features import ROUND_THRESHOLD  # noqa: E402
    for x, body in sorted(ent.items()):
        flds = dict(re.findall(r"^- \*\*([^*]+)\*\*: (.*)$", body, flags=re.M))
        w = flds.get("Evidence weight", "").strip()
        units = flds.get("Units, sample size and power or precision", "")
        if w in ("contrast", "reanalysis"):
            if not POWER_N.search(units):
                err("%s (weight %s) power or precision sentence does not name n ('n = <count>')" % (x, w))
            if not POWER_TEST.search(units):
                err("%s (weight %s) power or precision sentence does not name the test" % (x, w))
            if w == "contrast" and "one-sided alpha 0.05" not in units:
                err("%s power sentence does not state one-sided alpha 0.05" % x)
        if w == "census":
            e = exps.get(x) or {}
            fam = (flds.get("Claim family (Holm)", "") or "").strip()
            if e.get("family") or (fam and not fam.startswith(("-", "none", "None"))):
                err("%s is a census but has a family (census entries have no family)" % x)
            if e.get("moves"):
                err("%s is a census but lists moves %s" % (x, ", ".join(e["moves"])))
            rule = build_proposal.support_rule(e) or ""
            if P_IN_RULE.search(rule) or re.search(r"\braw p\b|\bp value", flds.get("Analysis plan", ""), flags=re.I):
                err("%s is a census but states a p (support predicate or analysis plan)" % x)
    # Round-level threshold: one text everywhere, present in the plan, R6-002, R6-090 and the P6 preamble section.
    docs = {"round6-plan.md": plan or "", "prompts.md": ptext, "experiments-r6.md": text}
    seen = set()
    for name, t in docs.items():
        for m in THRESHOLD_RX.finditer(t):
            seen.add(m.group(0))
            if m.group(0) != ROUND_THRESHOLD:
                err("%s states the round-level threshold as '%s', not '%s'" % (name, m.group(0), ROUND_THRESHOLD))
    p6 = re.search(r"^### P6 Experiments$(.*?)^### P7", ptext, flags=re.M | re.S)
    where = {"round6-plan.md": plan or "", "R6-002": sec.get("R6-002", ""), "R6-090": sec.get("R6-090", ""),
             "P6": p6.group(1) if p6 else ""}
    for name, t in where.items():
        if ROUND_THRESHOLD not in t:
            err("%s does not state the frozen round-level threshold '%s'" % (name, ROUND_THRESHOLD))
    if len(seen) > 1:
        err("round-level threshold texts differ: %s" % "; ".join(sorted(seen)))


def is_gui_files(files):
    return any(re.match(r"(src|include/midigenesis)/(qt|gui)/", p) for p in files)


def check_preamble(ptext):
    """The preamble appears exactly once between its markers; its printed sha256 matches; it names the Qt-free modules
    of MG_CORE_MODULES. Returns {"sha", "lines"} (lines = rule lines no feature section may repeat) or None."""
    if ptext.count(PRE_START) != 1 or ptext.count(PRE_END) != 1:
        err("prompts.md must contain the preamble markers exactly once")
        return None
    body = ptext.split(PRE_START + "\n", 1)[1].split("\n" + PRE_END, 1)[0]
    sha = hashlib.sha256(body.encode("utf-8")).hexdigest()
    m = re.search(r"Preamble sha256: `([0-9a-f]{64})`", ptext)
    if not m or m.group(1) != sha:
        err("prompts.md preamble sha256 is missing or does not match the preamble text")
    if ptext.count(body) != 1:
        err("prompts.md repeats the preamble")
    mods = core_modules()
    m = re.search(r"mg_core modules (.+?) are pure C\+\+20", body)
    if not mods or not m or [x.strip() for x in m.group(1).split(",")] != mods:
        err("prompts.md preamble Qt-free module list differs from MG_CORE_MODULES in src/CMakeLists.txt")
    for kw in ("SPECIFY_FEATURE_NO_PERSIST=1", "speckit_feature.py", "not_estimable", "not_run", "Definition of done",
               "three failed repair attempts", "Final report", "seed", "sha256", "diagnostic", "owner cap",
               "silent provider fallback", "belownormal", "call exit", "Checklist review".lower(), "wrong_build",
               "evidence build", "raw p", "Mock and dry runs"):
        if kw.lower() not in body.lower():
            err("prompts.md preamble lacks " + kw)
    lines = [ln.lstrip("-0123456789. ").strip() for ln in body.split("\n")]
    return {"sha": sha, "lines": [ln for ln in lines if len(ln) > 80]}


def main():
    prop = json.loads(read(os.path.join(ROOT, "ledger-proposal.json")))
    r5p = os.path.join(REPO, "docs", "round5", "ledger-append.json")
    if not os.path.exists(r5p):  # after the owner-approved move of the round plans into docs/lab
        r5p = os.path.join(REPO, "docs", "lab", "engineering", "rounds", "round5", "ledger-append.json")
    r5 = json.loads(read(r5p))
    for k in ("format", "historical_count", "new_count", "cumulative_count", "plan", "warning", "features"):
        if k not in prop:
            err("wrapper missing " + k)
    if set(r5["features"][0]) != PENDING_KEYS:
        err("Round 5 reference record keys changed; update PENDING_KEYS")
    feats = prop["features"]
    ids = [f["id"] for f in feats]
    if prop["new_count"] != len(feats) or prop["cumulative_count"] != prop["historical_count"] + len(feats):
        err("counts inconsistent")
    if len(set(ids)) != len(ids):
        err("duplicate ids")
    if ids != sorted(ids):
        err("feature ids not sorted")
    for i in ids:
        if not re.fullmatch(r"R6-\d{3}", i):
            err("bad feature id " + i)
    byid = {f["id"]: f for f in feats}
    # ledger.py validate requires every predecessor earlier in the plan: mg_order must be a topological order of all ids
    order = prop.get("mg_order") or []
    if sorted(order) != sorted(ids):
        err("mg_order must list every feature id exactly once")
    pos = {i: k for k, i in enumerate(order)}
    for f in feats:
        for q in f.get("predecessors", []):
            if q in pos and f["id"] in pos and pos[q] >= pos[f["id"]]:
                err("mg_order: %s precedes its predecessor %s" % (f["id"], q))
    for f in feats:
        keys = set(f)
        if keys - PENDING_KEYS - EXTRA or PENDING_KEYS - keys or EXTRA - keys:
            err("%s keys differ: extra %s missing %s" % (f["id"], sorted(keys - PENDING_KEYS - EXTRA),
                                                         sorted((PENDING_KEYS | EXTRA) - keys)))
        if f["state"] != "pending" or f["attempts"] != 0 or f["checks"] or f["evidence"]:
            err(f["id"] + " not a pending default record")
        for k in ("scope", "acceptance", "phase"):
            if not f[k]:
                err(f["id"] + " empty " + k)
        if "ctest" not in f["acceptance"]:
            err(f["id"] + " acceptance names no ctest")
        for p in f["predecessors"]:
            if p != "MG-643" and p not in byid:
                err("%s unknown predecessor %s" % (f["id"], p))
        if f["kind"] not in ("build", "experiment", "research-only"):
            err(f["id"] + " bad kind")
        if f["cost"] != "offline":
            err(f["id"] + " cost is not offline (full autonomy)")
        if f["blocker"] is not None:
            err(f["id"] + " has a blocker (full autonomy)")
        if f["real_validation"] != {"state": "not_applicable"}:
            err(f["id"] + " real_validation is not not_applicable (full autonomy)")
        for k in ("scope", "acceptance"):
            low = f[k].lower()
            for bad in BANNED:
                if bad in low:
                    err("%s %s contains '%s' (full autonomy)" % (f["id"], k, bad))
        if f["kind"] == "experiment" and not f["experiments"]:
            err(f["id"] + " experiment feature without entry")
        if f["experiments"] and "null or contrary" not in f["acceptance"]:
            err(f["id"] + " experiment acceptance lacks the null-result rule")
        if not f["speckit_prompts"].startswith("docs/lab/round6/prompts.md#"):
            err(f["id"] + " speckit_prompts not pointing at prompts.md")
    if not any("MG-643" in f["predecessors"] for f in feats):
        err("no feature depends on MG-643")
    # DAG
    state = {}

    def visit(i, stack):
        if state.get(i) == 1:
            err("cycle at " + i)
            return
        if state.get(i) == 2 or i not in byid:
            return
        state[i] = 1
        for p in byid[i]["predecessors"]:
            visit(p, stack)
        state[i] = 2
    for i in ids:
        visit(i, [])

    def ancestors(i):
        out, todo = set(), list(byid[i]["predecessors"])
        while todo:
            p = todo.pop()
            if p in out:
                continue
            out.add(p)
            if p in byid:
                todo += byid[p]["predecessors"]
        return out
    for f in feats:
        if f["kind"] == "experiment" and STUDIO_CLI not in ancestors(f["id"]):
            err("%s experiment feature does not depend on the studio CLI %s" % (f["id"], STUDIO_CLI))
        if f["kind"] == "experiment" and RUNNER in byid and RUNNER not in ancestors(f["id"]):
            err("%s experiment feature does not depend on %s (claim-table rules frozen before any registered run)" % (
                f["id"], RUNNER))
    desc = {i: set() for i in ids}
    for i in ids:
        for a in ancestors(i):
            if a in desc:
                desc[a].add(i)
    tables = load_tables()

    def is_optional(i):
        t = tables.get(i)
        return bool(t) and (bool(t.get("optional")) or "optional" in t["name"].lower())
    # Two phases, one evidence build (review 3 F1).
    if FREEZE not in byid:
        warn("TODO evidence build freeze %s not in the proposal yet; two-phase checks skipped" % FREEZE)
    else:
        fa = ancestors(FREEZE)
        for f in feats:
            if f["id"] == FREEZE:
                continue
            if f["kind"] == "experiment" and FREEZE not in ancestors(f["id"]):
                err("%s experiment feature does not depend on the evidence build freeze %s" % (f["id"], FREEZE))
            if is_product(f["kind"], f["files"]):
                if is_optional(f["id"]):
                    warn("%s optional product feature is outside the evidence build" % f["id"])
                elif f["id"] not in fa:
                    err("%s product feature (src/, include/, CMake) is not a predecessor of the evidence build freeze "
                        "%s" % (f["id"], FREEZE))
        if byid[FREEZE]["kind"] == "experiment":
            err("%s must not be an experiment feature" % FREEZE)
        # Review 4: generated direct predecessors, no experiment before the freeze, operator client before it.
        direct = set(byid[FREEZE]["predecessors"])
        exp_ids = {f["id"] for f in feats if f["kind"] == "experiment"}
        for f in feats:
            i = f["id"]
            if i == FREEZE or is_optional(i) or not is_product(f["kind"], f["files"]):
                continue
            if i in desc[FREEZE] or any(i in desc[x] for x in exp_ids):
                continue  # post-freeze: reported by the ancestry check above
            if i not in direct:
                err("%s changes a build before the freeze but is not a direct predecessor of %s (generated list)" % (
                    i, FREEZE))
        for i in sorted(exp_ids & fa):
            err("experiment feature %s registers runs but precedes the evidence build freeze %s" % (i, FREEZE))
        for i in OPERATOR_CLIENT + (HOLDOUT_AUTHORING,):
            if i not in byid:
                err("%s (operator client or holdout authoring) is missing from the proposal" % i)
            elif i not in fa:
                err("%s must precede the evidence build freeze %s (operator client before the registered runs)" % (
                    i, FREEZE))
    if E26_FEATURE in byid:
        ea = ancestors(E26_FEATURE)
        miss = sorted(f["id"] for f in feats if f["kind"] == "experiment" and f["id"] != E26_FEATURE
                      and f["id"] not in ea and f["id"] not in desc[E26_FEATURE] and not is_optional(f["id"]))
        if miss:
            err("%s (E26 rerun of every entry) does not depend on experiment features %s" % (E26_FEATURE, ", ".join(miss)))
    # R6-060 closes the round: every feature except R6-001, optional features and its own descendants is a predecessor.
    if "R6-060" in byid:
        want = {i for i in ids if i not in ("R6-001", "R6-060") and i not in desc["R6-060"] and not is_optional(i)}
        have = set(byid["R6-060"]["predecessors"])
        if want - have:
            err("R6-060 misses predecessors: %s" % ", ".join(sorted(want - have)))
        if have - want - {"MG-643"}:
            err("R6-060 has unexpected predecessors: %s" % ", ".join(sorted(have - want)))
    # R6-090 (Paper v2 evidence pack, D1) depends on every non-optional experiment feature that is not its own
    # descendant, and on the studio CLI shipped as a product feature; it never waits on an optional feature.
    if "R6-090" in byid:
        miss = sorted(f["id"] for f in feats if f["kind"] == "experiment" and f["id"] not in desc["R6-090"]
                      and f["id"] not in byid["R6-090"]["predecessors"] and not is_optional(f["id"]))
        if miss:
            err("R6-090 misses experiment predecessors: %s" % ", ".join(miss))
        if STUDIO_CLI in byid and STUDIO_CLI not in ancestors("R6-090"):
            err("R6-090 (Paper v2 evidence pack) does not depend on the studio CLI %s" % STUDIO_CLI)
        opt = sorted(i for i in ancestors("R6-090") if is_optional(i))
        if opt:
            err("R6-090 depends on optional features %s (they must never gate the pack)" % ", ".join(opt))
    # Named ids outside the predecessor closure (finding 7): a feature may name its ancestors and its descendants.
    for i in ids:
        if i in ("R6-060",) or i not in tables:
            continue
        ok = ancestors(i) | desc[i] | {i, "R6-004"}  # R6-004 fixtures are named descriptively by many features
        bad = sorted(set(RID.findall(feature_text(tables[i]))) - ok)
        if bad:
            (err if owned(i) else warn)("%s names %s outside its predecessor closure (add the edge or drop the name)" % (
                i, ", ".join(bad)))
    # Exit codes (finding 13): a feature may not redefine the R6-061 table; new codes start at 11.
    table = studio_exit_table(tables.get(STUDIO_CLI))
    if not table:
        warn("TODO exit-code rule skipped: R6-061 exit-code table not found in its scope text")
    else:
        for i in ids:
            if i == STUDIO_CLI or i not in tables:
                continue
            text = feature_text(tables[i])
            for m in re.finditer(r"exit[- ]?codes?[^.;()]{0,60}\(([^)]*)\)", text, flags=re.I):
                pairs = re.findall(r"(?:^|[,;])\s*(\d+) ([a-z][a-z/-]*)", m.group(1))
                if len(pairs) < 2:
                    continue  # prose in parentheses, not a code list
                for c, w in pairs:
                    c = int(c)
                    if c in table and w.split("/")[0] != table[c]:
                        err("%s exit code %d '%s' redefines R6-061 '%s'" % (i, c, w, table[c]))
                    elif c not in table:
                        err("%s exit code %d '%s' is not in the R6-061 table (no new codes; verdicts go in "
                            "result.outcome)" % (i, c, w))
            for m in re.finditer(r"\bexit(?:s| with| code| status)? (\d+)\b", text, flags=re.I):
                c = int(m.group(1))
                if c not in table:
                    err("%s uses exit code %d, which the R6-061 table does not define (no new codes)" % (i, c))
    # batches
    seen, pos = [], {"MG-643": 0}
    for b in prop["batches"]:
        members = [byid[i] for i in b["features"]]
        nb = sum(m["kind"] != "research-only" for m in members)
        if nb > 6 or len(members) - nb > 2:
            err("batch %d over capacity" % b["index"])
        for a in range(len(members)):
            for c in range(a + 1, len(members)):
                if conflicts(members[a]["files"], members[c]["files"]):
                    err("batch %d shares files: %s %s" % (b["index"], members[a]["id"], members[c]["id"]))
        for m in members:
            for p in m["predecessors"]:
                if p != "MG-643" and p not in byid:
                    continue  # already reported as an unknown predecessor
                if pos.get(p, 10 ** 6) >= b["index"]:
                    err("batch %d: %s predecessor %s not earlier" % (b["index"], m["id"], p))
        for m in members:
            pos[m["id"]] = b["index"]
        seen += b["features"]
    if sorted(seen) != sorted(ids):
        err("batches do not cover every feature exactly once")
    if FREEZE in pos:
        for f in feats:
            if f["kind"] == "experiment" and pos.get(f["id"], 0) <= pos[FREEZE]:
                err("experiment feature %s is batched at or before the evidence build freeze" % f["id"])
    if HOLDOUT_AUTHORING in byid:
        if pos.get(HOLDOUT_AUTHORING, 99) >= 5:
            err("%s (sealed holdout authoring) must land before batch 5" % HOLDOUT_AUTHORING)
        for i in ("R6-004", "R6-235"):
            if i in byid and HOLDOUT_AUTHORING not in ancestors(i):
                err("%s does not depend on the sealed holdout authoring %s" % (i, HOLDOUT_AUTHORING))
    for i in ids:
        if is_optional(i):
            err("%s is optional: optional extensions belong in the plan's Optional extensions table, outside the "
                "batches and the counts" % i)
    # themes and coverage
    themes = prop["themes"]
    for t in sorted(themes, key=lambda x: int(x[1:])):
        if not any(f["theme"] == t for f in feats):
            err("theme %s has no feature" % t)
    for f in feats:
        if f["theme"] not in themes:
            err(f["id"] + " unknown theme")
    gap = gapped_reasons()
    covered = {r for f in feats for r in f["paper_claims"]}
    excluded = {r for r, t in gap.items() if t == "none"}
    for r, t in gap.items():
        if r not in covered and r not in excluded:
            err("gapped reason %s (%s) not covered" % (r, t))
    for r in covered:
        if r not in gap:
            err("unknown reason id " + r)
    n_gapped = sum(1 for t in gap.values() if t != "none")
    # experiments
    text = read(os.path.join(ROOT, "experiments-r6.md"))
    entries = re.split(r"^## (E\d\d)\s*$", text, flags=re.M)
    ent = {entries[k]: entries[k + 1] for k in range(1, len(entries) - 1, 2)}
    for e, body in ent.items():
        for fl in EXP_FIELDS:
            m = re.search(r"^- \*\*%s\*\*: (.+)$" % re.escape(fl), body, flags=re.M)
            if not m or not m.group(1).strip():
                err("%s missing field %s" % (e, fl))
    eids = re.findall(r"^## (E\d\d)\s*$", text, flags=re.M)
    if len(set(eids)) != len(eids):
        err("duplicate experiment ids")
    if eids != sorted(eids):
        err("experiment ids not sorted")
    for e, body in ent.items():
        m = re.search(r"^- \*\*Cost class\*\*: (.+)$", body, flags=re.M)
        if not m or m.group(1).strip() != "offline":
            err("%s cost class is not offline (full autonomy)" % e)
    owners = {}
    for f in feats:
        if f["kind"] == "experiment" and len(f["experiments"]) != 1:
            err("%s experiment feature must reference exactly one experiment (has %d)" % (f["id"], len(f["experiments"])))
        if f["kind"] != "experiment" and f["experiments"]:
            err("%s is not an experiment feature but references %s" % (f["id"], ", ".join(f["experiments"])))
        for x in f["experiments"]:
            owners.setdefault(x, []).append(f["id"])
    for e, body in ent.items():
        fs = owners.get(e, [])
        if len(fs) != 1:
            err("%s is referenced by %d experiment features (%s), need exactly one" % (e, len(fs), ", ".join(fs) or "-"))
        m = re.search(r"^- \*\*Features\*\*: (.+)$", body, flags=re.M)
        listed = set(re.findall(r"R6-\d{3}", m.group(1))) if m else set()
        for fid in fs:
            if fid not in listed:
                err("%s Features field does not list its experiment feature %s" % (e, fid))
        for fid in listed:
            if fid not in byid:
                err("%s Features field names unknown feature %s" % (e, fid))
    # Evidence weight (D2), claim families (D5), census intervals (D5), recorded data (D3/D4), readiness wording.
    hashes = entry_hashes(text)
    exps = load_experiments()
    check_stats_contract(exps, {e: dict(re.findall(r"^- \*\*([^*]+)\*\*: (.*)$", body, flags=re.M))
                                for e, body in ent.items()})
    idx = dict(re.findall(r"^\| \[(E\d\d)\]\(#e\d\d\) \|.*\| `([0-9a-f]{64})` \|$", text, flags=re.M))
    for e in ent:
        if idx.get(e) != hashes.get(e):
            err("%s Index entry sha256 does not match the entry text" % e)
    for e, body in ent.items():
        flds = dict(re.findall(r"^- \*\*([^*]+)\*\*: (.*)$", body, flags=re.M))
        weight = flds.get("Evidence weight", "").strip()
        if weight and weight not in WEIGHTS:  # an empty weight is already reported as a missing field
            err("%s evidence weight '%s' is not one of %s (D2)" % (e, weight, "|".join(WEIGHTS)))
        # Family, moves, methods, fallback and support predicate: check_stats_contract (review 3 F4) on the tables.
        census = (weight == "census" or flds.get("Units, sample size and power or precision", "").startswith(
            "Descriptive census") or flds.get("Analysis plan", "").startswith("Descriptive census"))
        if census and re.search(r"wilson", flds.get("Analysis plan", ""), flags=re.I):
            err("%s is a census but its analysis plan states a Wilson interval (D5: counts and proportions only)" % e)
        design = re.sub(r"replay arm (is )?not applicable|no replay arm|no recorded", "",
                        flds.get("Design (arms, baselines, ablations)", ""), flags=re.I)
        if RECORDED_RX.search(design):
            for fid in owners.get(e, []):
                roots = [r for r in RECORDED_ROOTS if r in byid]
                if not roots:
                    warn("%s reads recorded data but neither %s exists yet" % (e, " nor ".join(RECORDED_ROOTS)))
                elif fid not in roots and not set(roots) & ancestors(fid):
                    err("%s reads recorded LLM data but its feature %s does not depend on the corpus loader %s" % (
                        e, fid, " or ".join(roots)))
        if "readiness entry" in design.lower():
            null = flds.get("Back to the paper if null", "").lower()
            if "not estimable" not in null or "not distinguished" in null.replace("never reported as 'not distinguished'", ""):
                err("%s is a readiness entry but its null text is not the 'not estimable' wording" % e)
    # Entry text closure (second review N10) and validated methods before confirmatory analyses (N5, D4).
    for e, body in ent.items():
        fs = owners.get(e, [])
        if len(fs) != 1 or fs[0] not in byid:
            continue
        fid = fs[0]
        ok = ancestors(fid) | desc[fid] | {fid, "R6-004"}
        flds = dict(re.findall(r"^- \*\*([^*]+)\*\*: (.+)$", body, flags=re.M))
        bad = sorted(set(RID.findall(" ".join(flds.values()))) - ok)
        if bad:
            err("%s (feature %s) names %s outside the feature's predecessor closure (add the edge or drop the name)" % (
                e, fid, ", ".join(bad)))
        uses_methods = confirmatory(flds) or bool((exps.get(e) or {}).get("methods"))
        if CALIBRATION in byid and fid != CALIBRATION and uses_methods and CALIBRATION not in ancestors(fid):
            err("%s has a confirmatory primary but its feature %s does not depend on the statistics library validation "
                "%s" % (e, fid, CALIBRATION))
    named = {x for f in feats for x in f["experiments"]}
    if named != set(ent):
        err("experiments not 1:1: proposal-only %s, entries-only %s" % (sorted(named - set(ent)),
                                                                        sorted(set(ent) - named)))
    for kw in ("Freeze rule", "Holm", "Wilson", "No listening", "no human participants", "Evidence weight",
               "Claim family (Holm)", "raw p", "computed once, in the evidence pack (R6-090)", "wrong_build",
               "evidence build", "Claim-table rules", "binary sha256", "reanalysis", "check"):
        if kw.lower() not in text.lower():
            err("conventions miss " + kw)
    # prompts
    ptext = read(os.path.join(ROOT, "prompts.md"))
    pre = check_preamble(ptext)
    secs = re.split(r"^## (R6-\d{3}) - .*$", ptext, flags=re.M)
    sec = {secs[k]: secs[k + 1] for k in range(1, len(secs) - 1, 2)}
    if list(sec) != ids:
        err("prompts.md sections %d do not match features %d in order" % (len(sec), len(ids)))
    for i, body in sec.items():
        f = byid.get(i)
        if not f:
            continue
        if '<a id="%s"></a>' % f["speckit_prompts"].split("#")[1] not in ptext:
            err(i + " anchor missing")
        for h in BRIEF + (["Experiment"] if f["experiments"] else []):
            if not re.search(r"^- \*\*%s[^*]*\*\*: \S" % re.escape(h), body, flags=re.M):
                err("%s brief missing %s" % (i, h))
        if pre and "preamble (sha256 `%s`)" % pre["sha"] not in body:
            err("%s does not reference the preamble by its sha256" % i)
        if pre:
            rep_lines = [ln for ln in pre["lines"] if ln in body]
            if rep_lines:
                err("%s repeats preamble text: %s" % (i, rep_lines[0][:70]))
        heads = re.findall(r"^#### (\d)\. /speckit-(\w+)$", body, flags=re.M)
        if [s for _, s in heads] != SKILLS or [int(n) for n, _ in heads] != list(range(1, 9)):
            err(i + " prompts not the eight skills in order")
        if not re.search(r"^#### 4\. /speckit-checklist$.*^##### 4\.1 Checklist review.*^#### 5\. /speckit-tasks$",
                         body, flags=re.M | re.S):
            err(i + " lacks the checklist review as step 4.1 between checklist and tasks")
        blocks = re.findall(r"```text\n(.*?)\n```", body, flags=re.S)
        if len(blocks) != 8:
            err(i + " needs 8 fenced prompts")
        for s, b in zip(SKILLS, blocks):
            if not b.startswith("/speckit-%s {mg_id} (%s)" % (s, i)):
                err("%s prompt %s does not start with its command, {mg_id} and R6 id" % (i, s))
        if len(blocks) != 8:
            continue
        if "SPECIFY_FEATURE_DIRECTORY={spec_dir}" not in blocks[0]:
            err(i + " specify prompt does not pass SPECIFY_FEATURE_DIRECTORY")
        if blocks[1].count("\nQ") > 5:
            err(i + " clarify prompt has more than 5 questions")
        impl = blocks[6]
        if f["kind"] == "research-only":
            for kw in ("governance|docs", "cmake --preset windows-msvc"):
                if kw not in impl:
                    err("%s research-only implement lacks %s" % (i, kw))
        else:
            for kw in ("windows-msvc-release", "windows-msvc-core-release", "-j 8", "belownormal", "no Debug"):
                if kw not in impl:
                    err("%s implement prompt lacks %s" % (i, kw))
        m = re.search(r"Total Tests: (\d+)\.", impl)
        exact = [t for t in tables[i]["tests"] if not t.endswith(".")] if i in tables else []
        if i in tables and len(exact) == len(tables[i]["tests"]):
            if not m or int(m.group(1)) != len(exact):
                err("%s implement count check does not equal its %d named tests" % (i, len(exact)))
        if "R6RX=" not in impl or "-N -R" not in impl:
            err(i + " implement prompt lacks the count check or the escaped run regex")
        if pre and is_gui_files(f["files"]) != ("gui" in blocks[3]):
            err("%s checklist accessibility domain does not match its GUI files" % i)
        if f["experiments"]:
            for x in f["experiments"]:
                want = "%s (experiments-r6.md#%s, entry sha256 `%s`)" % (x, x.lower(), hashes.get(x, "?"))
                if want not in body:
                    err("%s does not cite %s with its current entry sha256" % (i, x))
                if x not in blocks[5]:
                    err("%s analyze prompt does not compare with %s" % (i, x))
                if "run_experiment.py %s" % x not in impl:
                    err("%s implement prompt does not run %s" % (i, x))
                elif not re.search(r"run_experiment\.py %s --bin-root \{main\}/out/r6-evidence/" % x, impl):
                    err("%s implement prompt runs %s without --bin-root on the evidence build (P6, RP-171 F5)" % (i, x))
    for bad in ("Co-Authored-By", "Generated with", "Owner gate", "or by a shipped, tested instrument"):
        for name, t in (("prompts.md", ptext), ("experiments-r6.md", text)):
            if bad.lower() in t.lower():
                err("%s contains %s" % (name, bad))
    # Review 4: R6-060 backing rule word for word; engineering paths; autocreator path.
    import r6_features  # noqa: E402
    rule = r6_features.BACKING_RULE
    if "R6-060" in tables:
        s60 = tables["R6-060"]["scope"]
        if rule not in s60:
            err("R6-060 scope does not state the backing rule of round6-plan.md word for word")
        if "or census" in s60 or "R6-058" in feature_text(tables["R6-060"]) or "R6-082" not in s60:
            err("R6-060 must name R6-082 as renderer and neither 'or census' nor R6-058")
    rendered = {"prompts.md": ptext, "experiments-r6.md": text,
                "ledger-proposal.json": read(os.path.join(ROOT, "ledger-proposal.json"))}
    plan_p0 = os.path.join(ROOT, "round6-plan.md")
    if os.path.exists(plan_p0):
        rendered["round6-plan.md"] = read(plan_p0)
        if rule not in rendered["round6-plan.md"]:
            err("round6-plan.md lacks the backing rule text")
        for kw in ("primaries one-sided in the registered direction; secondaries two-sided unless stated",
                   "snapshot 2026-12-04 (UTC); refresh at owner start", "Holm across all registered primaries"):
            if kw not in rendered["round6-plan.md"]:
                err("round6-plan.md lacks '%s'" % kw)
        ext = rendered["round6-plan.md"].split("## Optional extensions", 1)[-1].split("\n## ", 1)[0]
        for fid in re.findall(r"former (R6-\d{3})", ext):
            if fid in byid:
                err("%s is listed as an optional extension but is still a feature in the batches" % fid)
    # RP-171 F4, F13, F14: shared output paths, docs/lab ownership and the entry field count.
    if HERE not in sys.path:
        sys.path.insert(0, HERE)
    from r6_features import ENTRY_FIELD_LABELS
    for name, body in rendered.items():
        for m in SHARED_OUT.finditer(body):
            if not m.group(1):
                err("%s names %s without the {main}/ prefix (shared outputs live in the main checkout, P1)" % (
                    name, m.group(0)))
                break
        for m in R6_PATH.finditer(body):
            if not m.group(1).startswith(R6_RESEARCH_INPUTS):
                err("%s names docs/lab/round6/%s, which is not a research input (engineering outputs go under "
                    "docs/lab/engineering/)" % (name, m.group(1)))
                break
        for m in FIELD_COUNT.finditer(body):
            if int(m.group(1) or m.group(2)) != len(ENTRY_FIELD_LABELS):
                err("%s says '%s' but an experiment entry has %d fields" % (name, m.group(0), len(ENTRY_FIELD_LABELS)))
                break
    # Engineering also owns the folders it moved there on 2026-12-04 (main 78981e52): docs/lab/owner (read by
    # governance.owner_scripts and the ledger) and docs/lab/catalog (written by catalog_tool).
    eng_lab = ("docs/lab/engineering/", "docs/lab/owner/", "docs/lab/catalog/")
    for f in feats:
        for path in f["files"]:
            if path.startswith("docs/lab/") and not path.startswith(eng_lab):
                err("%s writes %s, outside the engineering folders %s (the rest of docs/lab is research-owned)" % (
                    f["id"], path, ", ".join(eng_lab)))
    # RP-171 F12: a feature consumes what its Data and fixtures field names, so the producer is in its closure.
    for i, t in tables.items():
        if i in byid:
            bad = sorted(set(RID.findall(t["fixtures"])) - ancestors(i) - {i})
            if bad:
                err("%s Data and fixtures names %s outside its predecessor closure" % (i, ", ".join(bad)))
    # RP-171 F1, F2: the key-parser merge has an owner before the freeze; R6-003 prints the source commit.
    if FREEZE in byid:
        if KEY_PARSER_OWNER not in byid or KEY_PARSER_OWNER not in ancestors(FREEZE):
            err("the prompt key-parser merge owner %s is missing or does not precede %s" % (KEY_PARSER_OWNER, FREEZE))
        elif "fix/r5-prompt-key-parser" not in feature_text(tables[KEY_PARSER_OWNER]):
            err("%s does not name fix/r5-prompt-key-parser" % KEY_PARSER_OWNER)
    # RP-171 (RP-170): the stable-goldens feature precedes every other build feature that edits tests/.
    early = (GOLDENS, PROCESS_TOOLING)
    bidx = {x: b["index"] for b in prop["batches"] for x in b["features"]}
    for e in early:
        if e not in byid:
            err("early feature %s (stable goldens or process tooling) is missing" % e)
            continue
        if set(byid[e]["predecessors"]) - {"R6-001"}:
            err("%s must depend only on the bootstrap R6-001" % e)
        if bidx.get(e) != 2:
            err("%s must be batched right after the bootstrap (batch 2), is in batch %s" % (e, bidx.get(e)))
        for f in feats:
            if (f["id"] not in early and f["kind"] == "build" and any(x.startswith("tests/") for x in f["files"])
                    and e not in ancestors(f["id"])):
                err("%s edits %s but does not depend on %s" % (
                    f["id"], ", ".join(x for x in f["files"] if x.startswith("tests/")), e))
    # RP-171 (RP-169): every experiment CLI step names a command owned by a build feature in the closure.
    from r6_features import STUDIO_STEPS

    def owns(i, frag):
        """A build feature owns `studio <group> <verb>` when its text names the group with that verb within the next
        400 characters (owners write alternations such as `studio validity metamorphic|levels|matrix`)."""
        t = tables.get(i)
        if not t or t["kind"] != "build":
            return False
        text = " ".join([t["scope"], t["plan"], t["accept"]])
        w = frag.split()
        if w[0] != "studio" or len(w) < 3:
            return frag in text
        head = "studio " + w[1]
        return any(re.search(r"\b%s\b" % re.escape(w[2]), text[m.end():m.end() + 400])
                   for m in re.finditer(re.escape(head) + r"\b", text))
    for f in feats:
        if f["kind"] != "experiment":
            continue
        anc = ancestors(f["id"])
        steps = [c for x in f["experiments"] for c in STUDIO_STEPS.get(x, [])]
        body = feature_text(tables[f["id"]]) + " " + " ".join(ent.get(x, "") for x in f["experiments"])
        steps += ["studio " + " ".join(w for w in m if w) for m in STUDIO_CMD.findall(body)]
        for c in sorted(set(steps)):
            frag = c.replace(" ... ", " ").split(" --")[0] if c.startswith("studio") else c.split(" ... ")[-1]
            if not any(owns(a, frag) for a in anc):
                err("%s experiment step `%s` names no command owned by a build feature in its closure" % (f["id"], c))
    if VERSION_FEATURE in tables and "source commit" not in tables[VERSION_FEATURE]["accept"]:
        err("%s acceptance does not print the source commit the runner and %s check" % (VERSION_FEATURE, FREEZE))
    for name, body in rendered.items():
        for m in BAD_AUTOCREATOR.finditer(body):
            err("%s names autocreator.md without docs/lab/engineering/ (at %d)" % (name, m.start()))
            break
        m = ENG_OUTPUT_UNDER_R6.search(body)
        if m:
            err("%s puts an engineering output under docs/lab/round6/: %s" % (name, m.group(0)))
    if "primaries one-sided in the registered direction; secondaries two-sided unless stated" not in text:
        err("experiments-r6.md conventions lack the sidedness rule")
    # plan coverage (RP-159)
    plan_p = os.path.join(ROOT, "round6-plan.md")
    if os.path.exists(plan_p):
        plan = read(plan_p)
        for r, t in gap.items():
            if t != "none" and r not in plan:
                err("round6-plan.md does not map " + r)
        for t in themes:
            if not re.search(r"^### %s\b" % t, plan, flags=re.M):
                err("round6-plan.md lacks theme section " + t)
        for kw in ("Hypothesis", "Falsifier", "Baselines and ablations", "Cost class", "Why worth building",
                   "Results back to the paper"):
            if plan.count("**%s**" % kw) < len(themes):
                err("round6-plan.md: field %s not in every theme" % kw)
        for kw in ("Paper v2 evidence pack", "Full autonomy", "Scriptable studio CLI", STUDIO_CLI, "scripts/experiments/evidence.py",
                   "only through a `contrast` entry with a claim family", "Holm is computed once", "evidence build",
                   "never on binary sha256", "frozen in R6-002"):
            if kw not in plan:
                err("round6-plan.md lacks " + kw)
        for bad in ("Owner gate", "Owner-gated", "or by a shipped, tested instrument"):
            if bad in plan:
                err("round6-plan.md contains " + bad)
    check_rp175(ent, exps, text, ptext, sec, plan if os.path.exists(plan_p) else "")
    print("features %d, batches %d, experiments %d, prompt sections %d, gapped reasons %d covered %d" % (
        len(feats), len(prop["batches"]), len(ent), len(sec), n_gapped, len(covered & set(gap))))
    for w in warnings:
        print("WARNING " + w)
    for e in errors:
        print("ERROR " + e)
    print("errors: %d" % len(errors))
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
