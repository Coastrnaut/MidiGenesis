"""Render the Round 6 proposal artefacts from one table (RP-160, RP-161, RP-162).

Usage: python -I docs/lab/round6/tools/build_proposal.py
Writes docs/lab/round6/ledger-proposal.json, docs/lab/round6/experiments-r6.md, docs/lab/round6/prompts.md and
docs/lab/round6/round6-plan.md. The base tables (r6_features, r6_experiments, r6_themes) are loaded first, then every
module in blocks/ in filename order; their F/X/th calls append to the same tables. Deterministic: same tables, same bytes.
"""
import importlib
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from r6_features import FEATURES, THEMES  # noqa: E402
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
R6_CLI, R6_REPLAY = "R6-061", "R6-106"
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


def conflicts(a, b):
    for x in a:
        for y in b:
            if x == y or x.startswith(y.rstrip("/") + "/") or y.startswith(x.rstrip("/") + "/"):
                return True
    return False


def batches(feats):
    done = set(["MG-643"])
    left = list(feats)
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
        out.append(cur)
        done.update(rid(f["n"]) for f in cur)
        left = [f for f in left if f not in cur]
    return out


RELEASE_CORE = ["R6-076", "R6-078", "R6-080", "R6-081", "R6-083", "R6-085", "R6-086"]


def _reaches(by, i, target, seen):
    if i == target:
        return True
    if i in seen or i not in by:
        return False
    seen.add(i)
    return any(_reaches(by, p, target, seen) for p in by[i]["preds"])


def finalize_release(feats):
    """R6-090 (Round 6 evidence release) is computed centrally, after every block has loaded: its table predecessors,
    plus the pipeline features RELEASE_CORE, plus every experiment feature; any candidate that itself depends on R6-090
    is left out (it would be a cycle). R6-060 is finalized afterwards and so follows R6-090."""
    by = {rid(f["n"]): f for f in feats}
    if "R6-090" not in by:
        return
    cand = set(by["R6-090"]["preds"]) | {i for i in RELEASE_CORE if i in by}
    cand |= {i for i, f in by.items() if f["kind"] == "experiment"}
    cand.discard("R6-090")
    by["R6-090"]["preds"] = sorted(i for i in cand if i == "MG-643" or not _reaches(by, i, "R6-090", set()))


CALIBRATION = "R6-127"  # owns E40 (statistical-method calibration)


def confirmatory_entries():
    """Entries with a confirmatory primary (an inferential test, not a census), by the validator's shared rule."""
    import validate_round6
    return {e["id"] for e in EXPERIMENTS if validate_round6.confirmatory(
        {"Units, sample size and power or precision": e["units"], "Analysis plan": e["analysis"]})}


def finalize_calibration(feats):
    """Second review N5: E40 (R6-127) must finish before any confirmatory Round 6 analysis uses a method, so R6-127 is
    made a predecessor of every experiment feature whose entry has a confirmatory primary (skipping R6-127 itself and
    any feature R6-127 depends on, which would be a cycle). The R6-002 runner also refuses a confirmatory run without a
    passing E40 result for the methods it uses."""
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
    """R6-060 closes the round: it depends on every other feature except R6-001 (reached transitively) and except any
    feature that itself depends on R6-060 (which would be a cycle the validator reports)."""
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
    others = [i for i in sorted(by) if i not in ("R6-001", "R6-060") and not reaches(i, "R6-060", set())]
    by["R6-060"]["preds"] = others


def record(f):
    i = rid(f["n"])
    slug = "r6-%03d-%s" % (f["n"], slugify(f["name"]))
    acc = f["accept"] + '; `ctest --preset windows-msvc-release -R "%s"` passes' % ctest_regex(f["tests"])
    if f["experiments"]:
        acc += ("; done when the registered analysis of %s ran and its result, including a null or contrary one, is "
                "recorded with a manifest (seeds, pinned binary sha256, compiler version) - never conditional on support"
                % ", ".join(f["experiments"]))
    return {
        "id": i, "name": f["name"], "phase": f["phase"], "predecessors": f["preds"], "slug": slug,
        "spec_path": "specs/" + slug, "scope": f["scope"], "acceptance": acc, "state": "pending", "attempts": 0,
        "source_revision": None, "started_utc": None, "updated_utc": None, "checks": [], "evidence": [],
        "blocker": f["blocker"], "divergence": None, "notes": [],
        "real_validation": {"state": "not_applicable"},
        "next_action": "bind feature and execute actual SpecKit workflow",
        "speckit_prompts": "docs/lab/round6/prompts.md#" + anchor(f),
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
        "plan": "autocreator.md", "owner_plan": "docs/lab/round6/round6-plan.md",
        "warning": ("Research proposal, not a ledger record. Placeholder ids R6-NNN; engineering assigns MG ids when the "
                    "owner starts Round 6 and applies the records once with `python scripts/ledger.py extend`; never "
                    "re-append. Proposal-only keys to strip or move into notes: speckit_prompts, paper_claims, theme, "
                    "experiments, evidence_expected, files, kind, cost. Shared append-only registries (CMake source "
                    "lists, ctest registration, MCP tool table, CLI command table) are not file areas: the lead merges "
                    "their one-line appends."),
        "themes": THEMES,
        "batches": [{"index": k, "features": [rid(f["n"]) for f in b], "rationale": rationale[k]}
                    for k, b in enumerate(bl, 1)],
        "features": recs,
    }


# ------------------------------------------------------------------ experiments-r6.md
FIELDS = [("rq", "Research question"), ("targets", "Claims and reasons"), ("features", "Features"),
          ("design", "Design (arms, baselines, ablations)"), ("units", "Units, sample size and power or precision"),
          ("primary", "Primary metric"), ("secondary", "Secondary metrics"), ("analysis", "Analysis plan"),
          ("stopping", "Stopping rule"), ("exclusions", "Exclusion rules"), ("seeds", "Seeds and pinning"),
          ("cost", "Cost class"), ("falsifier", "Falsifier"), ("support", "Back to the paper if supported"),
          ("null", "Back to the paper if null"), ("contrary", "Back to the paper if contrary")]


def render_experiments():
    L = ["# Round 6 experiment preregistration (RP-162)", "",
         "Research proposal. Engineering runs each entry as the Round 6 feature named in it; the research lead alone "
         "changes the paper. Rendered from `docs/lab/round6/tools/r6_experiments.py` by `build_proposal.py`.", "",
         "## Conventions (binding for every entry)", "",
         "- Freeze rule: the entry text is committed and its sha256 recorded in the run manifest before the first run; "
         "the R6-002 runner refuses a run whose registered hash differs; every later change is a logged deviation in "
         "`deviations.md`, reported with the result.",
         "- Alpha 0.05 two-sided. One primary metric per experiment; secondaries are Holm-corrected within the entry; "
         "where an entry has several primary contrasts it says so and Holm-corrects across them.",
         "- Proportions: Wilson 95% intervals. Medians and differences: percentile bootstrap, 10,000 resamples, seed "
         "20261203. Units are fixed before the run and resampled as clusters where items share a song or brief.",
         "- Deterministic experiments are censuses of frozen sets: any single mismatch falsifies; count and Wilson "
         "interval of the identity rate are reported.",
         "- Metrics are diagnostics, not quality judgements. No listening judgements, no human participants, no "
         "fabricated listening. Independent fixtures only; no copied music; no artist imitation.",
         "- Every result states the outcome (support, null or contrary), the estimate with interval and the minimum "
         "detectable effect at the achieved n; null and contrary results are reported like supporting ones.",
         "- Provider arms: deterministic mock arm (pipeline check, never reported as a model result) and replay arm of "
         "stored redacted Round 5 responses (R6-106/R6-107), both 0 USD with zero outbound connections; replay evidence "
         "covers the recorded model versions, prompts and dates only; cells without a stored response are missing, never "
         "synthesised. Every entry with a replay arm is coverage-gated: it states its gate on the E33 replay census (or "
         "names the existing dataset it reads, such as the MG-286 cells in E56) and runs its contrast only on exact-bound "
         "cells. A paid or live-local arm is an optional extension (not part of pass; needs a new owner cap). No silent "
         "provider fallback; no automatic resend of uncertain requests.",
         "- Outcomes: support, null, contrary, `not_estimable` (the data the primary needs do not exist, for example no "
         "stored responses for an arm, or a declared data gate such as the E33 census gate was not met) or `not_run` (the "
         "R6-002 runner refused the analysis, for example `not_run: calibration_missing` or `not_run: method_failed`). "
         "A not-estimable result is never "
         "reported as null or as 'not distinguished': null means the analysis ran on data and found no effect at the "
         "stated MDE.",
         "- Calibration first: every entry with a confirmatory primary (an inferential test, not a census) runs after "
         "E40 (R6-127) has reported on the methods it uses; build_proposal.py makes R6-127 a predecessor of each such "
         "entry's feature, and the R6-002 runner refuses a confirmatory run when no passing E40 result for its methods "
         "is present. A method that fails E40 is named in every result that uses it.",
         "- Units: n counts distinct cases (briefs, songs, prompts, cells); repeats of a deterministic run are a "
         "determinism check reported separately, never extra trials.",
         "- Run of record: each experiment feature's registered run is the run of record; the evidence-release pipeline "
         "re-executes it and reuses outputs by hash when inputs match, and reports any difference as a finding.",
         "- Approvals: no entry waits for a person; every decision a product step would ask for (accepting a plan value, "
         "a flagged merge, an order profile) is an explicit flag or field named in the entry and recorded in the manifest.",
         "- Studio CLI: every run goes through the R6-002 runner, which calls only the studio CLI (R6-061) with JSON in "
         "and out and stable exit codes, so a Claude Code session can script every entry end to end.",
         "- Offline default: zero outbound connections in offline entries; mg_core stays Qt-free.", ""]
    L += ["## Index", "", "| Entry | Title | Features | Cost |", "|---|---|---|---|"]
    for e in EXPERIMENTS:
        L.append("| [%s](#%s) | %s | %s | %s |" % (e["id"], e["id"].lower(), e["title"], ", ".join(e["features"]),
                                                  e["cost"]))
    L.append("")
    for e in EXPERIMENTS:
        L += ["## %s" % e["id"], "", "**%s**" % e["title"], ""]
        for k, label in FIELDS:
            v = e[k]
            if isinstance(v, list):
                v = ", ".join(v)
            L.append("- **%s**: %s" % (label, v))
        L.append("")
    L += ["## Back to the paper (summary)", "", "| Entry | Claims/reasons | Support | Null | Contrary |",
          "|---|---|---|---|---|"]
    for e in EXPERIMENTS:
        L.append("| %s | %s | %s | %s | %s |" % (e["id"], ", ".join(e["targets"]), e["support"], e["null"],
                                               e["contrary"]))
    return "\n".join(L) + "\n"


# ------------------------------------------------------------------ prompts.md
COMMON = ("Rules: fully autonomous (no owner or human step, no listening, no participants, no LM Studio use); no co-author "
          "or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no "
          "paid provider call (mock and replay arms only; paid arms are optional extensions outside Round 6 pass and "
          "need a new owner cap) and no silent provider fallback; every studio action an experiment uses runs through "
          "the studio CLI (R6-061) with JSON in and out; `python -I` for every Python call; one scoped commit per "
          "completed task; no force push.")


def users(f):
    if f["kind"] == "experiment":
        return "the engineering agent running the experiment, the research lead integrating the result, the owner"
    if f["kind"] == "research-only":
        return "the engineering lead, feature agents and the research lead"
    return "the person using MidiGenesis (CLI, MCP or GUI), agents using MCP tools, and experiment runners"


def hyp_text(f):
    if not f["experiments"]:
        return f["hyp"] + " (build feature: the hypothesis is the acceptance behaviour)."
    out = []
    for x in f["experiments"]:
        e = EXP[x]
        out.append("%s: %s Primary metric: %s Analysis: %s Falsifier: %s" % (x, e["rq"], e["primary"], e["analysis"],
                                                                            e["falsifier"]))
    return " ".join(out)


def null_text(f):
    if not f["experiments"]:
        return "Behaviour not achieved: " + f["null"]
    return " ".join("%s null: %s Contrary: %s" % (x, EXP[x]["null"], EXP[x]["contrary"]) for x in f["experiments"])


def prompts(f):
    i = rid(f["n"])
    rx = ctest_regex(f["tests"])
    claims = ", ".join(f["reasons"]) or "cross-cutting (enables the experiments of theme %s)" % f["theme"]
    exps = ", ".join(f["experiments"])
    files = ", ".join(f["files"])
    spec = "specs/r6-%03d-%s" % (f["n"], slugify(f["name"]))
    llm = R6_REPLAY in f["preds"]
    gui = any("qt" in p or "gui" in p for p in f["files"])
    p = {}
    p["specify"] = ("/speckit-specify %s %s. Goal: %s. Paper claims served (docs/lab/round6/inventory.md rows): %s; "
                    "theme %s (%s). Users: %s. Scope: files %s; predecessors %s. %sConstraints: %s "
                    "Spec directory %s; bind first with `python -I scripts/speckit_feature.py <MG id>`." % (
                        i, f["name"], f["scope"], claims, f["theme"], THEMES[f["theme"]], users(f), files,
                        ", ".join(f["preds"]), ("Preregistered entry: %s in docs/round6/experiments-r6.md (frozen). " % exps)
                        if exps else "", COMMON, spec))
    qa = " ".join("Q: %s A: %s." % (q, a.rstrip(".")) for q, a in f["clarify"])
    p["clarify"] = ("/speckit-clarify %s. Work autonomously and record these documented defaults in Clarifications: "
                    "%s Q: Does this feature change offline behaviour or contact a provider? A: No outbound "
                    "connection in tests; %s. Resolve any further routine question with a documented default." % (
                        i, qa, "mock and replay arms only (stored redacted Round 5 responses via R6-106), 0 USD"
                        if llm else "offline only"))
    if exps:
        design = " ".join("%s design: %s Units: %s Primary: %s Secondary: %s Analysis: %s Stopping: %s Exclusions: %s" % (
            x, EXP[x]["design"], EXP[x]["units"], EXP[x]["primary"], EXP[x]["secondary"], EXP[x]["analysis"],
            EXP[x]["stopping"], EXP[x]["exclusions"]) for x in f["experiments"])
    else:
        design = "No experiment in this feature; acceptance behaviour: %s" % f["hyp"]
    p["plan"] = ("/speckit-plan %s. Architecture: %s Files: %s. Qt-free core boundary: code under src/core, midi, "
                 "theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never "
                 "links Qt; Qt only in src/qt, gui and shell. Data and fixtures: %s Experiment design and analysis: %s" % (
                     i, f["plan"], files, f["fixtures"].rstrip(".") + ".", design))
    p["checklist"] = ("/speckit-checklist %s. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, "
                      "baselines and ablations named%s), measurement (each metric defined with unit and tolerance; "
                      "metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary "
                      "sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline "
                      "(zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback)%s. "
                      "Evaluate every item right after generating it: tick only items really met, fix spec or plan "
                      "for the rest, and reach 100%% ticked before /speckit-analyze; the lead checks 0 unchecked at merge." % (
                          i, ", preregistration %s matched" % exps if exps else "",
                          ", accessibility (keyboard path, non-colour cues, screen-reader names for any new UI)" if gui
                          else ""))
    p["tasks"] = ("/speckit-tasks %s. Test-first: write the failing tests %s before the code, then implement in %s, "
                  "then evidence. %sEach task names its exact file; last tasks: run `ctest --preset "
                  "windows-msvc-release -R \"%s\"`, write the evidence files (%s), update status." % (
                      i, ", ".join(t + "*" if t.endswith(".") else t for t in f["tests"]), files,
                      "Experiment order: freeze check of %s by the R6-002 runner, mock or dry run, registered run, "
                      "analysis exactly as registered, result file with outcome. " % exps if exps else "", rx,
                      ", ".join(f["evidence"])))
    p["analyze"] = ("/speckit-analyze %s. Cross-check spec, plan, tasks and checklists for coverage, terminology and "
                    "conflicts with the constitution (Qt-free core, offline default, no attribution). %sFix every "
                    "finding before implement." % (
                        i, ("Compare the analysis in plan and tasks with the frozen entry %s word for word: primary "
                            "metric, test, alpha, correction, interval, stopping and exclusion rules; any difference is "
                            "fixed or logged as a deviation before the first run. " % exps) if exps else
                        "Check every acceptance item maps to a named test. "))
    if f["kind"] == "research-only":
        build = ("No native build: run the Python checks with `python -I` and `ctest --preset windows-msvc-release -R "
                 "\"^(governance|docs)\\.\"`.")
    else:
        build = ("Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: "
                 "`cmd //c \"start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8\"` and the "
                 "same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake "
                 "change; test with `ctest --preset windows-msvc-release -R \"%s\" -j 8` plus the core-release tests." % rx)
    if exps:
        build += (" Run with `python -I scripts/r6/run_experiment.py %s`, which drives only the studio CLI (R6-061) "
                  "with JSON in and out; %s" % (
                      " ".join(f["experiments"]),
                      "mock and replay arms only, 0 USD, zero outbound connections; never start a paid or live-local "
                      "run (optional extension outside the Round 6 pass)." if llm else
                      "offline, zero outbound connections."))
    p["implement"] = "/speckit-implement %s. %s One scoped commit, no co-author or AI attribution." % (i, build)
    if exps:
        fb = " ".join("%s support: %s Null: %s Contrary: %s" % (x, EXP[x]["support"], EXP[x]["null"],
                                                               EXP[x]["contrary"]) for x in f["experiments"])
    else:
        fb = "Report to the research lead which inventory rows (%s) the behaviour now closes." % claims
    p["converge"] = ("/speckit-converge %s. Done when: %s. Evidence files: %s. Feedback to the paper: %s Null-result "
                     "handling: a null or contrary result completes the feature exactly like a supporting one; record "
                     "it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the "
                     "ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`." % (
                         i, f["accept"], ", ".join(f["evidence"]), fb))
    return p


def render_prompts(feats):
    L = ["# Round 6 Spec Kit prompts (RP-161)", "",
         "One file for all Round 6 features (owner 2026-12-03). Each `## R6-NNN` section is an agent brief followed by "
         "eight ready-to-paste prompts, one per Spec Kit skill in order. Rendered from the feature table by "
         "`docs/lab/round6/tools/build_proposal.py`; edit the table, not this file. Replace R6-NNN with the MG id the "
         "lead assigns.", "", "Checklist rule for every feature: tick and fix checklists right after "
         "/speckit-checklist and before /speckit-analyze; 0 unchecked items at merge.", "", "## Index", ""]
    for f in feats:
        L.append("- [%s - %s](#%s) (%s, %s, %s)" % (rid(f["n"]), f["name"], anchor(f), f["theme"], f["kind"], f["cost"]))
    L.append("")
    for f in feats:
        i = rid(f["n"])
        L += ['<a id="%s"></a>' % anchor(f), "", "## %s - %s" % (i, f["name"]), "",
              "- **Goal**: %s" % f["scope"],
              "- **Paper claims served**: %s (theme %s, %s)" % (", ".join(f["reasons"]) or "cross-cutting", f["theme"],
                                                             THEMES[f["theme"]]),
              "- **Phase, kind, cost, predecessors**: %s; %s; %s; %s" % (f["phase"], f["kind"], f["cost"],
                                                                       ", ".join(f["preds"]) if f["n"] != 60 else
                                                                       "all R6 features"),
              "- **Files and area**: %s" % ", ".join(f["files"]),
              "- **Preregistered hypothesis and analysis**: %s" % hyp_text(f),
              "- **Acceptance tests**: `ctest --preset windows-msvc-release -R \"%s\"`; %s" % (ctest_regex(f["tests"]),
                                                                                             f["accept"]),
              "- **Data and fixtures**: %s" % f["fixtures"],
              "- **Null result**: %s" % null_text(f),
              "- **Constraints**: %s" % COMMON, "",
              "### Spec Kit prompts", ""]
        p = prompts(f)
        for k, s in enumerate(SKILLS, 1):
            L += ["#### %d. /speckit-%s" % (k, s), "", "```text", p[s], "```", ""]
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


def render_plan(feats, bl, gap):
    from r6_themes import T
    n_exp_feat = sum(f["kind"] == "experiment" for f in feats)
    n_inst = sum(f["kind"] == "build" for f in feats)
    L = ["# Round 6 plan: the Round 6 evidence release (RP-159)", "",
         "Research proposal for the owner's decision; it stays backlog until the owner starts Round 6. Research writes "
         "plans only; engineering builds and runs everything below as Round 6 features after the owner starts the round.",
         "",
         "## Deliverable: Round 6 evidence release", "",
         "Round 6 ends with one release in which every reason of every paper claim (inventory.md rows C01-R1..C20-R4) is "
         "backed by a preregistered experiment that was executed autonomously, or by a shipped, tested instrument; the "
         "results (including null and contrary ones) are rendered automatically from the result files into the paper's "
         "tables by the evidence bridge (R6-058) and the results-to-paper generator (R6-082); the release itself "
         "(manifest, hashed bundle, lineage, claim-status dashboard, paper-update proposals) is produced by R6-090 "
         "\"Round 6 evidence release\", and R6-060 reconciles it. Nothing in the release depends on "
         "a listening judgement, a participant, or a model call made during Round 6.", "",
         "## Rules for every feature", "",
         "- Full autonomy: every feature is completable end to end by an engineering agent with no owner or human step. "
         "Every feature has cost `offline` and no blocker: no owner-run arm, no human validation, no listening, no "
         "participants, no new spending and no LM Studio use. LLM arms run on the deterministic mock provider (R6-032) "
         "and on a replay arm of stored redacted Round 5 responses (R6-106) at 0 USD; replay evidence covers the "
         "recorded model versions, prompts and dates only. A paid or live-local arm appears only as an optional "
         "extension (not part of pass; needs a new owner cap).",
         "- Scriptable studio CLI: every studio action an experiment uses is reachable headless from the command line "
         "with JSON in and out, stable exit codes and a batch/script mode (studio CLI core R6-061). Every experiment "
         "runs through that CLI via the R6-002 runner, so a Claude Code session can script and execute it.", "",
         "## Summary", "",
         "- Features: %d (placeholder ids R6-%03d..R6-%03d; ids need not be contiguous), %d experiment features and %d "
         "build features, in %d themes and %d batches." % (
             len(feats), feats[0]["n"], feats[-1]["n"], n_exp_feat, n_inst, len(T), len(bl)),
         "- Experiments: %d preregistered entries, all offline (0 USD)." % len(EXPERIMENTS),
         "- Baseline: Round 5 merged code; root predecessor MG-643.",
         "- Round 5 status: 29/32 pass at 85739b61 (MG-638, MG-639, MG-643 pending). Passing a gate is not an "
         "evaluation; nothing in this plan treats it as evidence for a claim.",
         "- Inputs: `inventory.md` (RP-158: 20 claims x 4 reasons vs code). Artefacts: `ledger-proposal.json` (RP-160), "
         "`prompts.md` (RP-161, one file, eight Spec Kit prompts per feature), `experiments-r6.md` (RP-162). All four "
         "are rendered from one set of tables (`tools/r6_*.py` plus `tools/blocks/*.py`) by `tools/build_proposal.py` "
         "and checked by `tools/validate_round6.py`.", "",
         "## Golden principles (binding for every Round 6 feature)", "",
         "1. Preregister: every experiment has a frozen entry (hash in the manifest before the first run); deviations are logged.",
         "2. State the falsifier; include baselines and ablations (plan vs no plan; procedural vs learned vs checked-LLM realiser).",
         "3. Fixed seeds, pinned builds, sha256 hashes and manifests; the compiler is recorded.",
         "4. Report null and contrary results like supporting ones; a feature is done when its analysis ran, not when it supports.",
         "5. No fabricated listening and no human-participant study; metrics are diagnostics, not quality judgements.",
         "6. Independent fixtures, no copied music, no artist imitation.",
         "7. Measure before claiming benefit (new modes stay opt-in until their experiment reports).",
         "8. Offline by default; no silent provider fallback; no automatic resend of uncertain requests; no spending; mock and replay arms only (paid or live-local arms are optional extensions outside the pass).",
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
          "None of these is run in Round 6 and none blocks a record; each would need a new owner decision or cap.", "",
          "| Extension | Features | What the pass uses instead |", "|---|---|---|",
          "| Paid provider arms with new calls (E18-E21) | R6-038..R6-041 | readiness entries: mock arm plus coverage census (replay only on cells E33 binds exactly); E56 observational re-analysis of the MG-286 cells |",
          "| Live local Qwen arm (E22) | R6-042 | readiness entry: mock arm plus coverage census; recorded Qwen seed spread in E56 |",
          "| Third-party MIDI reader download (E07) | R6-028 | two in-house comparison methods |",
          "| Second toolchain or machine (E01) and power-cut arm (E08) | R6-022, R6-026 | local census over repeats and two build configurations plus /fp ablation; process-kill arm |",
          "| OS packet capture (E15) | R6-048 | out-of-process endpoint polling (any endpoint counts) with the in-process R6-032 mock |", "",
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
          "- Round 5 stored provider metadata, not reply bodies, for most arms, and none of the RQ01/RQ04/RQ05 arms ran "
          "on the R6-004 briefs: E18-E22 are readiness entries whose replay arms run only on cells the E33 census binds "
          "exactly, and they end `not_estimable` with the coverage table when nothing binds. The only LLM comparison "
          "with data is E56, an observational re-analysis of the MG-286 cells (30 prompts, one model version per "
          "provider, one prompt kit), which holds only for those recorded runs and is not RQ01.",
          "- Mock-arm results check the pipeline only and are never reported as model results.",
          "- Detector error rates are against planted transforms from our own fixtures, not human-annotated corpora.",
          "- Human-reference bands use published statistics with their own definitions; mismatched measures are refused, "
          "so some metrics will have no band.",
          "- The plan assumes Round 5 as gated at 85739b61; any Round 5 change after that is a divergence to note.", ""]
    return "\n".join(L)


def main():
    feats = sorted(FEATURES, key=lambda f: f["n"])
    finalize_calibration(feats)
    finalize_release(feats)
    finalize_integration(feats)
    bl = batches(feats)
    with open(os.path.join(ROOT, "ledger-proposal.json"), "w", encoding="utf-8", newline="\n") as fh:
        json.dump(render_proposal(feats, bl), fh, indent=2, ensure_ascii=False)
        fh.write("\n")
    with open(os.path.join(ROOT, "experiments-r6.md"), "w", encoding="utf-8", newline="\n") as fh:
        fh.write(render_experiments())
    with open(os.path.join(ROOT, "prompts.md"), "w", encoding="utf-8", newline="\n") as fh:
        fh.write(render_prompts(feats))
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
