"""Render the Round 6 proposal artefacts from one table (RP-160, RP-161, RP-162).

Usage: python -I docs/lab/round6/tools/build_proposal.py
Writes docs/lab/round6/ledger-proposal.json, docs/lab/round6/experiments-r6.md, docs/lab/round6/prompts.md and
docs/lab/round6/round6-plan.md. The base tables (r6_features, r6_experiments, r6_themes) are loaded first, then every
module in blocks/ in filename order; their F/X/th calls append to the same tables. Deterministic: same tables, same bytes.
"""
import hashlib
import importlib
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from r6_features import (FEATURES, THEMES, ENG, AUTOCREATOR, EVIDENCE_ROOT, CONFIGS, MAIN, TREE_CHECK, ENTRY_FIELD_LABELS, STUDIO_STEPS, GOLDENS, PROCESS_TOOLING, BACKING_RULE, HOLM_M,  # noqa: E402
                         HOLM_ROUND, REUSE_KEY, KEY_PARSER, NO_NEW_EXIT)
from r6_experiments import E as EXPERIMENTS  # noqa: E402
import r6_themes  # noqa: E402,F401


def load_blocks():
    bdir = os.path.join(HERE, "blocks")
    if not os.path.isdir(bdir):
        os.makedirs(bdir)
    init = os.path.join(bdir, "__init__.py")
    if not os.path.exists(init):
        open(init, "w", encoding="utf-8").close()
    names = sorted(n[:-3] for n in os.listdir(bdir) if n.endswith(".py") and n != "__init__.py")
    for n in names:
        importlib.import_module("blocks." + n)
    return names


BLOCKS = load_blocks()
FEATURES.sort(key=lambda f: f["n"])
EXPERIMENTS.sort(key=lambda e: e["id"])

ROOT = os.path.dirname(HERE)  # docs/lab/round6
REPO = os.path.dirname(os.path.dirname(os.path.dirname(ROOT)))
R6_DOCS = "docs/lab/round6"  # single source for every Round 6 path rendered below
R6_CLI = "R6-061"
# Features whose presence in a feature's ancestry means it reads recorded LLM data (the R6-220 corpus loader;
# the former cassette stack R6-106..R6-112 was cut).
RECORDED_ROOTS = ("R6-220",)
RECORDED_RX = re.compile(r"\breplay (arm|stratum|cell)|\(replay\)|replay of stored|recorded (LLM |redacted |Round 5 |MG-286 )?"
                         r"(plans?|responses?|cells?|transcripts?|runs?)\b|cells\.jsonl", re.I)
HIST = 643
BUILD_CAP, DOC_CAP = 6, 2
EXP = {e["id"]: e for e in EXPERIMENTS}
SKILLS = ["specify", "clarify", "plan", "checklist", "tasks", "analyze", "implement", "converge"]


def rid(n):
    return "R6-%03d" % n


def slugify(name):
    return re.sub(r"[^a-z0-9]+", "-", name.lower()).strip("-")[:48].strip("-")


def ctest_regex(tests):
    return "^(" + "|".join(re.escape(t) for t in tests) + ")"


def anchor(f):
    return "r6-%03d" % f["n"]


# RP-182: the shared experiment modules gather many small planned scripts; features add separate functions to them,
# so a shared module alone is not a file conflict (the batches keep the order they had with one file per script).
SHARED_MODULES = {"scripts/experiments/%s.py" % m for m in ("stats", "corpus", "evidence", "studio", "validity")}


def conflicts(a, b):
    a = [x for x in a if x not in SHARED_MODULES]
    b = [y for y in b if y not in SHARED_MODULES]
    for x in a:
        for y in b:
            if x == y or x.startswith(y.rstrip("/") + "/") or y.startswith(x.rstrip("/") + "/"):
                return True
    return False


def batches(feats):
    done = set(["MG-643"])
    # RP-171: the stable-goldens feature goes first among the ready features (earliest batch after the bootstrap).
    # RP-173: the test-hardening feature goes next, so its tests exist before later features build on Round 5 behaviour.
    left = sorted(feats, key=lambda f: 0 if rid(f["n"]) in (GOLDENS, PROCESS_TOOLING) else 1 if rid(f["n"]) == HARDENING else 2)
    out = []
    while left:
        cur, nb, nd = [], 0, 0
        for f in left:
            if not all(p in done for p in f["preds"]):
                continue
            doc = f["kind"] == "research-only"
            if (doc and nd >= DOC_CAP) or (not doc and nb >= BUILD_CAP):
                continue
            if any(conflicts(f["files"], g["files"]) for g in cur):
                continue
            cur.append(f)
            nd += doc
            nb += not doc
        if not cur:
            # Cycle or unresolved predecessor (for example a block not yet written): render the rest as one last batch
            # so validate_round6.py reports every unresolved predecessor by name.
            print("WARNING batching stalled (cycle or unresolved predecessor): %s" % " ".join(rid(f["n"]) for f in left))
            out.append(left)
            break
        out.append(sorted(cur, key=lambda f: f["n"]))
        done.update(rid(f["n"]) for f in cur)
        left = [f for f in left if f not in cur]
    return out


HARDENING = "R6-251"  # RP-173 test hardening, first batch its predecessors allow

RELEASE_CORE = ["R6-076", "R6-078", "R6-080", "R6-081", "R6-083", "R6-086"]
# D1 "Paper v2 evidence pack": besides the pipeline and every experiment, the pack needs the studio CLI shipped as a
# product feature (R6-061), the recorded-plan corpus (R6-220) and the feature that owns scripts/experiments/evidence.py
PACK_CORE = ["R6-061", "R6-220"]
REPRODUCE_OWNER = "R6-243"  # owns `evidence.py reproduce` (RP-182: was the owner of scripts/r6/reproduce.py)


def optional(f):
    """Optional, non-blocking features (for example the operator-authored arm, D3 M12) never gate the pack or the round."""
    return bool(f.get("optional")) or "optional" in f["name"].lower()


def _reaches(by, i, target, seen):
    if i == target:
        return True
    if i in seen or i not in by:
        return False
    seen.add(i)
    return any(_reaches(by, p, target, seen) for p in by[i]["preds"])


def finalize_release(feats):
    """R6-090 (the Paper v2 evidence pack, lead decision D1) is computed centrally, after every block has loaded: its
    table predecessors, plus the pipeline features RELEASE_CORE, the studio CLI and the recorded-plan corpus (PACK_CORE),
    the owner of scripts/experiments/evidence.py, plus every experiment feature that is not optional; any candidate that itself
    depends on R6-090 is left out (it would be a cycle). R6-060 is finalized afterwards and so follows R6-090. A claim
    reason counts as newly backed in the pack only through a contrast entry with a claim family that lists the reason in
    its moves and whose support predicate holds on the Holm-adjusted p computed once in R6-090."""
    by = {rid(f["n"]): f for f in feats}
    if "R6-090" not in by:
        return
    cand = set(by["R6-090"]["preds"]) | {i for i in RELEASE_CORE + PACK_CORE if i in by}
    cand |= {i for i, f in by.items() if f["kind"] == "experiment"}
    cand |= {REPRODUCE_OWNER} if REPRODUCE_OWNER in by else set()
    cand = {i for i in cand if i == "MG-643" or (i in by and not optional(by[i]))}
    cand.discard("R6-090")
    by["R6-090"]["preds"] = sorted(i for i in cand if i == "MG-643" or not _reaches(by, i, "R6-090", set()))


CALIBRATION = "R6-127"  # statistics library validation (D4 reshape of the former E40 calibration entry)
FREEZE = "R6-230"  # evidence build freeze (review 3 F1): one recorded build between the build phase and the run phase
RUNNER = "R6-002"  # preregistered runner; its frozen file also freezes the claim-table rules (review 3 F4)
E26_FEATURE = "R6-087"  # E26 end-to-end rerun; placed after every other experiment feature (review 3 finding 6)
MOVING_WEIGHT = "contrast"  # the only evidence weight that can move a claim reason (with a family, review 3 F2/F4)
# Review 4: the desktop operator client (T30) and the sealed holdout authoring must exist before the registered runs.
OPERATOR_CLIENT = ("R6-181", "R6-182", "R6-184", "R6-185", "R6-196")
HOLDOUT_AUTHORING = "R6-245"
LEAD_FEATURES = ("R6-001", "R6-060")  # lead features: exempt from P2's ban on writes to shared state


def confirmatory_entries():
    """Entries that use a statistical method R6-127 must validate: an inferential primary by the validator's shared rule,
    or any entry that lists methods."""
    import validate_round6
    return {e["id"] for e in EXPERIMENTS if e.get("methods") or validate_round6.confirmatory(
        {"Units, sample size and power or precision": e["units"], "Analysis plan": e["analysis"]})}


def finalize_fixtures(feats):
    """RP-171 F12: a feature that names another R6 feature in its Data and fixtures field consumes that feature's
    output, so the producer must be in its predecessor closure (batch order alone is not a dependency). The edge is
    added unless the producer itself depends on the consumer (a cycle the validator reports)."""
    by = {rid(f["n"]): f for f in feats}
    for i, f in by.items():
        for ref in sorted(set(re.findall(r"R6-\d{3}", f["fixtures"])) - {i}):
            if ref not in by or _reaches(by, i, ref, set()) or _reaches(by, ref, i, set()):
                continue
            f["preds"] = f["preds"] + [ref]


def finalize_goldens(feats):
    """RP-170/RP-171: the stable-goldens feature runs right after the bootstrap, and every other build feature that
    edits files under tests/ depends on it, so no later golden is pinned the old way."""
    by = {rid(f["n"]): f for f in feats}
    early = [x for x in (GOLDENS, PROCESS_TOOLING) if x in by]
    for i, f in by.items():
        if i in early or f["kind"] != "build" or not any(p.startswith("tests/") for p in f["files"]):
            continue
        for x in early:
            if x not in f["preds"] and not _reaches(by, x, i, set()):
                f["preds"] = f["preds"] + [x]


def finalize_freeze(feats):
    """Review 3 F1 and review 4 (two phases, one frozen evidence build): R6-230 builds and records the one evidence
    build. Its predecessors are generated: the table minimum, the operator client features OPERATOR_CLIENT, the sealed
    holdout authoring, and every pre-freeze feature that changes a build, i.e. every product feature (kind build, files under src/ or include/, a CMakeLists file or the presets; experiment and
    research-only features never change the build), and every experiment feature depends on it, so every registered run
    happens on that build. A product feature that already descends from an experiment feature cannot precede R6-230
    without a cycle; it is left out with a warning and the validator reports it. Optional features never gate R6-230."""
    import validate_round6
    by = {rid(f["n"]): f for f in feats}
    if FREEZE not in by:
        print("WARNING %s (evidence build freeze) is not in the tables yet; freeze edges skipped" % FREEZE)
        return
    exps = {i for i, f in by.items() if f["kind"] == "experiment"}
    want, late = set(by[FREEZE]["preds"]) | {i for i in OPERATOR_CLIENT + (HOLDOUT_AUTHORING,) if i in by}, []
    for i, f in by.items():
        if i == FREEZE or optional(f) or not validate_round6.is_product(f["kind"], f["files"]):
            continue
        if _reaches(by, i, FREEZE, set()) or any(_reaches(by, i, x, set()) for x in exps):
            late.append(i)
            continue
        want.add(i)
    by[FREEZE]["preds"] = sorted(want)
    if late:
        print("WARNING product features after an experiment or after %s, not frozen into the evidence build: %s" % (
            FREEZE, " ".join(sorted(late))))
    for i in sorted(exps):
        f = by[i]
        if FREEZE in f["preds"] or _reaches(by, FREEZE, i, set()):
            continue
        f["preds"] = f["preds"] + [FREEZE]


def finalize_e26(feats):
    """Review 3 finding 6: E26 reruns every registered entry, so its feature (R6-087) depends on every other non-optional
    experiment feature (skipping its own descendants). When the tables fold E26 into R6-090 and drop R6-087, nothing is
    needed: R6-090 already depends on every experiment feature."""
    by = {rid(f["n"]): f for f in feats}
    if E26_FEATURE not in by:
        return
    add = [i for i, f in sorted(by.items()) if f["kind"] == "experiment" and i != E26_FEATURE and not optional(f)
           and i not in by[E26_FEATURE]["preds"] and not _reaches(by, i, E26_FEATURE, set())]
    by[E26_FEATURE]["preds"] = by[E26_FEATURE]["preds"] + add


def finalize_calibration(feats):
    """Second review N5 and D4: the statistics library validation (R6-127) must finish before any confirmatory Round 6
    analysis uses a method, so R6-127 is made a predecessor of every experiment feature whose entry has a confirmatory
    primary (skipping R6-127 itself and any feature R6-127 depends on, which would be a cycle). The R6-002 runner also
    refuses a method that R6-127 has not validated."""
    by = {rid(f["n"]): f for f in feats}
    if CALIBRATION not in by:
        return
    conf = confirmatory_entries()
    for i, f in by.items():
        if i == CALIBRATION or f["kind"] != "experiment" or not set(f["experiments"]) & conf:
            continue
        if CALIBRATION in f["preds"] or _reaches(by, CALIBRATION, i, set()):
            continue
        f["preds"] = f["preds"] + [CALIBRATION]


def finalize_integration(feats):
    """R6-060 closes the round: it depends on every other feature except R6-001 (reached transitively), optional
    features (they may end not_run without blocking anything) and any feature that itself depends on R6-060 (which
    would be a cycle the validator reports)."""
    by = {rid(f["n"]): f for f in feats}
    if "R6-060" not in by:
        return

    def reaches(i, target, seen):
        if i == target:
            return True
        if i in seen or i not in by:
            return False
        seen.add(i)
        return any(reaches(p, target, seen) for p in by[i]["preds"])
    others = [i for i in sorted(by) if i not in ("R6-001", "R6-060") and not optional(by[i])
              and not reaches(i, "R6-060", set())]
    by["R6-060"]["preds"] = others


def record(f):
    i = rid(f["n"])
    slug = "r6-%03d-%s" % (f["n"], slugify(f["name"]))
    acc = f["accept"] + '; `ctest --preset windows-msvc-release -R "%s"` passes' % ctest_regex(f["tests"])
    if f["experiments"]:
        acc += ("; done when the registered analysis of %s ran on the evidence build (%s) and its result, including a "
                "null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source "
                "commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw "
                "p of an inferential primary - never conditional on support; not_run is a blocker" % (
                    ", ".join(f["experiments"]), FREEZE))
    return {
        "id": i, "name": f["name"], "phase": f["phase"], "predecessors": f["preds"], "slug": slug,
        "spec_path": "specs/" + slug, "scope": f["scope"], "acceptance": acc, "state": "pending", "attempts": 0,
        "source_revision": None, "started_utc": None, "updated_utc": None, "checks": [], "evidence": [],
        "blocker": f["blocker"], "divergence": None, "notes": [],
        "real_validation": {"state": "not_applicable"},
        "next_action": "bind feature and execute actual SpecKit workflow",
        "speckit_prompts": R6_DOCS + "/prompts.md#" + anchor(f),
        "paper_claims": f["reasons"], "theme": f["theme"], "experiments": f["experiments"],
        "evidence_expected": f["evidence"], "files": f["files"], "kind": f["kind"], "cost": f["cost"],
    }


def render_proposal(feats, bl):
    recs = [record(f) for f in feats]
    rationale = {}
    for k, b in enumerate(bl, 1):
        nb = sum(f["kind"] != "research-only" for f in b)
        rationale[k] = "%d build/experiment + %d research-only; no shared file area; every predecessor in an earlier batch" % (
            nb, len(b) - nb)
    return {
        "format": "midigenesis.round6.ledger_proposal",
        "historical_count": HIST, "new_count": len(recs), "cumulative_count": HIST + len(recs),
        "plan": AUTOCREATOR, "owner_plan": R6_DOCS + "/round6-plan.md",
        "warning": ("Research proposal, not a ledger record. Placeholder ids R6-NNN; engineering assigns MG ids when the "
                    "owner starts Round 6 and applies the records once with `python scripts/ledger.py extend`; never "
                    "re-append. Assign MG ids in `mg_order` (batch order), not in R6 number order: `scripts/ledger.py validate` requires "
                    "every predecessor earlier in the plan, and later R6 numbers feed early batches. Proposal-only keys to strip or move into notes: speckit_prompts, paper_claims, theme, "
                    "experiments, evidence_expected, files, kind, cost. Shared append-only registries (CMake source "
                    "lists, ctest registration, MCP tool table, CLI command table) are not file areas: the lead merges "
                    "their one-line appends."),
        "themes": THEMES,
        "batches": [{"index": k, "features": [rid(f["n"]) for f in b], "rationale": rationale[k]}
                    for k, b in enumerate(bl, 1)],
        "mg_order": [rid(f["n"]) for b in bl for f in sorted(b, key=lambda f: f["n"])],
        "features": recs,
    }


# ------------------------------------------------------------------ experiments-r6.md
FIELDS = [("rq", "Research question"), ("targets", "Claims and reasons"), ("weight", "Evidence weight"),
          ("family", "Claim family (Holm)"), ("moves", "Claim reasons it may move"), ("features", "Features"),
          ("design", "Design (arms, baselines, ablations)"), ("configs", "Build configuration per arm"),
          ("units", "Units, sample size and power or precision"),
          ("primary", "Primary metric"), ("secondary", "Secondary metrics"), ("analysis", "Analysis plan"),
          ("methods", "Methods (R6-127 ids)"), ("fallback", "Fallback method"), ("support_rule", "Support predicate"),
          ("stopping", "Stopping rule"), ("exclusions", "Exclusion rules"), ("seeds", "Seeds and pinning"),
          ("cost", "Cost class"), ("falsifier", "Falsifier"), ("back_support", "Back to the paper if supported"),
          ("null", "Back to the paper if null"), ("contrary", "Back to the paper if contrary")]
assert [lab for _, lab in FIELDS] == ENTRY_FIELD_LABELS, "FIELDS and r6_features.ENTRY_FIELD_LABELS differ"
# Evidence weights (lead decisions D2 and review 3 F2/F4). Only `contrast` with a family can move claim reasons.
WEIGHT_TEXT = {
    "contrast": "a registered inferential comparison between arms, or against a registered null or baseline, on sampled "
                "units, with exactly one directional p for the primary; with a claim family it may move the claim "
                "reasons listed in its `moves` field, without a family it moves nothing",
    "census": "descriptive counts and proportions over a frozen set; no interval, no p, never moves a claim reason",
    "check": "pass or fail of an invariant against a threshold frozen before the run (a verification census); reported "
             "as a check, never moves a claim reason",
    "by_construction": "the result follows from how the instrument or the input is built (for example a planted "
                       "transform it is designed to find); reported as a check, never moves a claim reason",
    "reanalysis": "re-analysis of units already analysed before Round 6 (for example X8's 183 recorded plans and the 30 "
                  "tuning prompts); descriptive, no family, never moves a claim reason",
}
WEIGHTS = tuple(WEIGHT_TEXT)
NO_FAMILY = "none (no inferential p)"
NO_MOVES = "none (cannot move a claim reason)"
BACK_KEYS = ("back_support", "if_support", "supported")  # back-to-the-paper text when `support` holds the predicate
RULE_KEYS = ("support_rule", "support_predicate", "predicate")  # one-line support predicate on the primary


def back_support(e):
    """'Back to the paper if supported' text: `support` unless the table stores it under one of BACK_KEYS."""
    for k in BACK_KEYS:
        if e.get(k):
            return e[k]
    return e.get("support") or ""


def support_rule(e):
    """One-line support predicate on the primary (review 3 F4), e.g. 'holm_p < 0.05 and effect > 0'."""
    for k in RULE_KEYS:
        if e.get(k):
            return e[k]
    if any(e.get(k) for k in BACK_KEYS):  # the table moved the back-to-paper text, so `support` is the predicate
        return e.get("support") or ""
    return ""
ENTRY_RULE = ("entry sha256 = sha256 of the UTF-8 text from the entry's `## Exx` line up to, not including, the next line "
              "starting with `## `, with trailing newlines removed")


def entry_hashes(text):
    """Per-entry sha256 by ENTRY_RULE (shared with validate_round6.py and the R6-002 runner's freeze check)."""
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


def _field(e, k):
    v = back_support(e) if k == "back_support" else support_rule(e) if k == "support_rule" else e.get(k)
    if not v:
        return {"family": NO_FAMILY, "moves": NO_MOVES, "methods": "none", "fallback": "none",
                "support_rule": "none"}.get(k, "")
    return ", ".join(v) if isinstance(v, (list, tuple)) else v


def render_entries():
    L = []
    for e in EXPERIMENTS:
        L += ["## %s" % e["id"], "", "**%s**" % e["title"], ""]
        for k, label in FIELDS:
            L.append(("- **%s**: %s" % (label, _field(e, k))).rstrip())
        L.append("")
    return L


def render_experiments():
    body = render_entries()
    hashes = entry_hashes("\n".join(body))
    L = ["# Round 6 experiment preregistration (RP-162)", "",
         "Research proposal. Engineering runs each entry as the Round 6 feature named in it; the research lead alone "
         "changes the paper. Rendered from `%s/tools/r6_experiments.py` by `build_proposal.py`." % R6_DOCS, "",
         "## Conventions (binding for every entry)", "",
         "- Freeze rule: each entry is frozen by its %s. The registered hash is the one in the Index below (and in the "
         "feature's prompt); the R6-002 runner recomputes it and refuses a run whose entry hash differs; every later "
         "change is a logged deviation in `deviations.md` of the entry's result directory, reported with the result."
         % ENTRY_RULE,
         "- Paths in frozen entries (RP-182, 2026-12-05): entries keep the `scripts/r6/...` paths they were frozen with; "
         "main 4a585afd5 moved that folder to the flat `scripts/experiments/` layout, and "
         "`docs/lab/round6/experiments-path-map.md` gives the current file for every old path (for example "
         "`scripts/r6/corpus/loader.py` is `scripts/experiments/corpus.py`). A rename is not a deviation and is never "
         "refrozen.",
         "- Evidence weight (lead decision D2, review 3): %s. A claim reason counts as newly backed in the Paper v2 "
         "evidence pack only through a `contrast` entry with a claim family that lists the reason in its `moves` field "
         "and whose support predicate holds on the Holm-adjusted p; census, check, by_construction and reanalysis "
         "entries are reported as descriptions or checks and never move a claim." % "; ".join(
             "`%s` (%s)" % (k, v) for k, v in WEIGHT_TEXT.items()),
         "- Statistics contract (machine-readable, review 3 F4): every entry states `Methods (R6-127 ids)` (the method "
         "ids of the R6-127 validated list it uses), `Fallback method` (a validated method id or `descriptive`, used only "
         "as a logged deviation when the runner refuses the first method), `Claim family (Holm)` (a claim reason such as "
         "C13-R3, never a whole claim), `Claim reasons it may move` and `Support predicate` (one line on the primary, for "
         "example `holm_p < 0.05 and effect > 0`). An entry with an inferential primary (weight contrast and a registered "
         "test) needs all five; an entry without an inferential p has no family; a contrast entry without a family and "
         "every census, check, by_construction or reanalysis entry moves nothing. The family is one of the entry's moves.",
         "- Alpha 0.05; primaries one-sided in the registered direction; secondaries two-sided unless stated. Power and "
         "MDE statements refer to the one-sided primary test. One primary metric and one p per primary; secondaries are "
         "Holm-corrected within the entry. Each result file records the raw p of its primary only (and the raw outcome of "
         "the support predicate evaluated on it). Holm across a claim family is computed once, in the evidence pack "
         "(R6-090), over the preregistered members of the family: %s. %s. No recorded result is ever re-evaluated or "
         "edited, and the pack reports the adjusted decision beside the raw p." % (HOLM_M, HOLM_ROUND),
         "- Claim-table rules (the support thresholds and how a reason aggregates the outcomes of several entries) are "
         "frozen in the R6-002 runner's frozen file before any registered run; R6-002 precedes every experiment feature.",
         "- Sampled proportions: Wilson 95% intervals. Medians and differences: percentile bootstrap, 10,000 resamples, "
         "seed 20261203. Units are fixed before the run and resampled as clusters where items share a song or brief.",
         "- Deterministic censuses and checks of frozen sets report counts and proportions without intervals (a census is "
         "not a sample); a check states its invariant and frozen threshold (a check on sampled planted cases may set its "
         "threshold on an interval bound); census, check, by_construction and reanalysis entries have no family and no p.",
         "- Exit codes: the R6-061 table only (%s)." % NO_NEW_EXIT,
         "- Metrics are diagnostics, not quality judgements. No listening judgements, no human participants, no "
         "fabricated listening. Independent fixtures only; no copied music; no artist imitation.",
         "- Every result states the outcome, the estimate (with interval where the entry samples), the raw p where the "
         "primary is inferential and the minimum detectable effect at the achieved n; null and contrary results are "
         "reported like supporting ones.",
         "- LLM evidence: a deterministic mock arm checks the pipeline only and is never reported as a model result. "
         "Model evidence comes only from recorded data read through the recorded-plan corpus loader (R6-220: the MG-286 "
         "cells, plans and reports and the MG-642 stages) or stored responses, at 0 USD with zero outbound connections; "
         "it covers the recorded model versions, prompts and dates only and is labelled with them; a cell without a "
         "recording is missing, never synthesised. Units X8 already analysed are `reanalysis`. Pair arms within "
         "provider; report intention-to-treat (all cells, failures scored as failures) and per-protocol (accepted only) "
         "separately. A paid or live-local arm is an optional extension (not part of pass; needs a new owner cap). No "
         "silent provider fallback; no automatic resend of uncertain requests.",
         "- Outcomes: `support`, `null` (the analysis ran on data and found no effect at the stated MDE), `contrary`, "
         "`not_estimable` (the data the primary needs do not exist, for example no recording for an arm or a declared "
         "data gate not met; reported with the reason and the coverage table, never as null or 'not distinguished') "
         "or `not_run` (the R6-002 runner refused the analysis, for example `not_run: method_not_validated` or "
         "`not_run: wrong_build`). support, null, contrary and not_estimable complete the feature; not_run is a blocker "
         "naming what is missing.",
         "- Validated methods first: every entry that lists methods or has an inferential primary runs after the "
         "statistics library validation (R6-127) has validated its methods; build_proposal.py makes R6-127 a predecessor "
         "of each such entry's feature, and the R6-002 runner refuses a method R6-127 has not validated.",
         "- Units: n counts distinct cases (briefs, songs, prompts, cells); repeats of a deterministic run are a "
         "determinism check reported separately, never extra trials.",
         "- Two phases, one evidence build (review 3 F1, review 4): every pre-freeze feature that changes a build "
         "merges first (the generated predecessor list of %s, together with the desktop operator client features); then "
         "%s builds once from a detached worktree at the freeze commit into `%s/{%s}` and records %s/evidence-build.json "
         "(per named configuration: preset, extra flags, compiler full version and flags, engine version; fixture-set "
         "hash; parser inputs: %s; binary sha256 informational only). Every experiment feature depends on %s and makes "
         "its registered run, the run of record, only on those binaries (runner option `--bin-root`, each configuration tree "
         "checked through its `midigenesis --version --json`), from a clean committed tree after merging main; the runner refuses any other build "
         "(`not_run: wrong_build`); evidence binaries built in a slot are forbidden. Each entry declares the configuration "
         "of each arm (`Build configuration per arm`). Mock and dry runs before the freeze are allowed and are never of "
         "record. The evidence pack (R6-090) reuses a result when its manifest matches on the reuse key (%s) and "
         "otherwise re-runs the entry on the evidence build; any difference is a finding. E26 reruns every registered "
         "entry on that build after all other experiment features." % (FREEZE, FREEZE, EVIDENCE_ROOT, ",".join(CONFIGS),
                                                                       ENG, KEY_PARSER, FREEZE, REUSE_KEY),
         "- Approvals: no entry waits for a person; every decision a product step would ask for (accepting a plan value, "
         "a flagged merge, an order profile) is an explicit flag or field named in the entry and recorded in the manifest.",
         "- Studio CLI: every run goes through the R6-002 runner, which calls only the studio CLI (R6-061) with JSON in "
         "and out and stable exit codes, so a Claude Code session can script every entry end to end.",
         "- Offline default: zero outbound connections in offline entries; mg_core stays Qt-free.", ""]
    L += ["## Index", "", "| Entry | Title | Weight | Family | Moves | Features | Cost | Entry sha256 |",
          "|---|---|---|---|---|---|---|---|"]
    for e in EXPERIMENTS:
        L.append("| [%s](#%s) | %s | %s | %s | %s | %s | %s | `%s` |" % (
            e["id"], e["id"].lower(), e["title"], e.get("weight") or "MISSING", e.get("family") or "-",
            ", ".join(e.get("moves") or []) or "-", ", ".join(e["features"]), e["cost"], hashes.get(e["id"], "")))
    L.append("")
    L += body
    L += ["## Back to the paper (summary)", "", "| Entry | Weight | Claims/reasons | Support | Null | Contrary |",
          "|---|---|---|---|---|---|"]
    for e in EXPERIMENTS:
        L.append("| %s | %s | %s | %s | %s | %s |" % (e["id"], e.get("weight") or "MISSING", ", ".join(e["targets"]),
                                                    back_support(e), e["null"], e["contrary"]))
    return "\n".join(L) + "\n", hashes


# ------------------------------------------------------------------ prompts.md
def _cmake_modules():
    """(core, qt, other) source modules from src/CMakeLists.txt: MG_CORE_MODULES compile into mg_core; the
    add_subdirectory entries inside if(MIDIGENESIS_BUILD_QT) are the Qt modules; every other src/ directory is a Qt-free
    target outside mg_core (for example cli and mcp, which link mg_core only)."""
    path = os.path.join(REPO, "src", "CMakeLists.txt")
    text = open(path, encoding="utf-8").read()
    m = re.search(r"set\(MG_CORE_MODULES ([^)]*)\)", text)
    if not m:
        raise SystemExit("src/CMakeLists.txt: MG_CORE_MODULES not found")
    core = m.group(1).split()
    blk = re.search(r"if\(MIDIGENESIS_BUILD_QT\)(.*?)endif\(\)", text, flags=re.S)
    qt = re.findall(r"add_subdirectory\((\w+)\)", blk.group(1)) if blk else []
    src = os.path.join(REPO, "src")
    other = sorted(d for d in os.listdir(src) if os.path.isdir(os.path.join(src, d)) and d not in core and d not in qt)
    return core, qt, other


CORE_MODS, QT_MODS, OTHER_MODS = _cmake_modules()

COMMON = ("Fully autonomous: no owner or human step, no listening, no participants, no LM Studio use. No co-author or AI "
          "attribution anywhere (commits, docs, code). mg_core stays Qt-free. Offline by default with zero outbound "
          "connections; no paid provider call (mock arm and recorded data only; paid or live-local arms are optional "
          "extensions outside the Round 6 pass and need a new owner cap); no silent provider fallback or switch; no "
          "automatic resend of uncertain requests. Every studio action an experiment uses runs through the studio CLI "
          "(R6-061) with JSON in and out. `python -I` for every Python call. No force push, no tags or releases.")

OUT_OF_SCOPE = ("Debug builds and Debug tests (the lead's gate compiles Debug); paid or live-local provider calls; edits "
                "to docs/lab/paper/ (the research lead alone changes the paper); writes to .autonomy/ledger.json, the "
                "evidence index or the owner review (except the lead features R6-001 and R6-060, which write that shared state by "
                "design); pushes, tags and releases; any human, listening or participant step")

BUILD = ("cmd //c 'start /belownormal /wait /b cmake --build --preset {p} -j 8 & call exit %^errorlevel%'")
TEST = ("R6RX='{rxc}' cmd //c 'start /belownormal /wait /b ctest --preset {p} -R %R6RX% -j 8 & call exit "
        "%^errorlevel%'")


def cmd_escape(rx):
    """Escape a ctest regex for an unquoted %R6RX% expansion inside cmd (carets protect ^ | & < > in phase 2)."""
    for c in "^|&<>":
        rx = rx.replace(c, "^" + c)
    return rx


def build_preamble():
    core = ", ".join(CORE_MODS)
    L = [
        "### P1 Placeholders and ids",
        "",
        "- `{mg_id}`: your own MG id, given by the lead. R6 ids in these prompts resolve to MG ids through "
        "`%s/id-map.json` (written by the bootstrap feature R6-001) or the R6 id kept in the notes of each Round 6 "
        "ledger record. Evidence goes under `.autonomy/evidence/{mg_id}/`; `<MG>` in table text means the same." % ENG,
        "- `{spec_dir}`: the path that Step 0 prints after `bound` (the `spec_path` of your ledger record). It is the "
        "only spec directory for the feature; never create another one.",
        "- `{slot}`: the warm build slot the lead prepared for you (`.claude/worktrees/slot-N`, branch already checked "
        "out). Work only there, with absolute paths. Slot builds serve feature development only; no evidence binary is "
        "ever built in a slot (P6).",
        "- `{main}`: the main checkout, the parent of `git rev-parse --path-format=absolute --git-common-dir`. Only two "
        "gitignored directories there are shared with every slot and are the one exception to working only in "
        "`{slot}`: `{main}/out/r6-evidence/<commit>/` (written once by R6-230, read by the runner) and "
        "`{main}/out/r6-holdout/` (written by R6-245, read by R6-235); write there only if your section names them.",
        "- Experiment references: `Exx (experiments-r6.md#exx, entry sha256 ...)`; %s. Read the entry verbatim in "
        "`%s/experiments-r6.md`; it is never pasted into a prompt and never edited." % (ENTRY_RULE, R6_DOCS),
        "",
        "### P2 Rules",
        "",
        "- " + COMMON,
        "- Qt boundary (read from src/CMakeLists.txt at render time; re-check MG_CORE_MODULES there before you plan): "
        "mg_core modules %s are pure C++20 and never include Qt; %s are Qt-free targets that link mg_core only; Qt code "
        "lives only in %s (built only with MIDIGENESIS_BUILD_QT). The windows-msvc-core-release build proves the "
        "boundary." % (core, ", ".join(OTHER_MODS) or "none", ", ".join(QT_MODS)),
        "- Out of scope for every feature: %s." % OUT_OF_SCOPE,
        "",
        "### P3 Procedure",
        "",
        "- Step 0, in `{slot}`: `git merge main` (resolve the whole merge in one go and commit it at once), then "
        "`python -I scripts/speckit_feature.py {mg_id}`; note `{spec_dir}` from the `bound` line. Every Spec Kit script "
        "call runs with `SPECIFY_FEATURE_DIRECTORY={spec_dir} SPECIFY_FEATURE_NO_PERSIST=1` in its environment, so no "
        "skill creates a second directory or rebinds `.specify/feature.json`.",
        "- Steps 1-8: run the eight skills in order (specify, clarify, plan, checklist, tasks, analyze, implement, "
        "converge) with the prompts of your section. Step 4.1, the checklist review, is part of step 4 and comes "
        "before /speckit-tasks. Never substitute a script that writes spec artefacts directly.",
        "- Interactive skill questions: answer them yourself from the prompt, the preamble and the documented defaults; "
        "never wait for a person, never answer 'proceed' to a skill that reports unchecked checklist items.",
        "- Git: commit work in progress after every skill step and every completed task phase (scoped message, no "
        "attribution trailer). Merge `main` at the start and again before the final test run; a merge is finished and "
        "committed before any build or test, never left open. No push (the lead pushes), no rebase, no bare stash.",
        "- Never touch `.autonomy/ledger.json`, `scripts/feature_evidence.py` output or `ledger.py owner-review`; the "
        "lead records the feature after the batch gate. Exemption: the lead features R6-001 and R6-060 write that shared "
        "state by design.",
        "- Builds in `{slot}` are for feature development, tests and dry or mock runs only; registered runs use the "
        "evidence binaries of %s (P6)." % FREEZE,
        "",
        "### P4 Skill steps (what every prompt below relies on)",
        "",
        "- S1 specify: the prompt carries WHAT and WHY only (why, who, behaviour, acceptance scenarios, detectable "
        "failure). Write every acceptance scenario as Given/When/Then. Product-facing names may appear (CLI commands, "
        "MCP tools, diagnostic codes, the feature's test names; constitution constraints such as the Qt-free core and "
        "`python -I`); internal class, file and library names belong in the plan.",
        "- S2 clarify: non-interactive. Record each Q/A of the prompt as one accepted answer under `## Clarifications` / "
        "`### Session <today>`; ask nothing, wait for nothing. At most 5 questions in total; any further default your "
        "coverage scan needs goes, with your Recommended option, to plan.md `Assumptions`. Product-level answers only.",
        "- S3 plan: the prompt carries the design, files, fixtures and assumptions; write them into plan.md (with an "
        "`Assumptions` and a `Known issues` section). Experiments: P6.",
        "- S4 checklist: intent answers, do not ask: audience = autonomous feature agent and the lead at merge; depth = "
        "merge gate; scope = this feature, out of scope per P2. Generate requirement-quality items only (they test how "
        "the requirements are written, not the implementation) and tick none. Domain sets named by the prompt: %s." % (
            "; ".join("%s = %s" % (k, v) for k, v in DOMAIN_SETS.items())),
        "- S4.1 checklist review (part of step 4, before S5): acting as the reviewer, evaluate every CHK item in "
        "`{spec_dir}/checklists/*.md` (requirements.md included) against spec.md, plan.md and contracts; tick only items "
        "that are met; fix the spec or plan for the rest; repeat until `grep -c \"\\- \\[ \\]\" "
        "{spec_dir}/checklists/*.md` prints 0 for every file; commit WIP.",
        "- S5 tasks: organise by the spec's user stories as the template requires; [P] only for tasks on disjoint files. "
        "Tests are required: per acceptance scenario a test task that fails before the implementation it guards, "
        "including the negative cases of the spec's failure line (existing suites named as prefixes only stay green). "
        "Final tasks: test-count check (P5), run the named tests, core-release build and tests (not for research-only), "
        "write the evidence under `.autonomy/evidence/{mg_id}/` (command, exit code, log sha256, revision), checklist "
        "count 0, final report (P9).",
        "- S6 analyze: check that every acceptance scenario maps to a named test and a task, terminology is consistent "
        "and nothing conflicts with the constitution (Qt-free core, offline default, test-first, no attribution); "
        "experiments also compare plan.md `Registered analysis` with the entry field by field. The skill is read-only: "
        "after its report act as the approving user, apply the remediation for every CRITICAL and HIGH finding (MEDIUM "
        "where cheap) to spec, plan and tasks, and re-run /speckit-analyze until 0 CRITICAL and 0 HIGH; then redo S4.1 "
        "(an edit may untick items). Remaining findings go to plan.md `Known issues`.",
        "- S7 implement: start only with 0 unchecked checklist items (otherwise stop and fix them; never answer "
        "'proceed'). Build and test per P5; commit WIP after each task phase; merge main before the final test run.",
        "- S8 converge: assess against spec, plan and tasks only; append unbuilt work as a Convergence phase in tasks.md "
        "(the skill's only write). If tasks were appended, run /speckit-implement and then /speckit-converge again "
        "until converged. Then check P7 and send the P9 report. Do not edit docs/lab/paper/, the ledger, the evidence "
        "index or the owner review.",
        "",
        "### P5 Build and test (Git Bash; build/experiment kinds)",
        "",
        "- Build at below-normal priority with 8 jobs; the trailing `call exit` returns the real exit code: `%s` for "
        "`{p}` = windows-msvc-release and windows-msvc-core-release. No Debug build." % BUILD,
        "- Qt binaries (midigenesis_ws, midigenesis_ws_mcp) need the Qt bin folder on PATH (otherwise the process cannot start): take "
        "`Qt6_DIR` from the tree's CMakeCache.txt, go three levels up and append `bin` (for example "
        "C:/Qt/6.11.1/msvc2022_64/bin) and run `export PATH=\"$QT_BIN:$PATH\"` before calling them; the runner and "
        "op.py do the same for every child process.",
        "- After any CMake change re-run `cmake --preset windows-msvc` and `cmake --preset windows-msvc-core` "
        "(CMAKE_SUPPRESS_REGENERATION is ON, builds never reconfigure by themselves).",
        "- Test-count check, before the final run: `ctest --preset windows-msvc-release -N -R \"<rx>\"` (the regex of "
        "your section) must report `Total Tests:` equal to the number of named tests (a missing test is a failure; a "
        "regex that matches only some names is not a pass; a name ending in `.` is a prefix and needs at least one "
        "match). Then run `%s` with `{p}` = windows-msvc-release, where `<rx^>` is the regex with a caret put before "
        "every `^`, `|`, `&`, `<` and `>` (cmd escaping; your section prints it), and `ctest --preset "
        "windows-msvc-core-release -j 8` the same way (build/experiment kinds)." % TEST.replace("{rxc}", "<rx^>"),
        "- PowerShell instead of Git Bash: `cmd /c \"start /belownormal /wait /b <command> & call exit %^errorlevel%\"` "
        "and `$env:R6RX='<escaped regex>'`; check `$LASTEXITCODE`.",
        "- Research-only kind: no native build. If you register a ctest (tests/CMakeLists.txt), re-run `cmake --preset "
        "windows-msvc` (configure only) before testing; run `ctest --preset windows-msvc-release -R "
        "\"^(governance|docs)\\.\"` plus your named tests.",
        "- Experiments build no extra trees: the named configurations (%s) are built once by %s from a detached "
        "worktree at the freeze commit into `%s/`; the fp-fast-probe tree is used only by E01's /fp:fast arm." % (
            ", ".join(CONFIGS), FREEZE, EVIDENCE_ROOT),
        "",
        "### P6 Experiments",
        "",
        "- Read the entry verbatim before /speckit-plan. Copy its Primary metric, Analysis plan, Stopping rule, "
        "Exclusion rules and Seeds and pinning fields unchanged into plan.md section `Registered analysis`; an intended "
        "difference is a deviation in `%s/results/E-NN/deviations.md`, never a plan edit." % ENG,
        "- Run with `python -I scripts/experiments/run_experiment.py Exx --bin-root %s` (studio CLI only, JSON in and out). "
        "Registered runs happen only on the evidence binaries that %s built once from a detached worktree at the freeze "
        "commit and recorded in %s/evidence-build.json; evidence binaries built in a slot are forbidden. Each arm uses "
        "the configuration its entry declares (`Build configuration per arm`); the runner checks %s and refuses another commit, configuration or compiler version (`not_run: wrong_build`), "
        "driven from a clean committed "
        "tree after merging main (`git status --porcelain` empty). Mock and dry runs before the freeze are allowed and "
        "never of record. The manifest records the evidence source commit, preset, compiler full version, `git rev-parse "
        "HEAD` of the driving tree, seeds, the fixture manifest hash, the entry sha256 and the binary sha256 "
        "(informational), the sha256 of scripts/experiments/** and the runner version (the reuse key: %s). A run from a dirty "
        "tree or another build is a dry run and never the result." % (EVIDENCE_ROOT, FREEZE, ENG, TREE_CHECK, REUSE_KEY),
        "- Outcomes: `support`, `null`, `contrary` and `not_estimable` (with reason and coverage table) complete the "
        "feature; record the outcome, never re-run to change it, list every deviation. `not_run` (for example "
        "`method_not_validated`, `freeze_mismatch`, a missing predecessor output) does not complete it: stop and report "
        "a blocker naming the missing predecessor.",
        "- Evidence weight (contrast, census, check, by_construction, reanalysis): only a `contrast` entry with a claim "
        "family can move claim reasons, and only those in its `moves` field; the others are descriptions or checks. "
        "Record the raw p of the primary only (and the raw outcome of the entry's support predicate); Holm runs once, in "
        "the evidence pack R6-090, over each family's preregistered members (%s); %s." % (HOLM_M, HOLM_ROUND) + " Use only the methods in the entry's `Methods` "
        "field, and its `Fallback method` only as a logged deviation.",
        "- LLM evidence only from recorded data (R6-220 corpus loader or stored responses), labelled `recorded <model> "
        "<date>`; missing cells are counted and listed, never synthesised; the mock arm is a pipeline check only.",
        "- Report the paper consequence by quoting the entry's `Back to the paper if <outcome>` field; never edit "
        "docs/lab/paper/.",
        "",
        "### P7 Definition of done",
        "",
        "1. All eight skills ran in order and /speckit-converge reports converged.",
        "2. Every checklist under `{spec_dir}/checklists/` has 0 unchecked items "
        "(`grep -c \"\\- \\[ \\]\" {spec_dir}/checklists/*.md` prints 0 for each file).",
        "3. The test-count check lists every named test, they pass in windows-msvc-release, and the core-release build "
        "and tests pass (research-only: the governance and docs tests pass).",
        "4. Evidence files exist under `.autonomy/evidence/{mg_id}/` with command, exit code, log sha256 and revision.",
        "5. Build features: every acceptance scenario holds; behaviour not achieved means not done. Experiments: a "
        "result file with outcome, estimate (interval where sampled), raw p where inferential, MDE, weight, family and "
        "the evidence build source commit.",
        "6. Work committed, main merged, slot clean (`git status --porcelain` empty).",
        "",
        "### P8 Blocker rule",
        "",
        "Stop and report a blocker, with truthful resume instructions (slot, branch, last commit, MERGING or not, next "
        "step), after three failed repair attempts on the same failure; on any need for spend, network, credentials, an "
        "owner decision or a destructive operation; and on `not_run`.",
        "",
        "### P9 Final report (fixed format, to the lead; apart from the lead features R6-001 and R6-060 nothing else edits shared state)",
        "",
        "```text",
        "REPORT {mg_id} (R6-NNN) <name>",
        "slot/branch: <slot> <branch>; last commit <sha>; main merged at <sha>; slot clean yes|no",
        "skills: specify, clarify, plan, checklist (+review), tasks, analyze (<rounds>, 0 CRITICAL/HIGH), implement, "
        "converge (<rounds>, converged)",
        "checklists: <file> <ticked>/<total> ... (0 unchecked)",
        "tests: count check <listed>/<named>; release <passed>/<total> exit <code>; core-release build exit <code>, "
        "tests <passed>/<total>",
        "evidence: <path> sha256 <hash> ...",
        "outcome (experiments): <support|null|contrary|not_estimable|not_run> estimate <x> interval <ci> raw p <p|-> "
        "MDE <m> weight <w> family <Cxx-Rn|-> evidence build <commit>; paper: \"<quoted Back-to-the-paper field>\"",
        "deviations: <none|list>; known issues (MEDIUM/LOW): <none|list>",
        "blockers: <none|text with resume instructions>",
        "```",
    ]
    return "\n".join(L)


DOMAIN_SETS = {
    "build": "completeness (every behaviour has Given/When/Then scenarios, negative cases included), clarity "
             "(measurable success criteria, no undefined terms), consistency (requirements agree with Clarifications "
             "and plan Assumptions), error and exit-code semantics (R6-061 table; %s), traceability "
             "(every acceptance item maps to a named test and an evidence file), constraints (Qt-free core, offline "
             "default, privacy, no credentials in evidence)" % NO_NEW_EXIT,
    "experiment": "the build set plus preregistration fidelity (spec and plan cite the entry id and sha256 and do not "
                  "restate its statistics), outcome taxonomy (support, null, contrary, not_estimable, not_run and their "
                  "dispositions), evidence weight, claim family, moves, methods, fallback and support predicate cited "
                  "from the entry, registered run on the evidence build, exclusions, seeds and pinning referenced, "
                  "metrics as diagnostics (no listening or participant wording)",
    "recorded": "recorded-data provenance (source paths and hashes, model and date labels, missing cells never "
                "synthesised, intention-to-treat and per-protocol separate)",
    "research-only": "completeness, clarity, existence (every named command, file, ctest and diagnostic exists or is "
                     "created here), traceability to inventory.md rows and ledger records, no product change beyond "
                     "test registration",
    "gui": "accessibility (keyboard path, non-colour cues, screen-reader names for new UI)",
}

PREAMBLE = build_preamble()
PREAMBLE_SHA = hashlib.sha256(PREAMBLE.encode("utf-8")).hexdigest()
PRE_START, PRE_END = "<!-- preamble start -->", "<!-- preamble end -->"


def users(f):
    if f.get("users"):
        return f["users"]
    if f["kind"] == "experiment":
        return "the engineering agent running the experiment and the research lead reading its result"
    if f["kind"] == "research-only":
        return "the engineering lead, feature agents and the research lead"
    if any(re.match(r"src/(qt|gui)/", p) for p in f["files"]):
        return "the person using the MidiGenesis studio GUI"
    if all(p.startswith(("scripts/", "tests/", "docs/")) for p in f["files"]):
        return "experiment runners and agents scripting the studio CLI, and the lead verifying evidence"
    return "people and agents using the MidiGenesis CLI and MCP tools, and experiment runners"


def is_gui(f):
    """Accessibility applies only to real GUI code (files under src/qt or src/gui), never to docs or offscreen drivers."""
    return f.get("gui", any(re.match(r"(src|include/midigenesis)/(qt|gui)/", p) for p in f["files"]))


def _ancestors(by, i):
    out, todo = set(), list(by[i]["preds"]) if i in by else []
    while todo:
        p = todo.pop()
        if p in out:
            continue
        out.add(p)
        if p in by:
            todo += by[p]["preds"]
    return out


def reads_recorded(f, anc):
    if f.get("llm") is not None:
        return bool(f["llm"])
    if any(r in anc for r in RECORDED_ROOTS) or rid(f["n"]) in RECORDED_ROOTS:
        return True
    return any(RECORDED_RX.search(EXP[x]["design"]) for x in f["experiments"] if x in EXP)


def boundary(f):
    core, qt, other = set(), set(), set()
    for p in f["files"]:
        m = re.match(r"(?:src|include/midigenesis)/([^/]+)/", p)
        if not m:
            continue
        mod = m.group(1)
        (core if mod in CORE_MODS else qt if mod in QT_MODS else other).add(mod)
    if not (core or qt or other):
        return "no src/ code (scripts, tests and docs only)"
    parts = []
    if core:
        parts.append("mg_core (Qt-free): " + ", ".join(sorted(core)))
    if other:
        parts.append("Qt-free non-core: " + ", ".join(sorted(other)))
    if qt:
        parts.append("Qt: " + ", ".join(sorted(qt)))
    return "; ".join(parts)


def split_evidence(f):
    """Deliverables (source, fixtures, docs the feature writes) vs generated evidence (.autonomy/evidence, results)."""
    ev, dl = [], []
    for p in f["evidence"]:
        (ev if p.startswith(".autonomy/") or "/results/" in p or " " in p else dl).append(p.replace("<MG>", "{mg_id}"))
    return dl, ev


def domains(f, recorded):
    """Names of the preamble's checklist domain sets (DOMAIN_SETS) that apply to this feature."""
    d = [f["kind"] if f["kind"] in DOMAIN_SETS else "build"]
    if f["kind"] == "experiment" and recorded:
        d.append("recorded")
    if is_gui(f):
        d.append("gui")
    return " + ".join(d)


def entry_ref(x, hashes):
    return "%s (experiments-r6.md#%s, entry sha256 `%s`)" % (x, x.lower(), hashes.get(x, "MISSING"))


def _sentence(t):
    t = t.strip()
    return t if t.endswith((".", "?", "!")) else t + "."


def why_line(f):
    """Review 4 fix 17: 'moves' only when an owned entry has moves set (a contrast with a family); otherwise 'informs'
    (check, census, by_construction, reanalysis entries and every non-experiment feature)."""
    moves = sorted({m for x in f["experiments"] for m in (EXP.get(x, {}).get("moves") or [])})
    if moves:
        fams = sorted({EXP[x]["family"] for x in f["experiments"] if EXP.get(x, {}).get("family")})
        return "moves claim reasons %s (contrast with claim family %s; inventory.md)" % (", ".join(moves),
                                                                                        ", ".join(fams))
    if f["reasons"]:
        return "informs paper reasons %s (inventory.md; moves no claim reason)" % ", ".join(f["reasons"])
    return "enables the experiments of theme %s" % f["theme"]


def studio_owner(by, i, cmd):
    """The build feature in i's predecessor closure whose own text names the command fragment (RP-169, RP-171)."""
    frag = cmd.replace(" ... ", " ").split(" --")[0] if cmd.startswith("studio") else cmd.split(" ... ")[-1]
    for a in sorted(_ancestors(by, i)):
        f = by.get(a)
        if f and f["kind"] == "build" and frag in " ".join([f["scope"], f["plan"], f["accept"]]):
            return a
    return None


# Prompts-only owner suffix for a studio command that another feature owns (governance.r6_studio_catalog_covers_entries,
# engineering 1544305a, 2026-12-06). Applied to the plan prompt only; the same design text renders unchanged into the
# pinned proposal and round6-plan.md.
PROMPT_OWNER_SUFFIX = {"R6-145": ("`studio validity levels`", "R6-139"), "R6-151": ("`studio run --script`", "R6-070")}


def prompts(f, ctx):
    i = rid(f["n"])
    by, hashes = ctx["by"], ctx["hashes"]
    recorded = reads_recorded(f, _ancestors(by, i))
    rx = ctest_regex(f["tests"])
    exact = [t for t in f["tests"] if not t.endswith(".")]
    prefixes = [t for t in f["tests"] if t.endswith(".")]
    exps = list(f["experiments"])
    refs = ", ".join(entry_ref(x, hashes) for x in exps)
    head = lambda s, k: "/speckit-%s {mg_id} (%s), preamble %s." % (s, i, k)  # noqa: E731
    offline = ("No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus "
               "loader or stored responses) labelled with model and date; the mock arm is a pipeline check"
               if recorded else "No. Offline only, zero outbound connections, 0 USD")
    p = {}
    why = f.get("why") or why_line(f)
    if exps:
        what = ("Question: %s The feature runs the preregistered entry %s unchanged and records its outcome; the spec "
                "states the question and the outcome classes, not the statistics." % (
                    " ".join("%s: %s" % (x, EXP[x]["rq"]) for x in exps if x in EXP), refs))
        fail = _sentence(f["null"]) + " The entry's falsifier decides the outcome; not_run is a blocker (P6)."
    else:
        what = _sentence(f["hyp"])
        fail = _sentence(f["null"]) + " Any of these means not done."
    p["specify"] = "\n".join([
        "/speckit-specify {mg_id} (%s) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), "
        "preamble S1. %s." % (i, f["name"]),
        "Why: theme %s (%s); %s." % (f["theme"], THEMES[f["theme"]], why),
        "Who: %s." % users(f),
        "What must be true when done: %s" % what,
        "Acceptance scenarios: %s" % _sentence(f["accept"]),
        "Failure that must be detectable: %s" % fail]
        + (["Out of scope (besides P2): %s." % f["out_of_scope"]] if f.get("out_of_scope") else []))
    qa = list(f["clarify"])
    keep, extra = qa[:4], qa[4:]
    lines = [head("clarify", "S2") + " Record these answers; ask nothing."]
    for k, (q, a) in enumerate(keep, 1):
        lines.append("Q%d: %s A: %s" % (k, q, _sentence(a)))
    lines.append("Q%d: Does this feature contact a provider or change offline behaviour? A: %s." % (len(keep) + 1, offline))
    p["clarify"] = "\n".join(lines)
    dl, ev = split_evidence(f)
    lines = ["%s Design: %s %s" % (head("plan", "S3"), _sentence(f["scope"]), _sentence(f["plan"])),
             "Files: %s. Boundary (P2): %s." % (", ".join(f["files"]), boundary(f)),
             "Data and fixtures: %s" % _sentence(f["fixtures"])]
    if extra:
        lines.append("Assumptions (to plan.md `Assumptions`): %s" % " ".join(
            "%s %s" % (q if q.endswith("?") else q + "?", _sentence(a)) for q, a in extra))
    steps = [(c, studio_owner(by, i, c)) for x in exps for c in STUDIO_STEPS.get(x, [])]
    if steps:
        lines.append("Studio steps (owning feature): %s." % ", ".join("`%s` (%s)" % (c, o or "?") for c, o in steps))
    if exps:
        lines.append("Registered analysis: from %s per P6." % refs)
    lines.append("Deliverables: %s. Evidence: %s." % (", ".join(dl) or "the files above", ", ".join(ev) or "test logs"))
    p["plan"] = "\n".join(lines)
    if i in PROMPT_OWNER_SUFFIX:
        cmd, owner = PROMPT_OWNER_SUFFIX[i]
        p["plan"] = p["plan"].replace(cmd, "%s (%s)" % (cmd, owner), 1)
    p["checklist"] = "%s Domain sets: %s." % (head("checklist", "S4"), domains(f, recorded))
    if prefixes:
        tests_txt = "Existing suites %s stay green%s." % (", ".join(t + "*" for t in prefixes),
                                                          "; new tests " + ", ".join(exact) if exact else "")
    else:
        tests_txt = "Named tests (test-first): %s." % ", ".join(exact)
    lines = ["%s %s" % (head("tasks", "S5"), tests_txt)]
    if exps:
        lines.append("Experiment order: freeze check of %s, mock or dry run, registered run on the evidence build (%s) "
                     "from a clean tree, analysis exactly as registered, result file (outcome, estimate, interval where "
                     "sampled, raw p, MDE)." % (", ".join(exps), FREEZE))
    p["tasks"] = "\n".join(lines)
    p["analyze"] = "%s%s" % (head("analyze", "S6"), (" Compare plan.md `Registered analysis` with %s." % ", ".join(exps))
                             if exps else "")
    want = ("%d" % len(exact)) if not prefixes else ">= 1 per prefix %s%s" % (
        ", ".join(prefixes), (" plus " + ", ".join(exact)) if exact else "")
    lines = [head("implement", "S7 and P5")]
    if f["kind"] == "research-only":
        lines.append("No native build; re-run `cmake --preset windows-msvc` if you register a ctest; run `ctest --preset "
                     "windows-msvc-release -R \"^(governance|docs)\\.\"` too.")
    else:
        lines.append("Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the "
                     "core-release tests.")
    lines.append('Count check: `ctest --preset windows-msvc-release -N -R "%s"` gives Total Tests: %s. Run with '
                 "`R6RX='%s'`." % (rx, want, cmd_escape(rx)))
    if exps:
        lines.append("Experiment: `python -I scripts/experiments/run_experiment.py %s --bin-root %s` (P6; %s)." % (
            " ".join(exps), EVIDENCE_ROOT, "recorded data and mock arm only, never a paid or live-local run" if recorded else
            "offline, zero outbound connections"))
    p["implement"] = "\n".join(lines)
    p["converge"] = "%s%s" % (head("converge", "S8"), (" Report the outcome of %s with its quoted Back-to-the-paper "
                                                       "field." % ", ".join(exps)) if exps else "")
    return p, recorded


def render_prompts(feats, hashes):
    by = {rid(f["n"]): f for f in feats}
    ctx = {"by": by, "hashes": hashes}
    L = ["# Round 6 Spec Kit prompts (RP-161)", "",
         "One file for all Round 6 features. Read the preamble once (it is rendered only here; every feature section "
         "references it by sha256), then your own `## R6-NNN` section: a short brief and eight ready-to-paste prompts, "
         "one per Spec Kit skill in order, plus the checklist review as step 4.1. Rendered from the feature tables by "
         "`%s/tools/build_proposal.py`; edit the tables, not this file. Experiments are referenced by id and entry "
         "sha256 and read verbatim in `%s/experiments-r6.md`." % (R6_DOCS, R6_DOCS), "",
         "## Preamble", "",
         "Preamble sha256: `%s` (UTF-8 text between the two marker lines, without them and without the newlines next to "
         "them)." % PREAMBLE_SHA, "", PRE_START, PREAMBLE, PRE_END, "", "## Index", ""]
    for f in feats:
        L.append("- [%s - %s](#%s) (%s, %s)" % (rid(f["n"]), f["name"], anchor(f), f["theme"], f["kind"]))
    L.append("")
    for f in feats:
        i = rid(f["n"])
        p, recorded = prompts(f, ctx)
        brief = ["- **Brief**: theme %s (%s); %s; kind %s; cost %s; paper reasons %s." % (
                     f["theme"], THEMES[f["theme"]], f["phase"], f["kind"], f["cost"], ", ".join(f["reasons"]) or "none"),
                 "- **Rules**: preamble (sha256 `%s`); GUI accessibility %s; recorded LLM data %s%s%s." % (
                     PREAMBLE_SHA, "applies" if is_gui(f) else "n/a", "yes" if recorded else "no",
                     "; optional, never blocks the pack or the round" if optional(f) else "",
                     "; lead feature: exempt from P2's ban on writes to shared state (ledger, evidence index, owner "
                     "review)" if i in LEAD_FEATURES else ""),
                 "- **Predecessors**: %s" % (", ".join(f["preds"]) if f["n"] != 60 else "all R6 features"),
                 "- **Tests (%d)**: %s" % (len(f["tests"]), ", ".join("`%s`" % t for t in f["tests"]))]
        if f["experiments"]:
            e0 = [EXP.get(x, {}) for x in f["experiments"]]
            brief.append("- **Experiment**: %s; weight %s; family %s; moves %s" % (
                ", ".join(entry_ref(x, hashes) for x in f["experiments"]),
                ", ".join(e.get("weight") or "MISSING" for e in e0), ", ".join(e.get("family") or "-" for e in e0),
                "; ".join(", ".join(e.get("moves") or []) or "-" for e in e0)))
        L += ['<a id="%s"></a>' % anchor(f), "", "## %s - %s" % (i, f["name"]), ""] + brief + ["",
              "### Spec Kit prompts", ""]
        for k, s in enumerate(SKILLS, 1):
            L += ["#### %d. /speckit-%s" % (k, s), "", "```text", p[s], "```", ""]
            if s == "checklist":
                L += ["##### 4.1 Checklist review (part of step 4, not a skill)", "",
                      "Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.", ""]
    return "\n".join(L)


# ------------------------------------------------------------------ round6-plan.md
def critical_path(feats):
    by = {rid(f["n"]): f for f in feats}
    memo = {}

    def depth(i):
        if i not in by:
            return []
        if i not in memo:
            best = []
            for p in by[i]["preds"]:
                d = depth(p)
                if len(d) > len(best):
                    best = d
            memo[i] = best + [i]
        return memo[i]
    return max((depth(rid(f["n"])) for f in feats if f["n"] != 60), key=len) + ["R6-060"]


EXTENSIONS = [
    ("Paid provider arms or new model calls", [], "recorded-LLM study on the MG-286 cells (block A10, R6-220 corpus loader)"),
    ("Live local Qwen arm", [], "recorded Qwen cells of MG-286 read through R6-220"),
    ("Third-party MIDI reader download (E07)", ["R6-028"], "two in-house comparison methods"),
    ("Second toolchain or machine (E01) and power-cut arm (E08)", ["R6-022", "R6-026"],
     "local census over repeats and two build configurations plus /fp ablation; process-kill arm"),
    ("OS packet capture (E15)", ["R6-048"],
     "out-of-process endpoint polling (any endpoint counts) with the in-process R6-032 mock"),
    ("Operator-authored plans vs direct note lists (former R6-227 and entry E61; needs new model output from a "
     "desktop operator session; not in the batches, the counts or any predecessor list)", [],
     "the recorded MG-286 plans (E56, E57, E58) and the held-out parser coverage (E63)"),
]


def render_plan(feats, bl, gap):
    from r6_themes import T
    n_exp_feat = sum(f["kind"] == "experiment" for f in feats)
    n_inst = sum(f["kind"] == "build" for f in feats)
    L = ["# Round 6 plan: the Paper v2 evidence pack (RP-159)", "",
         "Research proposal for the owner's decision; it stays backlog until the owner starts Round 6. Research writes "
         "plans only; engineering builds and runs everything below as Round 6 features after the owner starts the round.",
         "",
         "## Deliverable: Paper v2 evidence pack", "",
         "Round 6 ends with the Paper v2 evidence pack (lead decision D1), produced by R6-090 and reconciled by R6-060: "
         "(a) Results v2: the recorded-LLM study (block A10 on the MG-286 cells through the R6-220 corpus loader), the "
         "paper-concession reruns and the mechanism results, null and contrary ones included; (b) a claim table for "
         "C01..C20 (inventory.md rows C01-R1..C20-R4), before and after, where each entry states in machine-readable "
         "fields which claim reasons it can move (`moves`), its claim family (a claim reason) and its support predicate, "
         "and the claim-table rules (thresholds, how a reason aggregates several entries) are frozen in R6-002 before any "
         "registered run; (c) `scripts/experiments/evidence.py`, which rebuilds every reported number from committed data and "
         "fails on any difference; (d) the studio CLI (R6-061) shipped as a product feature with docs. " + BACKING_RULE +
         "; entries record raw p only and Holm is computed once, in R6-090, over each family's preregistered members (" +
         HOLM_M + "). " + HOLM_ROUND + ". Statistics: alpha 0.05; primaries one-sided in the registered direction; "
         "secondaries two-sided unless stated. `census`, `check`, `by_construction` and `reanalysis` results "
         "are descriptions or checks and never move a claim. Two phases, one evidence build: every pre-freeze feature "
         "that changes a build merges first, and the desktop operator client (T30) exists before the registered runs; "
         + FREEZE + " builds once from a detached worktree at the freeze commit into `" + EVIDENCE_ROOT + "/{" +
         ",".join(CONFIGS) + "}` and records " + ENG + "/evidence-build.json (source commit, configurations, compiler "
         "version, parser inputs), and every registered run, E26 and the pack run on it; R6-090 reuses a result on a "
         "match of the reuse key (" + REUSE_KEY + "). Engineering outputs (results/, evidence-build.json, id-map.json, "
         "claim-table-rules.md, evidence-release/) live under " + ENG + "/. Results reach the paper's tables through the evidence bridge (R6-058) and the results-to-paper "
         "generator (R6-082) as proposals for the research lead. Nothing in the pack depends on a listening judgement, "
         "a participant, or a model call made during Round 6.", "",
         "## Rules for every feature", "",
         "- Full autonomy: every feature is completable end to end by an engineering agent with no owner or human step. "
         "Every feature has cost `offline` and no blocker: no owner-run arm, no human validation, no listening, no "
         "participants, no new spending and no LM Studio use. LLM evidence comes only from recorded data (the R6-220 "
         "corpus loader over the MG-286 cells and the MG-642 stages, or stored responses) at 0 USD and covers the "
         "recorded model versions, prompts and dates only; the deterministic mock provider (R6-032) checks pipelines "
         "and is never reported as a model result. A paid or live-local arm appears only as an optional extension (not "
         "part of pass; needs a new owner cap).",
         "- Scriptable studio CLI: every studio action an experiment uses is reachable headless from the command line "
         "with JSON in and out, stable exit codes and a batch/script mode (studio CLI core R6-061). Every experiment "
         "runs through that CLI via the R6-002 runner, so a Claude Code session can script and execute it.",
         "- Agent prompts: `prompts.md` renders one shared preamble (rules, procedure, build and test commands, "
         "experiment outcome rules, Definition of done, blocker rule, report format) once, with its sha256; every "
         "feature section references it and carries only the feature's own content.", "",
         "## Summary", "",
         "- Features: %d (placeholder ids R6-%03d..R6-%03d; ids need not be contiguous), %d experiment features and %d "
         "build features, in %d themes and %d batches." % (
             len(feats), feats[0]["n"], feats[-1]["n"], n_exp_feat, n_inst, len(T), len(bl)),
         "- Experiments: %d preregistered entries, all offline (0 USD)." % len(EXPERIMENTS),
         "- Baseline: Round 5 merged code, snapshot 2026-12-04 (UTC); refresh at owner start; root predecessor MG-643.",
         "- Round 5 status (snapshot 2026-12-04 (UTC); refresh at owner start): 28/32 pass on main at 0a590456 (2026-12-04; MG-621 reopened, MG-638, MG-639, MG-643 pending; the first batch gate failed on test_fault_corruption, fixed at 8473fc76; re-gate pending). Main already has the pinned model with no fallback and no-resend of uncertain requests (dde52f17), audit v2 with latency (791e516d), the notes-only key estimate (b95cdac8) and engine_version per revision (99d77469). " + KEY_PARSER[0].upper() + KEY_PARSER[1:] + ". Passing a gate is not an "
         "evaluation; nothing in this plan treats it as evidence for a claim.",
         "- Inputs: `inventory.md` (RP-158: 20 claims x 4 reasons vs code). Artefacts: `ledger-proposal.json` (RP-160), "
         "`prompts.md` (RP-161, one file, eight Spec Kit prompts per feature), `experiments-r6.md` (RP-162). All four "
         "are rendered from one set of tables (`tools/r6_*.py` plus `tools/blocks/*.py`) by `tools/build_proposal.py` "
         "and checked by `tools/validate_round6.py`.", "",
         "## Golden principles (binding for every Round 6 feature)", "",
         "1. Preregister: every experiment has a frozen entry (per-entry sha256 in the experiments index, checked by the runner before the first run); deviations are logged.",
         "2. State the falsifier; include baselines and ablations (plan vs no plan; procedural vs learned vs checked-LLM realiser).",
         "3. Fixed seeds, one frozen evidence build (" + FREEZE + ": source commit, preset, compiler version) for every registered run, sha256 hashes and manifests; mock and dry runs before the freeze are never of record.",
         "4. Report null and contrary results like supporting ones; a feature is done when its analysis ran, not when it supports; only a contrast entry with a claim family moves the claim reasons it lists, decided on the Holm-adjusted p in R6-090.",
         "5. No fabricated listening and no human-participant study; metrics are diagnostics, not quality judgements.",
         "6. Independent fixtures, no copied music, no artist imitation.",
         "7. Measure before claiming benefit (new modes stay opt-in until their experiment reports).",
         "8. Offline by default; no silent provider fallback; no automatic resend of uncertain requests; no spending; mock arm and recorded data only (paid or live-local arms are optional extensions outside the pass).",
         "9. `mg_core` stays Qt-free.",
         "10. Fully autonomous: no owner or human step in any feature; experiments run only through the studio CLI (R6-061).", "",
         "## Themes", ""]
    for t, title in THEMES.items():
        d = T[t]
        fs = [f for f in feats if f["theme"] == t]
        ex = sorted({x for f in fs for x in f["experiments"]})
        L += ["### %s - %s" % (t, title), "",
              "- **Claims and reasons served**: %s" % d["claims"],
              "- **Hypothesis**: %s" % d["hyp"],
              "- **Falsifier**: %s" % d["fals"],
              "- **Baselines and ablations**: %s" % d["base"],
              "- **Cost class**: %s" % d["cost"],
              "- **Why worth building**: %s" % d["why"],
              "- **Results back to the paper**: %s" % d["back"],
              "- **Features**: %s" % ", ".join("%s %s" % (rid(f["n"]), f["name"]) for f in fs),
              "- **Experiments**: %s" % (", ".join(ex) or "none (instrument theme)"), ""]
    L += ["## Phases and critical path", "", "| Phase | Features |", "|---|---|"]
    for ph in sorted({f["phase"] for f in feats}, key=lambda x: min(f["n"] for f in feats if f["phase"] == x)):
        L.append("| %s | %s |" % (ph, ", ".join(rid(f["n"]) for f in feats if f["phase"] == ph)))
    L += ["", "Critical path (longest predecessor chain): %s." % " -> ".join(critical_path(feats)), "",
          "## Batch plan", "",
          "At most 6 build or experiment features plus 2 research-only features per batch, no shared file area within "
          "a batch, and every predecessor in an earlier batch (checked by the validator). The lead refills slots as "
          "features merge, so batches are an order, not a schedule.", "", "| Batch | Features |", "|---|---|"]
    for k, b in enumerate(bl, 1):
        L.append("| %d | %s |" % (k, ", ".join("%s (%s)" % (rid(f["n"]), f["kind"]) for f in b)))
    L += ["", "## Optional extensions (outside the Round 6 pass)", "",
          "None of these is part of the Round 6 pass and none blocks a record; the first rows would need a new owner decision or cap.", "",
          "| Extension | Features | What the pass uses instead |", "|---|---|---|",
          ]
    by = {rid(f["n"]): f for f in feats}
    for ext, ids, instead in EXTENSIONS:
        if all(i in by for i in ids):
            L.append("| %s | %s | %s |" % (ext, ", ".join(ids) or "none", instead))
    opt = [rid(f["n"]) for f in feats if optional(f)]
    if opt:
        L.append("| Optional features in the table (may end not_run) | %s | never part of the R6-090 pass or R6-060 |" %
                 ", ".join(opt))
    L += ["",
          "## Coverage of the gapped inventory reasons", "",
          "Every reason with a gap in `inventory.md` maps to at least one feature; reasons with no gap are listed as "
          "exclusions.", "", "| Reason | Gap type | Features | Themes |", "|---|---|---|---|"]
    for r, typ in gap.items():
        fs = [f for f in feats if r in f["reasons"]]
        if typ == "none":
            continue
        L.append("| %s | %s | %s | %s |" % (r, typ, ", ".join(rid(f["n"]) for f in fs),
                                             ", ".join(sorted({f["theme"] for f in fs}))))
    L += ["", "## Exclusions and paper-side items", "",
          "- C19-R4 (gap type none): no engineering work; the paper must keep R4 tied to 'not merit' only.",
          "- G13 paper text vs code drift (C18 album layer exists, C12-R3 5xx retry, C11 newest Opus, C20 vs C09 "
          "recording, C16 hard tempo tolerance, C14 front ordering, C07 section-lock grain, C19 version grain, C10 "
          "tool-result redaction, C08 MusicXML drops and the scope items): handed to the research lead on 2026-12-03 as "
          "a paper fix; engineering features above change the code side only where the inventory found a defect.", "",
          "## Honest limits", "",
          "- No listening tests and no participants: every measure is a symbolic diagnostic, never a quality claim.",
          "- Offline results hold for the recorded toolchain, build configurations and machine only; E01 tests two build "
          "configurations of one toolchain on one machine, not other compilers or machines.",
          "- LLM results come from recorded runs only: the MG-286 cells (30 prompts, one model version per provider, "
          "one prompt kit, one sample per cell) and the MG-642 stages, read through the R6-220 corpus loader. They hold "
          "for those recorded model versions, prompts and dates; LLM-sample variance is not estimable from one sample "
          "per cell and is reported as not_estimable.",
          "- Mock-arm results check the pipeline only and are never reported as model results.",
          "- Detector error rates are against planted transforms from our own fixtures, not human-annotated corpora.",
          "- Human-reference bands use published statistics with their own definitions; mismatched measures are refused, "
          "so some metrics will have no band.",
          "- The plan assumes main as of 0a590456 (snapshot 2026-12-04 (UTC); refresh at owner start); any later Round 5 "
          "change is a divergence to note.", ""]
    return "\n".join(L)


def main():
    feats = sorted(FEATURES, key=lambda f: f["n"])
    finalize_fixtures(feats)
    finalize_goldens(feats)
    finalize_freeze(feats)
    finalize_calibration(feats)
    finalize_e26(feats)
    finalize_release(feats)
    finalize_integration(feats)
    bl = batches(feats)
    with open(os.path.join(ROOT, "ledger-proposal.json"), "w", encoding="utf-8", newline="\n") as fh:
        json.dump(render_proposal(feats, bl), fh, indent=2, ensure_ascii=False)
        fh.write("\n")
    exp_text, hashes = render_experiments()
    with open(os.path.join(ROOT, "experiments-r6.md"), "w", encoding="utf-8", newline="\n") as fh:
        fh.write(exp_text)
    with open(os.path.join(ROOT, "prompts.md"), "w", encoding="utf-8", newline="\n") as fh:
        fh.write(render_prompts(feats, hashes))
    sys.path.insert(0, HERE)
    import validate_round6
    with open(os.path.join(ROOT, "round6-plan.md"), "w", encoding="utf-8", newline="\n") as fh:
        fh.write(render_plan(feats, bl, validate_round6.gapped_reasons()))
    print("blocks %d (%s), features %d, experiments %d, batches %d" % (len(BLOCKS), " ".join(BLOCKS) or "-", len(feats),
                                                                       len(EXPERIMENTS), len(bl)))
    for k, b in enumerate(bl, 1):
        print(" batch %d: %s" % (k, " ".join(rid(f["n"]) for f in b)))


if __name__ == "__main__":
    main()
