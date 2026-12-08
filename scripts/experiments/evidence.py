"""Unattended evidence pipeline (MG-786, R6-076): run every registered experiment entry with one command.

  python -I scripts/experiments/evidence.py check [--root DIR] [--registry FILE]
  python -I scripts/experiments/evidence.py registry --write [--root DIR]
  python -I scripts/experiments/evidence.py results write|check|self-test|test   (MG-679 results registry)
  python -I scripts/experiments/evidence.py run-all [--out DIR] [--dry-run] [--only Exx] [--rerun-all] [--jobs N]
                                                    [--bin-root DIR | --dev-bin DIR] [--root DIR] [--registry FILE]

The registry (evidence_registry.json) lists every entry of docs/lab/round6/experiments-r6.md exactly once. run-all
orders the entries by their dependencies (ties by entry id), decides per entry run / reuse / not_run / blocked /
entry_hash_mismatch and runs each `run` entry through run_experiment.py, which calls only the studio CLI. A committed
result is reused only when its manifest matches the reuse key. Exit codes (R6-061): 0 the command did its job (verdict
in `outcome`: complete, run_failed, entry_hash_mismatch, selfcheck_failed), 2 usage, 3 io, 5 validation (malformed
registry). Offline: no provider, no network, 0 USD. Contract: specs/786-*/contracts/evidence-cli.md.

  python -I scripts/experiments/evidence.py run-all --resume RUN-DIR (--bin-root DIR | --dev-bin DIR)     (MG-789)
  python -I scripts/experiments/evidence.py bundle RUN-DIR [--out FILE]                                    (MG-791)
  python -I scripts/experiments/evidence.py verify BUNDLE.zip                                              (MG-791)
  python -I scripts/experiments/evidence.py selfcheck RUN-DIR [--phase pre|post|all] (--bin-root | --dev-bin) (MG-790)
  python -I scripts/experiments/evidence.py cli-reference write|check|deterministic --program <midigenesis_ws|none> (MG-754)

run-all journals every stage (journal.jsonl: plan, each run entry, summary, bundle; checksummed records with input and
output sha256) and writes its own files atomically; --resume reuses the verified prefix and re-runs the rest (outcome
stale_journal when a record before the last is damaged). It runs the self-check's preflight before any entry and its
postflight before the summary (selfcheck.json; outcome selfcheck_failed on a failed check) and ends with a
deterministic bundle (bundle.zip, bundle-manifest.json: content root over the canonical, non-volatile part;
environment root over timings, hosts, paths and raw files). Contracts: specs/789-*, 790-*, 791-*/contracts/.

  python -I scripts/experiments/evidence.py cleanroom --reference BUNDLE (--candidate BUNDLE | --commit SHA [--dev-bin DIR])
                                                      [--report-dir DIR]                                   (MG-795)

cleanroom compares the content part of two bundles byte for byte (outcome identical, content_differs naming each file
with its first differing offset, invalid_bundle; environment differences are listed by field and never change the
verdict). With --commit it first checks the commit out into a fresh detached worktree under out/cleanroom/, builds the
Release targets with the committed presets (skipped with --dev-bin: development, never of record), runs the pipeline
there and bundles it; the worktree is always removed and the main checkout is left unchanged (cleanroom_failed names a
failed step). Report: cleanroom-report.json and .md. Contract: specs/795-*/contracts/cleanroom.md.

  python -I scripts/experiments/evidence.py lineage write BUNDLE --tables LIST [--out DIR]                   (MG-796)
  python -I scripts/experiments/evidence.py lineage query ID [--lineage DIR]
  python -I scripts/experiments/evidence.py lineage check BUNDLE [--lineage DIR]

lineage writes one W3C PROV-JSON record per table and inline number of the table list (default folder lineage/ beside
the bundle): table <- render <- result files <- runner activity <- frozen entry, fixture set, executables (binary hash
and --version --json fields), seeds and studio CLI command lines, every value read from the bundle. check validates the
PROV-JSON structure, walks every chain and compares every hash with the bundle (outcome lineage_ok or lineage_broken
naming each table). Contract: specs/796-*/contracts/lineage.md.

  python -I scripts/experiments/evidence.py claims holm [--root DIR] [--out DIR]                            (MG-820)
  python -I scripts/experiments/evidence.py claims table [--root DIR] [--out DIR]

claims holm adjusts each claim family once (stats.holm over every preregistered contrast member; not_run, not_estimable
and missing members count with p = 1 and are named) and once across all registered primaries, writing
family-table.json; claims table writes claim-table.md and .json: every inventory reason with its before status
(inventory column (e)), the entries that target it and its after status by the frozen claim-table rules, plus the
round-level count against six. Both refuse (exit 5) when the rules differ from frozen.json. Default folder:
docs/lab/engineering/rounds/round6/evidence-release/. Contract: specs/820-*/contracts/claims.md.

  python -I scripts/experiments/evidence.py build-freeze [--commit REV] [--check-only | --rehearse] [--rebuild] [--root DIR]
                                                                                                            (MG-769)
  python -I scripts/experiments/evidence.py build-check record|after-products|configurations [--root DIR]

build-freeze checks the freeze preconditions at the freeze commit (every ledger predecessor of MG-769 and every id of
evidence-build-preconditions.json passed with a gated revision that is an ancestor; both prompt-parser branches merged
or excluded; the commit is main or an ancestor), then builds release, core-release and fp-fast-probe (CXXFLAGS=/fp:fast)
once from a detached worktree into out/r6-evidence/<commit>/ of the main checkout and writes the evidence-build record
(outcome frozen; refusals refused_preconditions, refused_parser_inputs, refused_commit_not_on_main, already_frozen,
build_failed, build_inconsistent). --rebuild rebuilds release into <commit>-rebuild-<n> and compares the version fields
only (rebuild_matches, rebuild_differs). --rehearse runs the same build path without the precondition refusal (it
reports what the preconditions would say) into out/r6-evidence-rehearsal/<commit>/ only and never writes a record
(outcome rehearsed or build_failed); --rehearse --rebuild compares a release rebuild with that rehearsal. build-check runs the three governance checks (pre_freeze without a record):
no build-input change after the freeze commit, every predecessor an ancestor, and the configuration fields.
Contract: specs/769-*/contracts/evidence-build-cli.md.

  python -I scripts/experiments/evidence.py tables [--root DIR] [--out DIR] [--family-table FILE]          (MG-821)

tables renders the Results v2 tables from the result files, the experiments file and family-table.json, one marked
Markdown fragment per table spec of evidence-release/table-specs/ plus numbers.md (inline numbers), into
evidence-release/tables/ (never docs/lab/paper/). Rounding half to even at each column's places; p below 0.001 as
`< 0.001`; missing values as `-`. Contract: specs/821-*/contracts/tables-cli.md.

  python -I scripts/experiments/evidence.py reproduce --build-dir DIR [--root DIR] [--out DIR]             (MG-823)

reproduce checks DIR against the evidence-build record (wrong_build, exit 5, before any run), re-runs every registered
entry with run-all --rerun-all, re-renders the claim table and the tables from the re-run results in a shadow root and
compares every value with the committed one: exact (differs, exit 5, first difference named), volatile (ignored and
counted) and timing (listed, never failing); reproduced exits 0. Contract: specs/823-*/contracts/reproduce-cli.md.

  python -I scripts/experiments/evidence.py drift-check [--manuscript FILE] [--tables DIR]                 (MG-824)

drift-check compares every marked table region and inline number of the manuscript (default
docs/lab/paper/manuscript.md, read only) with the fragments rendered by `tables` (default evidence-release/tables/),
after LF and trailing-space normalisation, and reports numerals typed by hand inside marked results sections plus the
marker coverage. Outcome clean or drift (both exit 0); a missing manuscript, folder or fragment exits 3. Contract:
specs/824-*/contracts/drift-cli.md.

  python -I scripts/experiments/evidence.py release assemble (--bin-root DIR | --dev-bin DIR | --run RUN-DIR)
                                [--reproduce-build DIR] [--manuscript FILE] [--studio EXE] [--out DIR]     (MG-826)
  python -I scripts/experiments/evidence.py release check [--release DIR] [--bundle FILE]

release assemble runs, without a human step, the pipeline with reuse (or takes a finished run folder), verify, claims
holm and table, tables, lineage, reproduce (with a build), the CLI reference, the drift check and the citation check,
and writes release-manifest.json and README.md into evidence-release/ (outcome assembled, assembled_with_findings or
run_failed; of_record only on the evidence build). release check gives verified or the named defects (incomplete,
hash_mismatch, selfcheck_failed, claim_status_mismatch, holm_mismatch, reproduce_differs); drift, citations and claim
statuses are findings. Contract: specs/826-*/contracts/release-cli.md.

  python -I scripts/experiments/evidence.py validity write|check|test --studio EXE                          (MG-807)
  python -I scripts/experiments/evidence.py validity summary-check

validity write folds the E41, E43 and E44 results, read through the results registry, into card-results files under
results/validity/ (with index.json), re-renders metric-cards/ with the shipped card renderer and writes
validity-summary.md. check walks the citation chain (broken) and compares a fresh rendering with the pages (stale);
summary-check compares the summary's counts with metric-cards/index.md. Contract: specs/807-*/contracts/.
"""
import argparse
import concurrent.futures
import contextlib
import datetime
import decimal
import hashlib
import io
import json
import math
import os
import platform
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import time
import zipfile
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import freeze  # noqa: E402
import stats  # noqa: E402
import run_experiment as RX  # noqa: E402
from run_experiment import (RESULTS, git, read_json, scripts_sha256, sha256, sha256_lf,  # noqa: E402
                            wording_problems)

EXIT_OK, EXIT_USAGE, EXIT_IO, EXIT_VALIDATION = 0, 2, 3, 5
REGISTRY = "scripts/experiments/evidence_registry.json"
REGISTRY_SCHEMA = "midigenesis.r6.evidence_registry.v1"
PLAN_SCHEMA = "midigenesis.r6.evidence_plan.v1"
SUMMARY_SCHEMA = "midigenesis.r6.evidence_summary.v1"
CHECK_SCHEMA = "midigenesis.r6.evidence_check.v1"
ID_MAP = "docs/lab/engineering/rounds/round6/id-map.json"
PROMPTS = "docs/lab/round6/prompts.md"
EVIDENCE_BUILD = "docs/lab/engineering/rounds/round6/evidence-build.json"
FIXTURE_MANIFEST = "tests/fixtures/r6/manifest.json"
HOLDOUT = "tests/fixtures/r6/holdout/"
HOLDOUT_USERS = ("E43", "E63")
PIPELINE_OUT = "out/r6-pipeline"
RUNNER = Path(__file__).resolve().parent / "run_experiment.py"
INDEX_ROW = re.compile(r"^\| \[(E\d+)\]\(#e\d+\) \| (.*?) \| (\w+) \|.*\| (R6-\d+(?:, R6-\d+)*) \| ([\w-]+) \| "
                       r"`([0-9a-f]{64})` \|\s*$", re.M)
DONE = ("support", "null", "contrary", "not_estimable")   # result outcomes that complete an entry
MAX_JOBS = 4                                             # helper-process cap (CLAUDE.md)
# Curated dependencies (reason recorded in the registry): E26 reruns everything, E39 reads the final primaries,
# E63's comparator is the E57b tuning rate.
DEPENDENCIES = {"E26": ("*", "end-to-end rerun after every other registered entry"),
                "E39": ("contrast", "specification curve over the final confirmatory primaries"),
                "E63": (["E57"], "comparator is the E57b tuning rate")}
REUSE_KEY = ("entry_sha256", "evidence_source_commit", "preset", "compiler", "seeds", "fixture_set_sha256",
             "driving_commit", "scripts_r6_sha256", "runner_version")


class Fail(Exception):
    """The tool could not do its job: an exit code of 2, 3 or 5 with one diagnostic line."""

    def __init__(self, code, msg):
        super().__init__(msg)
        self.code = code


def dumps(doc) -> str:
    return json.dumps(doc, indent=2, sort_keys=True, allow_nan=False) + "\n"


# ------------------------------------------------------------------------------------------------------ registry
def index(root: Path) -> dict:
    """{Exx: {title, weight, features [R6], cost, sha256, text}} from the experiments Index and entry texts."""
    try:
        text = freeze.read_text_lf(root / freeze.EXPERIMENTS)
    except OSError as e:
        raise Fail(EXIT_IO, f"cannot read {freeze.EXPERIMENTS}: {e}")
    texts = freeze.entry_texts(text)
    out = {}
    for m in INDEX_ROW.finditer(text):
        eid, title, weight, feats, cost, sha = m.groups()
        out[eid] = {"title": title, "weight": weight, "features": [f.strip() for f in feats.split(",")],
                    "cost": cost, "sha256": sha, "text": texts.get(eid)}
    return out


def studio_steps(root: Path, r6: str) -> list:
    """The `Studio steps (owning feature)` commands of a feature's prompt section, in order."""
    p = root / PROMPTS
    if not p.is_file():
        return []
    text = freeze.read_text_lf(p)
    start = text.find(f'<a id="{r6.lower()}"></a>')
    if start < 0:
        return []
    end = text.find('<a id="r6-', start + 10)
    section = text[start:end if end > 0 else len(text)]
    m = re.search(r"^Studio steps \(owning feature\): (.*)$", section, re.M)
    return re.findall(r"`(studio [^`]+)`", m.group(1)) if m else []


def generate(root: Path) -> dict:
    """The registry generated from the Index, the id map and the prompts (registry --write)."""
    idx = index(root)
    idmap = {f["r6"]: f["mg"] for f in (read_json(root / ID_MAP) or {}).get("features", [])}
    contrast = sorted(e for e, v in idx.items() if v["weight"] == "contrast")
    entries = []
    for eid in sorted(idx, key=lambda e: int(e[1:])):
        v = idx[eid]
        r6 = v["features"][0]
        deps, why = DEPENDENCIES.get(eid, ([], ""))
        deps = (sorted(e for e in idx if e != eid) if deps == "*" else
                [e for e in contrast if e != eid] if deps == "contrast" else list(deps))
        nn = eid[1:].zfill(2)
        entries.append({
            "id": eid, "r6": r6, "feature": idmap.get(r6), "cost": v["cost"], "entry_sha256": v["sha256"],
            "runner": [eid], "studio_steps": studio_steps(root, r6),
            "inputs": [freeze.EXPERIMENTS, FIXTURE_MANIFEST] + ([HOLDOUT] if eid in HOLDOUT_USERS else []),
            "outputs": [f"{RESULTS}/E-{nn}/"],
            "depends_on": sorted(deps, key=lambda e: int(e[1:])), "depends_reason": why})
    return {"schema": REGISTRY_SCHEMA,
            "note": "MG-786: generated by `python -I scripts/experiments/evidence.py registry --write`; every entry of "
                    "docs/lab/round6/experiments-r6.md exactly once; optional-extension arms (paid or live-local) are "
                    "never registry content.",
            "experiments_sha256": sha256_lf(root / freeze.EXPERIMENTS), "entries": entries}


def load_registry(path: Path) -> dict:
    """The registry, or Fail(3) unreadable / Fail(5) malformed (schema, ids, cycle, unknown dependency)."""
    try:
        raw = path.read_text(encoding="utf-8")
    except OSError as e:
        raise Fail(EXIT_IO, f"cannot read registry {path.name}: {e.strerror or e}")
    try:
        reg = json.loads(raw)
    except ValueError as e:
        raise Fail(EXIT_VALIDATION, f"registry is not JSON: {e}")
    if not isinstance(reg, dict) or reg.get("schema") != REGISTRY_SCHEMA or not isinstance(reg.get("entries"), list):
        raise Fail(EXIT_VALIDATION, f"registry schema is not {REGISTRY_SCHEMA} with an entries list")
    ids = set()
    for e in reg["entries"]:
        if not isinstance(e, dict) or not freeze.ENTRY_ID.match(str(e.get("id", ""))) or \
                not isinstance(e.get("depends_on", []), list):
            raise Fail(EXIT_VALIDATION, f"registry entry malformed: {e!r:.120}")
        ids.add(e["id"])
    for e in reg["entries"]:
        for d in e.get("depends_on", []):
            if d not in ids:
                raise Fail(EXIT_VALIDATION, f"{e['id']} depends on unknown entry {d}")
    order(reg)  # raises on a cycle
    return reg


def check(root: Path, reg: dict) -> dict:
    """Registry against the preregistered entry list: problems give selfcheck_failed, a stale hash entry_hash_mismatch."""
    idx = index(root)
    problems, stale = [], []
    seen = {}
    for e in reg["entries"]:
        seen[e["id"]] = seen.get(e["id"], 0) + 1
    for eid in sorted(idx, key=lambda x: int(x[1:])):
        if eid not in seen:
            problems.append(f"{eid}: preregistered entry missing from the registry")
    for eid, n in sorted(seen.items()):
        if n > 1:
            problems.append(f"{eid}: listed {n} times")
        if eid not in idx:
            problems.append(f"{eid}: not a preregistered entry")
    for e in reg["entries"]:
        v = idx.get(e["id"])
        if any(k in e for k in ("arm", "arms")):
            problems.append(f"{e['id']}: carries an arm; optional-extension arms are never registry content")
        if v and e.get("cost") != v["cost"]:
            problems.append(f"{e['id']}: cost {e.get('cost')!r} differs from the Index ({v['cost']})")
        if v and (e.get("entry_sha256") != v["sha256"] or v["text"] is None or freeze.sha256_text(v["text"]) != v["sha256"]):
            stale.append(e["id"])
    outcome = "selfcheck_failed" if problems else "entry_hash_mismatch" if stale else "complete"
    return {"schema": CHECK_SCHEMA, "outcome": outcome, "entries": len(reg["entries"]), "preregistered": len(idx),
            "problems": problems, "entry_hash_mismatch": sorted(set(stale))}


def order(reg: dict) -> list:
    """Kahn's algorithm, the ready set sorted by entry number: independent of registry and file order."""
    deps = {e["id"]: set(e.get("depends_on", [])) for e in reg["entries"]}
    key = lambda x: int(x[1:])  # noqa: E731
    ready = sorted((e for e, d in deps.items() if not d), key=key)
    out, done = [], set()
    while ready:
        e = ready.pop(0)
        out.append(e)
        done.add(e)
        ready = sorted(set(ready) | {x for x, d in deps.items() if x not in done and d <= done}, key=key)
    if len(out) != len(deps):
        raise Fail(EXIT_VALIDATION, "dependency cycle among " + ", ".join(sorted(set(deps) - done, key=key)))
    return out


# ------------------------------------------------------------------------------------------------------ reuse
def current_key(root: Path, entry_sha: str):
    """The reuse key of a run now, or (None, why) when no evidence build is recorded."""
    rec = read_json(root / EVIDENCE_BUILD)
    if not isinstance(rec, dict) or not rec.get("source_commit"):
        return None, "no evidence-build record (MG-769 pending): nothing is reused"
    cfg = (rec.get("configurations") or {}).get("release") or next(iter((rec.get("configurations") or {}).values()), {})
    fm = read_json(root / FIXTURE_MANIFEST) or {}
    return {"entry_sha256": entry_sha, "evidence_source_commit": rec.get("source_commit"), "preset": cfg.get("preset"),
            "compiler": cfg.get("compiler"), "seeds": fm.get("run_seeds") or [],
            "fixture_set_sha256": fm.get("set_sha256"), "scripts_r6_sha256": scripts_sha256(root),
            "runner_version": freeze.RUNNER_VERSION}, ""


def reuse_check(root: Path, eid: str, key):
    """(reusable, detail): detail holds the matched values or the first differing field."""
    folder = root / RESULTS / f"E-{eid[1:].zfill(2)}"
    man, res = read_json(folder / "manifest.json"), read_json(folder / "result.json")
    if not isinstance(man, dict) or not isinstance(res, dict):
        return False, {"reason": "no committed result"}
    if not man.get("of_record") or res.get("outcome") not in DONE:
        return False, {"reason": "committed result is not of record or did not complete"}
    if key is None:
        return False, {"reason": "no evidence-build record"}
    matched = {}
    for k in REUSE_KEY:
        got = man.get(k)
        if k == "driving_commit":
            ok = bool(got) and git(root, "merge-base", "--is-ancestor", got, "HEAD") is not None
        else:
            ok = got == key[k]
        if not ok:
            return False, {"reason": f"reuse key differs: {k}", "field": k}
        matched[k] = got
    return True, {"matched": matched, "manifest_sha256": sha256((folder / "manifest.json").read_bytes())}


# ------------------------------------------------------------------------------------------------------ plan and run
def plan(root: Path, reg: dict, only=None, rerun_all=False) -> dict:
    idx = index(root)
    by_id = {e["id"]: e for e in reg["entries"]}
    ids = order(reg)
    if only:
        keep, todo = set(), [only]
        while todo:
            e = todo.pop()
            if e not in keep:
                keep.add(e)
                todo += by_id[e].get("depends_on", [])
        ids = [e for e in ids if e in keep]
    key_now, why = (None, "")
    rows, decided = [], {}
    for eid in ids:
        e, v = by_id[eid], idx.get(eid) or {}
        row = {"id": eid, "depends_on": e.get("depends_on", []), "cost": e.get("cost")}
        computed = freeze.sha256_text(v["text"]) if v.get("text") else None
        blockers = [d for d in e.get("depends_on", []) if decided.get(d) not in ("run", "reuse")]
        if e.get("entry_sha256") != computed:
            row.update(decision="entry_hash_mismatch", reason=f"registry {e.get('entry_sha256')} != entry {computed}")
        elif e.get("cost") != "offline":
            row.update(decision="not_run", reason=f"cost_class_{e.get('cost')}: needs a new owner cap or LM Studio")
        elif blockers:
            row.update(decision="blocked", reason="depends on " + ", ".join(blockers), blocked_by=blockers)
        else:
            key_now, why = current_key(root, computed)
            ok, detail = (False, {"reason": "--rerun-all"}) if rerun_all else reuse_check(root, eid, key_now)
            if not ok and key_now is None and not rerun_all:
                detail["reason"] += f"; {why}"
            row.update(decision="reuse" if ok else "run", reason="reuse key matches" if ok else detail["reason"],
                       reuse=detail)
        decided[eid] = row["decision"]
        rows.append(row)
    return {"schema": PLAN_SCHEMA, "registry_entries": len(reg["entries"]), "order": ids, "only": only,
            "rerun_all": rerun_all, "entries": rows}


def run_entry(root: Path, eid: str, out: Path, bins, clock):
    """Run one entry through the runner into out/E-NN; returns (runner exit, result.json, manifest.json)."""
    folder = out / f"E-{eid[1:].zfill(2)}"
    cmd = [sys.executable, "-I", str(RUNNER), eid, "--root", str(root), "--out", str(folder), *bins]
    if clock:
        cmd += ["--clock", clock]
    try:
        p = subprocess.run(cmd, capture_output=True, timeout=7200, cwd=str(root))
        code = p.returncode
        folder.mkdir(parents=True, exist_ok=True)
        (folder / "runner.log").write_bytes(p.stdout + b"\n--- stderr ---\n" + p.stderr)
    except subprocess.TimeoutExpired:
        code = None
    return code, read_json(folder / "result.json"), read_json(folder / "manifest.json"), folder


def summarize_status(row, code, res, man, folder, root):
    out = {"id": row["id"], "runner_exit": code, "result_outcome": (res or {}).get("outcome"),
           "reason": (res or {}).get("reason")}
    out["status"] = "ran" if code == 0 and out["result_outcome"] in DONE else "failed"
    if out["status"] == "failed" and not out["reason"]:
        out["reason"] = "runner timeout" if code is None else f"runner exit {code}"
    mpath = folder / "manifest.json"
    out["manifest_sha256"] = sha256(mpath.read_bytes()) if mpath.is_file() else None
    out["folder"] = folder.name  # relative to the run folder (summary `out`)
    out["songs"] = (man or {}).get("songs")
    return out


# ------------------------------------------------------------------------------------------------------ atomic writes
# MG-789: the pipeline's own files are written whole or not at all; `point()` is the test-only kill point hook
# (--test-pause-file / --test-pause-at), inert unless those options are given.
HOOK = {"file": None, "at": 0, "n": 0}


def point(label):
    if HOOK["file"] is None:
        return
    HOOK["n"] += 1
    paused = HOOK["n"] == HOOK["at"]
    with open(HOOK["file"], "a", encoding="utf-8") as f:
        f.write(f"{HOOK['n']} {label}\n" + (f"PAUSED {HOOK['n']} {label}\n" if paused else ""))
    if paused:
        time.sleep(900)  # the test kills the process tree here


def atomic_write(path: Path, data: bytes):
    tmp = path.with_name(f".{path.name}.tmp")
    with open(tmp, "wb") as f:
        f.write(data)
        f.flush()
        os.fsync(f.fileno())
    point(f"atomic:{path.name}")
    os.replace(tmp, path)


def canon_json(doc) -> bytes:
    return json.dumps(doc, sort_keys=True, separators=(",", ":"), ensure_ascii=False).encode("utf-8")


# ------------------------------------------------------------------------------------------------------ bundle (MG-791)
BUNDLE_SCHEMA = "midigenesis.r6.bundle_manifest.v1"
VERIFY_SCHEMA = "midigenesis.r6.bundle_verify.v1"
ENV_FILES = ("run.log", "journal.jsonl", "resume.json", "selfcheck-probe.json")   # environment part as a whole
NOT_INPUT = ("bundle.zip", "bundle-manifest.json")
BINARY = (".mid", ".midi", ".zip", ".wav", ".png", ".gz")
VOLATILE_KEYS = frozenset((
    "started_utc", "ended_utc", "utc", "timestamp", "duration_s", "duration_ms", "elapsed_s", "elapsed_ms", "host",
    "hostname", "pid", "cwd", "binary_sha256_informational", "envelope_sha256", "manifest_sha256", "samples",
    "achieved_interval_ms", "bound_sweeps", "recorded_inputs"))
ISO = re.compile(r"\d{4}-\d\d-\d\dT\d\d:\d\d(?::\d\d)?(?:\.\d+)?(?:Z|[+-]\d\d:?\d\d)")
ABS = re.compile(r"(?:\b[A-Za-z]:[\\/]|\\\\[^\\\s])[^\s\"'<>|*?]*")
ZIP_DATE = (1980, 1, 1, 0, 0, 0)


def volatile_str(x) -> bool:
    return isinstance(x, str) and bool(ISO.search(x) or ABS.search(x) or re.match(r"/[A-Za-z]", x))


def strip_volatile(v):
    """A JSON value without volatile keys and strings, floats rounded to 12 significant digits."""
    if isinstance(v, dict):
        return {k: strip_volatile(x) for k, x in v.items() if k not in VOLATILE_KEYS and not volatile_str(x)}
    if isinstance(v, list):
        return [strip_volatile(x) for x in v if not volatile_str(x)]
    if isinstance(v, float):
        return float(f"{v:.12g}")
    return v


def canonical(rel: str, raw: bytes) -> bytes:
    """The content form of one run-folder file (contracts/bundle.md)."""
    if rel.lower().endswith(BINARY):
        return raw
    try:
        text = raw.decode("utf-8").replace("\r\n", "\n")
    except UnicodeDecodeError:
        return raw
    try:
        if rel.endswith(".json"):
            return (json.dumps(strip_volatile(json.loads(text)), sort_keys=True, indent=2, ensure_ascii=False)
                    + "\n").encode("utf-8")
        if rel.endswith(".jsonl"):
            lines = [json.dumps(strip_volatile(json.loads(ln)), sort_keys=True, separators=(",", ":"),
                                ensure_ascii=False) for ln in text.split("\n") if ln.strip()]
            return "".join(ln + "\n" for ln in lines).encode("utf-8")
    except ValueError:
        pass  # not JSON after all: canonical text
    return ABS.sub("<path>", ISO.sub("<utc>", text)).encode("utf-8")


def utf8_sorted(names):
    return sorted(names, key=lambda s: s.encode("utf-8"))


# ---- chore C30(b): the runtime a build or run used, recorded only (no compiler or runtime pin) ----
JOB_FALLBACK = re.compile(r"mg_job_run: no private desktop \(([^)\n]*)\)")
JOB_PRIVATE = re.compile(r"mg_job_run: (?:using a |on a )?private desktop")


def math_runtime() -> str:
    """The C runtime behind erfc/exp/log on this machine, as mg::platform::mathRuntime() prints it:
    "ucrtbase <file version>" on Windows, "glibc <version>" on Linux, "libsystem_m macOS <product version>" on macOS
    (chore C48-2; sysctl kern.osproductversion, as the C++ seam), "<library> unknown" when unreadable."""
    if sys.platform == "darwin":
        import ctypes
        libc = ctypes.CDLL("/usr/lib/libSystem.B.dylib")
        buf, size = ctypes.create_string_buffer(64), ctypes.c_size_t(63)
        if libc.sysctlbyname(b"kern.osproductversion", buf, ctypes.byref(size), None, ctypes.c_size_t(0)) == 0 and buf.value:
            return "libsystem_m macOS " + buf.value.decode("ascii", "replace")
        return "libsystem_m unknown"
    if sys.platform != "win32":
        lib, version = platform.libc_ver()
        return f"{lib} {version}" if lib else "libc unknown"
    import ctypes
    from ctypes import wintypes
    k32, ver = ctypes.WinDLL("kernel32"), ctypes.WinDLL("version")
    k32.GetModuleHandleW.restype = wintypes.HMODULE
    k32.GetModuleFileNameW.argtypes = [wintypes.HMODULE, wintypes.LPWSTR, wintypes.DWORD]
    handle = k32.GetModuleHandleW("ucrtbase.dll")
    path = ctypes.create_unicode_buffer(32768)
    if not handle or not k32.GetModuleFileNameW(handle, path, 32768):
        return "ucrtbase unknown"
    size = ver.GetFileVersionInfoSizeW(path.value, None)
    data, info, length = ctypes.create_string_buffer(max(size, 1)), ctypes.c_void_p(), wintypes.UINT()
    if not size or not ver.GetFileVersionInfoW(path.value, 0, size, data) or \
            not ver.VerQueryValueW(data, "\\", ctypes.byref(info), ctypes.byref(length)):
        return "ucrtbase unknown"
    ms, ls = struct.unpack_from("<II", ctypes.string_at(info.value, 16), 8)  # VS_FIXEDFILEINFO dwFileVersionMS/LS
    return f"ucrtbase {ms >> 16}.{ms & 0xFFFF}.{ls >> 16}.{ls & 0xFFFF}"


def crt_mode(tree: Path = None) -> str:
    """How the binaries link the C runtime, from the build tree's CMakeCache.txt: the MSVC runtime library setting or
    a /MD or /MT flag; CMake's default on MSVC is the DLL runtime (MultiThreadedDLL)."""
    if sys.platform != "win32":
        return "shared libc"
    cache = {}
    try:
        for ln in ((tree / "CMakeCache.txt").read_text(encoding="utf-8", errors="replace").splitlines() if tree else []):
            if ":" in ln and "=" in ln and not ln.startswith(("#", "//")):
                cache[ln.split(":", 1)[0]] = ln.split("=", 1)[1].strip()
    except OSError:
        pass
    lib = cache.get("CMAKE_MSVC_RUNTIME_LIBRARY")
    flags = " ".join(cache.get(k, "") for k in ("CMAKE_CXX_FLAGS", "CMAKE_CXX_FLAGS_RELEASE"))
    if lib:
        return f"{'static' if 'DLL' not in lib else 'dynamic'} ({lib})"
    if re.search(r"[/-]MT\b", flags):
        return "static (/MT)"
    if re.search(r"[/-]MD\b", flags):
        return "dynamic (/MD)"
    return "dynamic (MultiThreadedDLL, the CMake default)"


def job_desktop(texts) -> str:
    """Whether the logged job went through C26's private desktop: "fallback:<reason>" when mg_job_run printed its
    fallback line, "private" when it said it used one, "none" when no mg_job_run desktop line was logged."""
    for t in texts:
        m = JOB_FALLBACK.search(t)
        if m:
            return f"fallback:{m.group(1)}"
    return "private" if any(JOB_PRIVATE.search(t) for t in texts) else "none"


def runtime_record(texts=(), tree: Path = None) -> dict:
    """The record block certificate B reads at the candidate commit and at each run of record (evidence-build.json
    "runtime" and the bundle's environment/environment.json "runtime"). Recorded only, never a gate."""
    rt = math_runtime()
    return {"crt_mode": crt_mode(tree), "ucrtbase": rt.split(" ", 1)[1] if rt.startswith("ucrtbase ") else None,
            "math_runtime": rt, "job_desktop": job_desktop(list(texts)),
            "note": "recorded only (chore C30b); no compiler or runtime pin"}


def read_texts(paths) -> list:
    out = []
    for p in paths:
        try:
            out.append(Path(p).read_bytes().decode("utf-8", errors="replace"))
        except OSError:
            pass
    return out


def bundle_rows(entries: dict) -> list:
    return [{"path": n, "part": n.split("/")[0], "size": len(entries[n]), "sha256": sha256(entries[n])}
            for n in utf8_sorted(entries)]


def part_root(rows, part) -> str:
    return sha256(canon_json([{k: r[k] for k in ("path", "size", "sha256")} for r in rows if r["part"] == part]))


def bundle(run: Path, out: Path = None) -> dict:
    """Write the deterministic bundle of a run folder (zip and bundle-manifest.json beside it)."""
    if not run.is_dir():
        raise Fail(EXIT_IO, f"run folder {run.name} missing or not a folder")
    files = utf8_sorted(p.relative_to(run).as_posix() for p in run.rglob("*")
                        if p.is_file() and p.relative_to(run).as_posix() not in NOT_INPUT and not p.name.endswith(".tmp"))
    if not files:
        raise Fail(EXIT_IO, f"run folder {run.name} is empty")
    entries, whole, kept = {}, [], []
    for rel in files:
        raw = (run / rel).read_bytes()
        if rel.rsplit("/", 1)[-1] in ENV_FILES or rel.split("/")[-2:-1] == ["recorded"]:
            entries["environment/raw/" + rel] = raw
            whole.append(rel)
            continue
        entries["content/" + rel] = canonical(rel, raw)
        if entries["content/" + rel] != raw:
            entries["environment/raw/" + rel] = raw
            kept.append(rel)
    logs = read_texts(run / rel for rel in files if rel.endswith((".log", ".jsonl", ".txt")))
    entries["environment/environment.json"] = dumps({"host": platform.node(), "python": platform.python_version(),
                                                     "whole": whole, "raw_kept": kept,
                                                     "runtime": runtime_record(logs)}).encode("utf-8")
    rows = bundle_rows(entries)
    manifest = {"schema": BUNDLE_SCHEMA, "run_id": run.name, "files": rows,
                "content_root": part_root(rows, "content"), "environment_root": part_root(rows, "environment")}
    entries["bundle-manifest.json"] = dumps(manifest).encode("utf-8")
    buf, names = io.BytesIO(), utf8_sorted(entries)
    with zipfile.ZipFile(buf, "w", zipfile.ZIP_STORED) as z:
        for i, name in enumerate(names):
            zi = zipfile.ZipInfo(name, date_time=ZIP_DATE)
            zi.compress_type, zi.create_system, zi.external_attr = zipfile.ZIP_STORED, 3, 0o100644 << 16
            z.writestr(zi, entries[name])
            if i == len(names) // 2:
                point("bundle:mid")
    out = out or run / "bundle.zip"
    atomic_write(out, buf.getvalue())
    atomic_write(out.with_name("bundle-manifest.json"), entries["bundle-manifest.json"])
    return {"schema": BUNDLE_SCHEMA, "outcome": "bundled", "run_id": run.name, "files": len(rows),
            "content_root": manifest["content_root"], "environment_root": manifest["environment_root"]}


def verify(path: Path) -> dict:
    """Recompute every hash of a bundle and both roots; names each mismatching, missing or unlisted entry."""
    try:
        z = zipfile.ZipFile(path)
    except (OSError, zipfile.BadZipFile) as e:
        raise Fail(EXIT_IO, f"cannot read bundle {path.name}: {e}")
    with z:
        names = z.namelist()
        try:
            man = json.loads(z.read("bundle-manifest.json"))
            listed = {r["path"]: r for r in man["files"]}
            if man.get("schema") != BUNDLE_SCHEMA:
                raise ValueError("schema")
        except (KeyError, ValueError, TypeError) as e:
            raise Fail(EXIT_VALIDATION, f"bundle {path.name} has no valid bundle-manifest.json ({e})")
        bad = [{"path": n, "reason": "unlisted"} for n in names if n != "bundle-manifest.json" and n not in listed]
        for name, r in listed.items():
            if name not in names:
                bad.append({"path": name, "reason": "missing"})
                continue
            data = z.read(name)
            if len(data) != r.get("size"):
                bad.append({"path": name, "reason": "size"})
            elif sha256(data) != r.get("sha256"):
                bad.append({"path": name, "reason": "sha256"})
        rows = list(listed.values())
        for part in ("content", "environment"):
            if part_root(rows, part) != man.get(f"{part}_root"):
                bad.append({"path": f"{part}_root", "reason": "root"})
    return {"schema": VERIFY_SCHEMA, "outcome": "bundle_mismatch" if bad else "verified", "files": len(listed),
            "content_root": man.get("content_root"), "mismatches": bad}


# ------------------------------------------------------------------------------------------------------ self-check (MG-790)
SELFCHECK_SCHEMA = "midigenesis.r6.selfcheck.v1"
PIPELINE_FILES = ("plan.json", "summary.json", "run.log", "journal.jsonl", "resume.json", "selfcheck.json",
                  "selfcheck-probe.json", "bundle.zip", "bundle-manifest.json")


def line(phase, check_name, ok, detail, observed=None):
    out = {"phase": phase, "check": check_name, "status": "pass" if ok else "fail", "detail": detail}
    if observed is not None:
        out["observed"] = observed
    return out


def host_of(endpoint: str) -> str:
    return endpoint.rsplit(":", 1)[0].strip("[]")


def violates(ep) -> bool:
    """R6-047: a non-loopback remote peer, or a listening/bound/UDP socket on a non-loopback local address."""
    loop = lambda h: h.startswith("127.") or h == "::1"  # noqa: E731
    remote = host_of(ep.get("remote") or "")
    if remote and remote not in ("0.0.0.0", "::") and not loop(remote):
        return True
    listening = ep.get("proto") == "udp" or ep.get("state") in ("listen", "bound")
    return listening and not loop(host_of(ep.get("local") or ""))


def previous(run: Path, check_name: str):
    old = read_json(run / "selfcheck.json") or {}
    return next((c.get("observed") for c in old.get("checks", []) if c.get("check") == check_name), None)


def preflight(root: Path, reg: dict, a, run: Path) -> list:
    """entry_hashes, fixture_manifest, evidence_build, outbound_probe (spec Definitions)."""
    lines = []
    res = check(root, reg)
    bad = res["problems"] + [f"{e}: entry sha256 differs from the preregistered text" for e in res["entry_hash_mismatch"]]
    lines.append(line("pre", "entry_hashes", not bad, "; ".join(bad) or f"{res['entries']} entries match",
                      {"problems": len(res["problems"]), "stale": res["entry_hash_mismatch"]}))
    fm_path = root / FIXTURE_MANIFEST
    fm = read_json(fm_path)
    obs = {"sha256": sha256_lf(fm_path) if fm_path.is_file() else None, "set_sha256": (fm or {}).get("set_sha256")}
    record = read_json(root / EVIDENCE_BUILD) if a.bin_root else None
    old = previous(run, "fixture_manifest")
    why = ("manifest missing or not JSON" if not isinstance(fm, dict) else
           f"set {obs['set_sha256']} != evidence build {record.get('fixture_set_sha256')}"
           if isinstance(record, dict) and record.get("fixture_set_sha256") != obs["set_sha256"] else
           f"manifest sha256 differs from the one this run recorded ({old.get('sha256')})"
           if isinstance(old, dict) and old.get("sha256") != obs["sha256"] else "")
    lines.append(line("pre", "fixture_manifest", not why, why or "manifest present and unchanged", obs))
    folder = Path(a.bin_root).resolve() / "release" if a.bin_root else Path(a.dev_bin).resolve()
    if a.bin_root:
        ok, why, prov = RX.check_evidence_build(record, Path(a.bin_root).resolve(), ["release"])
        fields = {n: c.get("version_json") for n, c in ((prov.get("release") or {}).get("clis") or {}).items()}
    else:
        fields, why = {}, ""
        for name in RX.STUDIO_CLIS:
            if RX.exe(folder, name).is_file():
                doc, detail = RX.version_json(RX.exe(folder, name), RX.qt_path_env(folder))
                missing = [k for k, _ in RX.VERSION_FIELDS if k not in (doc or {})]
                fields[name] = doc
                if doc is None or missing:
                    why = why or f"wrong_build: {name} --version --json {detail if doc is None else 'lacks ' + ', '.join(missing)}"
        old = previous(run, "evidence_build") if (read_json(run / "selfcheck.json") or {}).get("mode") == "dev" else None
        if not why and isinstance(old, dict) and old != fields:  # compared with an earlier development check only
            why = "wrong_build: --version --json fields differ from the ones this run recorded"
        ok = not why and bool(fields)
        why = why or ("" if fields else "wrong_build: no studio CLI in the binary folder")
    lines.append(line("pre", "evidence_build", ok, why if not ok else "version fields match (binary sha256 informational)",
                      fields))
    cmd = json.loads(a.test_probe_cmd) if a.test_probe_cmd else \
        [str(RX.exe(folder, "midigenesis_studio_core")), "--version", "--json"]
    try:
        code, _, poll = RX.poll_process(cmd, None, 120, RX.qt_path_env(folder))
    except OSError as e:
        code, poll = None, {"error": str(e), "endpoints": []}
    atomic_write(run / "selfcheck-probe.json", dumps(dict(poll, command=[Path(cmd[0]).name, *cmd[1:]][:1])).encode())
    hits = [e for e in poll.get("endpoints", []) if violates(e)]
    why = (f"poller error: {poll['error']}" if poll.get("error") else
           "non-loopback endpoint(s): " + ", ".join(f"{e.get('local')}->{e.get('remote', '')}" for e in hits) if hits
           else "")
    lines.append(line("pre", "outbound_probe", not why, why or "no non-loopback endpoint during the probe run",
                      {"violations": len(hits)}))
    return lines


def postflight(root: Path, run: Path, entries=None) -> list:
    """results_complete, attempt_logs, deviations_listed, outputs_declared (spec Definitions)."""
    if entries is None:
        entries = (read_json(run / "summary.json") or {}).get("entries")
    incomplete, logs, devs, folders = [], [], [], set()
    if not isinstance(entries, list):
        incomplete.append("no summary.json")
        entries = []  # a killed run: the planned entries' folders stay declared outputs
        folders = {f"E-{e['id'][1:].zfill(2)}" for e in (read_json(run / "plan.json") or {}).get("entries", [])
                   if isinstance(e, dict) and str(e.get("id", "")).startswith("E")}
    for s in entries:
        eid, st = s.get("id"), s.get("status")
        if st in ("ran", "failed"):
            folders.add(s.get("folder") or f"E-{eid[1:].zfill(2)}")
            res = read_json(run / (s.get("folder") or f"E-{eid[1:].zfill(2)}") / "result.json")
        elif st == "reused":
            res = read_json(root / RESULTS / f"E-{eid[1:].zfill(2)}" / "result.json")
        else:
            if not s.get("reason"):
                incomplete.append(f"{eid}: status {st} without a reason")
            continue
        prim = (res or {}).get("primary") if isinstance(res, dict) else None
        if not isinstance(res, dict):
            incomplete.append(f"{eid}: no result.json")
        elif not res.get("outcome"):
            incomplete.append(f"{eid}: result without outcome")
        elif res["outcome"] in ("not_run", "not_estimable"):
            if not res.get("reason"):
                incomplete.append(f"{eid}: {res['outcome']} without a reason")
        elif not isinstance(prim, dict) or "interval" not in prim:
            incomplete.append(f"{eid}: result without interval")
        elif prim.get("mde") is None:
            incomplete.append(f"{eid}: result without MDE")
        if st not in ("ran", "failed"):
            continue
        folder = run / (s.get("folder") or f"E-{eid[1:].zfill(2)}")
        try:
            recs = [json.loads(ln) for ln in (folder / "attempts.jsonl").read_text(encoding="utf-8").splitlines()
                    if ln.strip()]
            if [r.get("seq") for r in recs] != list(range(1, len(recs) + 1)):
                logs.append(f"{eid}: attempt log sequence is not 1..{len(recs)}")
            n = sum(1 for r in recs if r.get("kind") == "exclusion")
            if isinstance(res, dict) and n != res.get("exclusions", 0):
                logs.append(f"{eid}: {n} exclusion record(s), result counts {res.get('exclusions', 0)}")
        except (OSError, ValueError):
            logs.append(f"{eid}: attempt log missing or not JSON lines")
        if not (folder / "deviations.md").is_file():
            devs.append(f"{eid}: deviations.md missing")
    resume = read_json(run / "resume.json")
    if isinstance(resume, dict) and resume.get("torn") and not resume.get("deviations"):
        devs.append("resume.json: torn journal record not listed as a deviation")
    stray = utf8_sorted(p.name + ("/" if p.is_dir() else "") for p in run.iterdir()
                        if not ((p.is_file() and p.name in PIPELINE_FILES) or (p.is_dir() and p.name in folders)))
    return [line("post", "results_complete", not incomplete, "; ".join(incomplete) or f"{len(entries)} entries complete"),
            line("post", "attempt_logs", not logs, "; ".join(logs) or "attempt logs complete, exclusions counted"),
            line("post", "deviations_listed", not devs, "; ".join(devs) or "deviations listed"),
            line("post", "outputs_declared", not stray, ("not declared: " + ", ".join(stray)) if stray
                 else "no file outside the declared outputs")]


def selfcheck_doc(lines, phase, mode) -> dict:
    return {"schema": SELFCHECK_SCHEMA, "phase": phase, "mode": mode, "checks": lines,
            "outcome": "selfcheck_failed" if any(c["status"] == "fail" for c in lines) else "pass"}


# ------------------------------------------------------------------------------------------------------ journal (MG-789)
RESUME_SCHEMA = "midigenesis.r6.resume.v1"


def checksum(rec) -> str:
    return sha256(canon_json({k: v for k, v in rec.items() if k != "checksum"}))


class Journal:
    """journal.jsonl: one checksummed record per stage start and completion; on resume, the verified reuse prefix."""

    def __init__(self, out: Path, resume: bool, verify_outputs=True):
        self.out, self.path, self.seq = out, out / "journal.jsonl", 0
        self.done, self.prefix, self.stale = {}, resume, None
        self.rec = {"schema": RESUME_SCHEMA, "records": 0, "torn": None, "reused": [], "rerun": [], "first_rerun": None,
                    "removed": [], "verify": verify_outputs, "deviations": []}
        if resume:
            self.read()

    def read(self):
        try:
            data = self.path.read_bytes()
        except OSError:
            raise Fail(EXIT_IO, f"{self.out.name} has no journal.jsonl")
        lines = data.split(b"\n")
        body, tail = lines[:-1], lines[-1]
        good = []
        for i, raw in enumerate(body):
            try:
                rec = json.loads(raw)
                ok = isinstance(rec, dict) and rec.get("checksum") == checksum(rec)
            except ValueError:
                ok = False
            if ok:
                good.append(raw)
                self.take(rec)
            elif i == len(body) - 1 and not tail:
                self.rec["torn"] = {"line": i + 1, "reason": "checksum or JSON"}
            else:
                self.stale = f"journal record {i + 1} is damaged (not the last record)"
                return
        if tail:
            self.rec["torn"] = {"line": len(body) + 1, "reason": "no line end"}
        if self.rec["torn"]:
            self.rec["deviations"].append(f"torn last journal record ignored (line {self.rec['torn']['line']}, "
                                          f"{self.rec['torn']['reason']}); its stage re-runs")
            atomic_write(self.path, b"".join(r + b"\n" for r in good))
        self.rec["records"] = len(good)

    def take(self, rec):
        self.seq = max(self.seq, rec.get("seq", 0))
        self.done[rec["stage"]] = rec if rec.get("event") == "done" else None

    def append(self, event, stage, inputs, outputs=None, status=None):
        point(f"{event}:{stage}")
        self.seq += 1
        rec = {"seq": self.seq, "event": event, "stage": stage, "inputs_sha256": inputs}
        if event == "done":
            rec.update(outputs=dict(sorted((outputs or {}).items())), status=status or {})
        rec["checksum"] = checksum(rec)
        with open(self.path, "ab") as f:
            f.write(canon_json(rec) + b"\n")
            f.flush()
            os.fsync(f.fileno())
        self.take(rec)

    def reuse(self, stage, inputs, folder=None):
        """The verified completion record of a stage in the reuse prefix, or None (the prefix ends here)."""
        if not self.prefix:
            return None
        r, why = self.done.get(stage), None
        if r is None:
            why = "no completion record"
        elif r["inputs_sha256"] != inputs:
            why = "inputs differ"
        elif self.rec["verify"]:
            for rel, h in r["outputs"].items():
                f = self.out / rel
                if not f.is_file():
                    why = f"output missing: {rel}"
                    break
                if sha256(f.read_bytes()) != h:
                    why = f"output sha256 differs: {rel}"
                    break
            if why is None and folder is not None and folder.is_dir():
                extra = [p.relative_to(self.out).as_posix() for p in folder.rglob("*") if p.is_file()
                         and p.relative_to(self.out).as_posix() not in r["outputs"]]
                why = f"unlisted file: {utf8_sorted(extra)[0]}" if extra else None
        if why:
            self.prefix = False
            self.rec["first_rerun"] = {"stage": stage, "reason": why}
            return None
        self.rec["reused"].append(stage)
        return r

    def rerun(self, stage):
        if self.rec["first_rerun"] is not None:
            self.rec["rerun"].append(stage)


def stage_inputs(stage, base, upstream) -> str:
    return sha256(canon_json({"stage": stage, "base": base, "upstream": upstream}))


def outputs_of(out: Path, paths) -> dict:
    return {p.relative_to(out).as_posix(): sha256(p.read_bytes()) for p in paths if p.is_file()}


# ------------------------------------------------------------------------------------------------------ run-all
def run_all(root: Path, reg: dict, a) -> dict:
    p = plan(root, reg, a.only, a.rerun_all)
    if a.resume:
        out = Path(a.resume).resolve()
        if not (out / "journal.jsonl").is_file():  # plan.json may be missing: the plan stage then re-runs
            raise Fail(EXIT_IO, f"{out.name} has no journal.jsonl")
    else:
        head = (git(root, "rev-parse", "--short=10", "HEAD") or "nogit").strip()
        if a.out:
            out = Path(a.out).resolve()
        else:
            base, n = root / PIPELINE_OUT, 1
            while (base / f"{head}-{n}").exists():
                n += 1
            out = base / f"{head}-{n}"
        if out.exists() and any(out.iterdir()):
            raise Fail(EXIT_IO, f"output folder {out.name} exists and is not empty")
        out.mkdir(parents=True, exist_ok=True)
        (out / "journal.jsonl").touch()  # an empty journal: a run killed before its first record still resumes
    journal = Journal(out, bool(a.resume), not a.test_no_verify)
    if journal.stale:
        return {"schema": SUMMARY_SCHEMA, "run_id": out.name, "outcome": "stale_journal", "reason": journal.stale}
    log = open(out / "run.log", "a", encoding="utf-8")

    def note(msg):
        log.write(f"{datetime.datetime.now(datetime.timezone.utc).strftime('%Y-%m-%dT%H:%M:%SZ')} {msg}\n")
        log.flush()

    if a.resume:
        for t in sorted(out.rglob("*.tmp")):
            t.unlink()
            journal.rec["removed"].append(t.relative_to(out).as_posix())
        note(f"resume: {journal.rec['records']} journal records" +
             "".join(f"; {d}" for d in journal.rec["deviations"]))
    registry_sha = sha256_lf(Path(a.registry_path))  # LF-normalised: the same in every checkout (MG-795)
    plan_bytes = dumps(p).encode("utf-8")
    fm = root / FIXTURE_MANIFEST
    base = {"registry_sha256": registry_sha, "experiments_sha256": sha256_lf(root / freeze.EXPERIMENTS),
            "fixture_manifest_sha256": sha256_lf(fm) if fm.is_file() else None}
    inp = stage_inputs("plan", base, [])
    if journal.reuse("plan", inp) is None:
        journal.rerun("plan")
        journal.append("start", "plan", inp)
        atomic_write(out / "plan.json", plan_bytes)
        journal.append("done", "plan", inp, {"plan.json": sha256(plan_bytes)})
    base = {"registry_sha256": registry_sha, "plan_sha256": sha256(plan_bytes)}
    produced = {"plan": {"plan.json": sha256(plan_bytes)}}
    bins = ["--bin-root", str(Path(a.bin_root).resolve())] if a.bin_root else ["--dev-bin", str(Path(a.dev_bin).resolve())]
    pre = preflight(root, reg, a, out)
    # A changed entry text alone keeps MG-786's verdict (that entry entry_hash_mismatch, the others run); every other
    # failed preflight check stops the run before any entry.
    blocking = [c for c in pre if c["status"] == "fail" and
                not (c["check"] == "entry_hashes" and c["observed"]["problems"] == 0)]
    pre_ok = not blocking
    note("preflight " + ("pass" if pre_ok else "failed: " + ", ".join(c["check"] for c in pre if c["status"] == "fail")))
    status = {}
    rows = {r["id"]: r for r in p["entries"]}
    pending = [r["id"] for r in p["entries"]]
    while pending:
        # ready: every dependency has a final status; run at most --jobs independent entries per wave
        wave = [e for e in pending if all(d in status for d in rows[e]["depends_on"])][:a.jobs]
        for eid in wave:
            pending.remove(eid)
        todo = []
        for eid in wave:
            r = rows[eid]
            failed_deps = [d for d in r["depends_on"] if status[d]["status"] not in ("ran", "reused")]
            if not pre_ok:
                status[eid] = {"id": eid, "status": "not_run", "reason": "preflight failed (selfcheck.json)"}
            elif r["decision"] in ("entry_hash_mismatch", "not_run"):
                status[eid] = {"id": eid, "status": r["decision"], "reason": r["reason"]}
            elif failed_deps:
                status[eid] = {"id": eid, "status": "blocked_by", "blocked_by": failed_deps,
                               "reason": "depends on " + ", ".join(failed_deps)}
            elif r["decision"] == "reuse":
                status[eid] = {"id": eid, "status": "reused", "reason": r["reason"], "reuse": r["reuse"]}
            else:
                todo.append(eid)
        launch = []
        for eid in todo:
            folder = out / f"E-{eid[1:].zfill(2)}"
            inp = stage_inputs(eid, base, [produced["plan"]] + [produced.get(d, {}) for d in rows[eid]["depends_on"]])
            rec = journal.reuse(eid, inp, folder)
            if rec is not None:
                status[eid], produced[eid] = rec["status"], rec["outputs"]
                note(f"{eid} reused from the journal")
                continue
            journal.rerun(eid)
            if folder.exists():
                shutil.rmtree(folder)
                journal.rec["removed"].append(folder.name + "/")
            journal.append("start", eid, inp)
            note(f"start {eid}")
            launch.append((eid, inp))
        with concurrent.futures.ThreadPoolExecutor(max_workers=max(1, len(launch))) as ex:
            futs = {eid: ex.submit(run_entry, root, eid, out, bins, a.clock) for eid, _ in launch}
            for eid, inp in launch:
                code, res, man, folder = futs[eid].result()
                status[eid] = summarize_status(rows[eid], code, res, man, folder, root)
                if rows[eid].get("reuse", {}).get("field"):
                    status[eid]["rerun_because"] = rows[eid]["reuse"]["reason"]
                produced[eid] = outputs_of(out, folder.rglob("*"))
                journal.append("done", eid, inp, produced[eid], status[eid])
                note(f"end {eid} exit {code} status {status[eid]['status']}")
        for eid in wave:
            if eid not in todo:
                note(f"{eid} {status[eid]['status']}")
    entries = [status[e] for e in p["order"]]

    def failure(eid):  # failed, or blocked by a failure (a cost-class not_run is a decision, not a failure)
        s = status[eid]
        return s["status"] == "failed" or (s["status"] == "blocked_by" and any(failure(d) for d in s["blocked_by"]))

    upstream = [produced[k] for k in ["plan"] + p["order"] if k in produced]
    inp = stage_inputs("summary", base, upstream)
    rec = journal.reuse("summary", inp)
    if rec is not None:
        summary = read_json(out / "summary.json")
    else:
        journal.rerun("summary")
        journal.append("start", "summary", inp)
        post = postflight(root, out, entries)
        checks = selfcheck_doc(pre + post, "all", "registered" if a.bin_root else "dev")
        failed = blocking + [c for c in post if c["status"] == "fail"]
        outcome = ("selfcheck_failed" if failed else
                   "entry_hash_mismatch" if any(s["status"] == "entry_hash_mismatch" for s in entries) else
                   "run_failed" if any(failure(s["id"]) for s in entries) else "complete")
        rel = out.relative_to(root.resolve()).as_posix() if out.is_relative_to(root.resolve()) else out.name
        summary = {"schema": SUMMARY_SCHEMA, "run_id": out.name, "out": rel, "outcome": outcome,
                   "mode": "registered" if a.bin_root else "dev", "only": a.only, "rerun_all": a.rerun_all,
                   "registry_sha256": registry_sha, "plan_sha256": sha256(plan_bytes),
                   "selfcheck": checks["outcome"],
                   "counts": {k: sum(1 for s in entries if s["status"] == k) for k in
                              ("ran", "reused", "not_run", "failed", "blocked_by", "entry_hash_mismatch")},
                   "entries": entries}
        atomic_write(out / "selfcheck.json", dumps(checks).encode("utf-8"))
        atomic_write(out / "summary.json", dumps(summary).encode("utf-8"))
        journal.append("done", "summary", inp, outputs_of(out, [out / "summary.json", out / "selfcheck.json"]))
    produced["summary"] = outputs_of(out, [out / "summary.json", out / "selfcheck.json"])
    note(f"outcome {summary['outcome']}")
    log.close()
    if a.resume:
        atomic_write(out / "resume.json", dumps(journal.rec).encode("utf-8"))
    inp = stage_inputs("bundle", base, upstream + [produced["summary"]])
    if journal.reuse("bundle", inp) is None:
        journal.rerun("bundle")
        journal.append("start", "bundle", inp)
        bundle(out)
        journal.append("done", "bundle", inp, outputs_of(out, [out / "bundle.zip", out / "bundle-manifest.json"]))
    if a.resume:  # the final resume record (a re-built bundle holds the one written before it)
        atomic_write(out / "resume.json", dumps(journal.rec).encode("utf-8"))
    return summary


def wording(root: Path, paths) -> int:
    """MG-708: the wording guard over the named result.md files (default: every result.md under the results folder).
    Exit 0 clean, 5 on any violation, 3 when a named file cannot be read."""
    files = [Path(x) for x in paths] or sorted((root / RESULTS).rglob("result.md"))
    found, unreadable = [], []
    for f in files:
        try:
            text = f.read_bytes().decode("utf-8")
        except (OSError, UnicodeDecodeError) as e:
            unreadable.append(f"{f}: {getattr(e, 'strerror', None) or e}")
            continue
        found += [dict(v, file=str(f)) for v in wording_problems(text)]
    for v in found:
        print(f"{v['file']}:{v['line']}: {v['rule']} ({v['text']})")
    for u in unreadable:
        print(f"error: cannot read {u}", file=sys.stderr)
    print(json.dumps({"schema": "midigenesis.r6.wording_guard.v1", "files": len(files), "violations": len(found),
                      "unreadable": len(unreadable)}))
    return EXIT_IO if unreadable else (EXIT_VALIDATION if found else EXIT_OK)


# ------------------------------------------------------------------------------------------------------ main


# ---- results registry for the paper (MG-679, R6-058) ----
#
# Lists every preregistered entry with its evidence weight, claim family, status and, once it has run, the values of its
# result files (results/E-NN/result.json and manifest.json, written by run_experiment.py). Null, contrary and
# not-estimable results are listed like supporting ones: nothing is selected. Values are copied, never recomputed; only
# raw p is listed (Holm runs once, in R6-090). registry.md (the paper table) is rendered from the registry only.

RESULTS_SCHEMA = "mg.r6.results_registry/1"
STATUS = {None: "not_run", "not_run": "not_run", "not_estimable": "not_estimable",
          "support": "run", "null": "run", "contrary": "run"}


def sha256_file(path: Path):
    return hashlib.sha256(path.read_bytes()).hexdigest() if path.is_file() else None


def title_of(entry) -> str:
    for line in entry.text.split("\n")[1:]:
        if line.startswith("**") and line.endswith("**"):
            return line.strip("*")
    return ""


def results_build(root: Path) -> dict:
    """The registry: one row per entry in entry order, and the problems found in the result files."""
    entries, _ = freeze.load(root)
    results = root / RESULTS
    rows, problems = [], []
    for eid, e in entries.items():
        folder = results / f"E-{e.number}"
        res = read_json(folder / "result.json") if folder.is_dir() else None
        man = read_json(folder / "manifest.json") if folder.is_dir() else None
        if folder.is_dir():
            if res is None:
                problems.append(f"{eid}: result folder without a readable result.json")
            elif man is None:
                problems.append(f"{eid}: result.json without its manifest.json")
        res = res or {}
        outcome = res.get("outcome")
        if res:
            if res.get("entry") != eid or res.get("entry_sha256") != e.sha256:
                problems.append(f"{eid}: result.json names entry {res.get('entry')} with hash {res.get('entry_sha256')}, "
                                f"not the frozen entry")
            if res.get("weight") != e.weight or res.get("family") != e.family:
                problems.append(f"{eid}: result.json weight/family {res.get('weight')}/{res.get('family')} differ from "
                                f"the entry ({e.weight}/{e.family})")
            if outcome not in STATUS:
                problems.append(f"{eid}: unknown outcome {outcome!r}")
            if man is not None and man.get("outcome") != outcome:
                problems.append(f"{eid}: manifest outcome {man.get('outcome')} differs from result outcome {outcome}")
        primary = res.get("primary") or {}
        rows.append({
            "id": eid, "title": title_of(e), "weight": e.weight, "family": e.family,
            "claims": freeze._list(e.fields.get("Claims and reasons")), "moves": e.moves,
            "status": STATUS.get(outcome, "not_run"), "outcome": outcome,
            "estimate": primary.get("estimate"), "interval": primary.get("interval"),
            "p_raw": primary.get("p_raw"), "mde": primary.get("mde"), "reason": res.get("reason"),
            "of_record": res.get("of_record"),
            "result_sha256": sha256_file(folder / "result.json"), "manifest_sha256": sha256_file(folder / "manifest.json"),
        })
    known = {f"E-{e.number}" for e in entries.values()}
    if results.is_dir():
        for p in sorted(results.iterdir()):
            if p.is_dir() and p.name.startswith("E-") and p.name not in known:
                problems.append(f"{p.name}: result folder for an entry that is not in the experiments file")
    return {"schema": RESULTS_SCHEMA, "experiments": freeze.EXPERIMENTS, "entries": rows, "problems": problems}


def _cell(v) -> str:
    if v is None:
        return "-"
    if isinstance(v, list):
        return ", ".join(_cell(x) for x in v) if v else "-"
    return str(v).replace("|", "\\|")


def results_md(reg: dict) -> str:
    """The paper table: every entry, in entry order, values as recorded."""
    cols = ["id", "title", "weight", "family", "claims", "status", "outcome", "estimate", "interval", "p_raw", "mde", "reason"]
    lines = ["# Round 6 results registry", "",
             f"Rendered by `python -I scripts/experiments/evidence.py results write` from the result files only "
             f"({len(reg['entries'])} entries of {reg['experiments']}; raw p only, Holm runs in R6-090). Do not edit.",
             "", "| " + " | ".join(cols) + " |", "|" + "---|" * len(cols)]
    lines += ["| " + " | ".join(_cell(r[c]) for c in cols) + " |" for r in reg["entries"]]
    if reg["problems"]:
        lines += ["", "## Problems", ""] + [f"- {p}" for p in reg["problems"]]
    return "\n".join(lines) + "\n"


def results_dump(reg: dict) -> str:
    return json.dumps(reg, indent=2, sort_keys=True, ensure_ascii=False) + "\n"


def results_write(root: Path) -> int:
    reg = results_build(root)
    out = root / RESULTS
    out.mkdir(parents=True, exist_ok=True)
    (out / "registry.json").write_bytes(results_dump(reg).encode("utf-8"))
    (out / "registry.md").write_bytes(results_md(reg).encode("utf-8"))
    for p in reg["problems"]:
        print(f"problem: {p}")
    return 1 if reg["problems"] else 0


def results_check(root: Path) -> list:
    """Failures: problems in the files, entries missing from or changed in the committed registry, stale files."""
    fresh = results_build(root)
    out = root / RESULTS
    fails = list(fresh["problems"])
    entries, _ = freeze.load(root)
    if len(fresh["entries"]) != len(entries):
        fails.append(f"registry lists {len(fresh['entries'])} entries, the experiments file has {len(entries)}")
    committed = read_json(out / "registry.json")
    if committed is None:
        return fails + [f"{RESULTS}/registry.json is missing; run evidence.py results write"]
    have = {r.get("id"): r for r in committed.get("entries", [])}
    for r in fresh["entries"]:
        c = have.get(r["id"])
        if c is None:
            fails.append(f"{r['id']}: missing from the committed registry (status {r['status']}, outcome {r['outcome']})")
        elif c.get("outcome") != r["outcome"]:
            fails.append(f"{r['id']}: committed outcome {c.get('outcome')} differs from the result file ({r['outcome']})")
    if not fails:
        if (out / "registry.json").read_bytes() != results_dump(fresh).encode("utf-8"):
            fails.append(f"{RESULTS}/registry.json differs from a fresh build; run evidence.py results write")
        md = out / "registry.md"
        if not md.is_file() or md.read_bytes() != results_md(fresh).encode("utf-8"):
            fails.append(f"{RESULTS}/registry.md differs from a fresh build; run evidence.py results write")
    return fails


# ---- self-test on a synthetic root ----

def _entry(n: int, weight: str, family: str) -> str:
    return "\n".join([f"## E{n:02d}", "", f"**Synthetic entry {n}**", "",
                      f"- **Claims and reasons**: C20-R{n}", f"- **Evidence weight**: {weight}",
                      f"- **Claim family (Holm)**: {family}", f"- **Claim reasons it may move**: C20-R{n}"])


def _result(root: Path, entry, outcome: str, **extra):
    folder = root / RESULTS / f"E-{entry.number}"
    folder.mkdir(parents=True, exist_ok=True)
    res = {"entry": entry.id, "entry_sha256": entry.sha256, "weight": entry.weight, "family": entry.family,
           "outcome": outcome, **extra}
    (folder / "result.json").write_text(json.dumps(res), encoding="utf-8")
    (folder / "manifest.json").write_text(json.dumps({"outcome": outcome}), encoding="utf-8")
    return folder


def results_self_test() -> list:
    fails = []

    def expect(cond, what):
        if not cond:
            fails.append(what)

    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        exp = root / freeze.EXPERIMENTS
        exp.parent.mkdir(parents=True)
        specs = [(1, "contrast", "F1"), (2, "contrast", "F1"), (3, "contrast", "F2"), (4, "census", "none"),
                 (5, "check", "none"), (6, "by_construction", "none")]
        exp.write_text("# Experiments\n\n" + "\n\n".join(_entry(*s) for s in specs) + "\n", encoding="utf-8")
        entries, _ = freeze.load(root)
        e = list(entries.values())
        primary = {"estimate": 0.25, "interval": [0.1, 0.4], "p_raw": 0.012, "mde": 0.2}
        _result(root, e[0], "support", primary=primary)
        _result(root, e[1], "null", primary=dict(primary, estimate=0.01, p_raw=0.61))
        _result(root, e[2], "contrary", primary=dict(primary, estimate=-0.3, p_raw=0.004))
        _result(root, e[3], "not_estimable", reason="no paired units", coverage=[{"arm": "a", "n": 0}])
        _result(root, e[4], "not_run", reason="freeze_mismatch")
        # e[5]: no result folder
        reg = results_build(root)
        rows = {r["id"]: r for r in reg["entries"]}
        expect(reg["problems"] == [], f"clean synthetic set has problems: {reg['problems']}")
        expect([r["id"] for r in reg["entries"]] == [x.id for x in e], "every entry once, in entry order")
        expect([rows[x.id]["status"] for x in e] == ["run", "run", "run", "not_estimable", "not_run", "not_run"],
               "status per outcome")
        expect([rows[x.id]["outcome"] for x in e] == ["support", "null", "contrary", "not_estimable", "not_run", None],
               "outcome per result file")
        expect(rows["E01"]["estimate"] == 0.25 and rows["E01"]["interval"] == [0.1, 0.4] and rows["E01"]["p_raw"] == 0.012
               and rows["E01"]["mde"] == 0.2, "primary values copied")
        expect(rows["E03"]["estimate"] == -0.3, "contrary listed with its estimate")
        expect(rows["E04"]["estimate"] is None and rows["E04"]["reason"] == "no paired units", "not estimable: reason, no effect")
        expect(rows["E01"]["result_sha256"] == sha256_file(root / RESULTS / "E-01" / "result.json"), "result hash")
        expect(rows["E06"]["result_sha256"] is None and rows["E06"]["weight"] == "by_construction", "no folder: not run")
        expect(rows["E01"]["family"] == "F1" and rows["E04"]["family"] is None, "families")
        md = results_md(reg)
        expect(all(f"| {x.id} |" in md for x in e) and "contrary" in md and "null" in md, "table lists every entry")
        expect(results_write(root) == 0 and results_check(root) == [], "written registry checks clean")
        reg_path = root / RESULTS / "registry.json"
        good = reg_path.read_bytes()

        def planted(mutate, needle, what):
            doc = json.loads(good)
            mutate(doc)
            reg_path.write_text(json.dumps(doc), encoding="utf-8")
            out = results_check(root)
            expect(any(needle in f for f in out), f"{what}: check output {out}")
            reg_path.write_bytes(good)

        planted(lambda d: d["entries"].pop(0), "E01: missing from the committed registry", "removed row")
        planted(lambda d: d["entries"][1].update(outcome="support"), "E02: committed outcome support differs", "changed outcome")
        # A result changes after the registry was written: stale.
        _result(root, e[1], "support", primary=primary)
        expect(any("E02: committed outcome null differs" in f for f in results_check(root)), "result changed after write")
        _result(root, e[1], "null", primary=dict(primary, estimate=0.01, p_raw=0.61))
        expect(results_check(root) == [], "restored set checks clean")
        # Problems in the result files.
        folder = _result(root, e[0], "support", primary=primary)
        res = json.loads((folder / "result.json").read_text(encoding="utf-8"))
        (folder / "result.json").write_text(json.dumps(dict(res, entry_sha256="0" * 64)), encoding="utf-8")
        expect(any("E01: result.json names entry" in p for p in results_build(root)["problems"]), "wrong entry hash")
        (folder / "result.json").write_text(json.dumps(dict(res, weight="census")), encoding="utf-8")
        expect(any("E01: result.json weight/family" in p for p in results_build(root)["problems"]), "wrong weight")
        (folder / "result.json").write_text(json.dumps(res), encoding="utf-8")
        (folder / "manifest.json").write_text(json.dumps({"outcome": "null"}), encoding="utf-8")
        expect(any("E01: manifest outcome null differs" in p for p in results_build(root)["problems"]), "manifest outcome")
        (folder / "manifest.json").unlink()
        expect(any("E01: result.json without its manifest.json" in p for p in results_build(root)["problems"]), "missing manifest")
        _result(root, e[0], "support", primary=primary)
        (root / RESULTS / "E-99").mkdir()
        expect(any("E-99: result folder for an entry" in p for p in results_check(root)), "unknown entry folder")
    return fails


def results_main(args) -> int:
    """`evidence.py results write|check|self-test|test` (MG-679): the results registry for the paper."""
    root = Path(__file__).resolve().parents[2]
    cmd = args[0] if args else ""
    if cmd == "write":
        return results_write(root)
    if cmd in ("check", "self-test", "test"):
        fails = []
        if cmd in ("self-test", "test"):
            fails += [f"self-test: {f}" for f in results_self_test()]
        if cmd in ("check", "test"):
            fails += results_check(root)
        for f in fails:
            print(f"FAIL {f}")
        if fails:
            return 1
        print({"check": "evidence check: OK", "self-test": "evidence self-test: OK",
               "test": "r6_results_registry: OK"}[cmd])
        return 0
    print(__doc__)
    return 2


# ------------------------------------------------------------------------------------------------------ clean room (MG-795)
CLEANROOM_SCHEMA = "midigenesis.r6.cleanroom_report.v1"
CLEANROOM_DIR = "out/cleanroom"
DEFAULT_CLIS = ("midigenesis", "midigenesis_studio_core")


def bundle_entries(path: Path):
    """MG-791 verify of one bundle, then its entries (name -> bytes) and manifest."""
    v = verify(path)
    with zipfile.ZipFile(path) as z:
        entries = {n: z.read(n) for n in z.namelist() if n != "bundle-manifest.json"}
        man = json.loads(z.read("bundle-manifest.json"))
    return v, entries, man


def field_diff(a, b, at=""):
    """Dotted names of the leaves that differ between two JSON values (lists indexed [i])."""
    if isinstance(a, dict) and isinstance(b, dict):
        out = []
        for k in sorted(set(a) | set(b)):
            name = f"{at}.{k}" if at else str(k)
            out += [name] if (k in a) != (k in b) else field_diff(a[k], b[k], name)
        return out
    if isinstance(a, list) and isinstance(b, list) and len(a) == len(b):
        return [d for i, (x, y) in enumerate(zip(a, b)) for d in field_diff(x, y, f"{at}[{i}]")]
    return [] if a == b else [at or "."]


def env_fields(name: str, a: bytes, b: bytes) -> list:
    """The differing fields of one environment file: JSON leaves, JSON-lines `[line].leaf`, else `bytes`."""
    try:
        if name.endswith(".json"):
            return field_diff(json.loads(a), json.loads(b)) or ["bytes"]
        if name.endswith(".jsonl"):
            la, lb = [json.loads(x) for x in a.splitlines() if x.strip()], [json.loads(x) for x in b.splitlines() if x.strip()]
            return field_diff(la, lb) or ["bytes"]
    except ValueError:
        pass
    return ["bytes"]


def first_offset(a: bytes, b: bytes) -> int:
    n = min(len(a), len(b))
    return next((i for i in range(n) if a[i] != b[i]), n)


def compare_bundles(ref: Path, cand: Path) -> dict:
    """The comparison part of the clean-room report: verdict, roots, content and environment differences."""
    (rv, re_, rm), (cv, ce, cm) = bundle_entries(ref), bundle_entries(cand)
    doc = {"reference": {"bundle": ref.name, "content_root": rm.get("content_root")},
           "candidate": {"bundle": cand.name, "content_root": cm.get("content_root")},
           "content_differences": [], "environment_differences": [], "invalid": []}
    for side, v in (("reference", rv), ("candidate", cv)):
        if v["outcome"] != "verified":
            doc["invalid"].append({"bundle": side, "mismatches": v["mismatches"]})
    if doc["invalid"]:
        doc["outcome"] = "invalid_bundle"
        return doc
    for name in utf8_sorted(set(re_) | set(ce)):
        a, b = re_.get(name), ce.get(name)
        if a == b:
            continue
        rel = name.split("/", 1)[1]
        if name.startswith("content/"):
            if a is None or b is None:
                kind = "missing_in_reference" if a is None else "missing_in_candidate"
                doc["content_differences"].append({"path": rel, "kind": kind})
            else:
                doc["content_differences"].append({"path": rel, "kind": "bytes", "offset": first_offset(a, b)})
        else:
            fields = ["missing"] if a is None or b is None else env_fields(name, a, b)
            doc["environment_differences"].append({"path": rel, "fields": fields})
    same = rm.get("content_root") == cm.get("content_root") and not doc["content_differences"]
    doc["outcome"] = "identical" if same else "content_differs"
    return doc


def rel_to(root: Path, p: str) -> str:
    try:
        return Path(p).resolve().relative_to(root).as_posix()
    except ValueError:
        return "<external>/" + Path(p).name


def checkout_state(root: Path) -> dict:
    """HEAD, branches, worktrees (relative to the root) and porcelain status of the main checkout."""
    wt = git(root, "worktree", "list", "--porcelain") or ""
    return {"head": (git(root, "rev-parse", "HEAD") or "").strip(),
            "branches": sorted((git(root, "branch", "--list", "--format=%(refname)") or "").split()),
            "worktrees": sorted(rel_to(root, ln[9:]) for ln in wt.splitlines() if ln.startswith("worktree ")),
            "status": (git(root, "status", "--porcelain") or "").splitlines()}


def step(steps, name, cmd, cwd=None, timeout=7200) -> bool:
    try:
        p = subprocess.run(cmd, cwd=cwd, capture_output=True, text=True, timeout=timeout)
        code = p.returncode
    except (OSError, subprocess.TimeoutExpired):
        code, p = -1, None
    steps.append({"name": name, "exit_code": code})
    return code == 0


def cleanroom_presets(rel: dict, presets: dict):
    """(configure preset, build preset) for the record's release configuration (chore C43). The record stores the
    CONFIGURE preset in `preset` (config_record: "windows-msvc") and the build preset in `named_as`
    ("windows-msvc-release"); a record holding a build-preset name in `preset` still resolves. (None, None) when no
    build preset of CMakePresets.json matches."""
    builds = {b.get("name"): b.get("configurePreset") for b in presets.get("buildPresets", [])}
    configures = {c.get("name") for c in presets.get("configurePresets", [])}
    preset, named = rel.get("preset") or "windows-msvc", rel.get("named_as") or "windows-msvc-release"
    if preset in builds:  # an older record that stored the build preset
        return builds[preset], preset
    if preset in configures and builds.get(named) == preset:
        return preset, named
    return None, None


def cleanroom_build(src: Path, root: Path, work: Path, steps) -> Path:
    """Configure and build the Release targets with the committed presets; returns the --bin-root folder or None."""
    record = read_json(root / EVIDENCE_BUILD) or {}
    rel = (record.get("configurations") or {}).get("release") or {}
    clis = rel.get("clis") or list(DEFAULT_CLIS)
    configure, build_preset = cleanroom_presets(rel, read_json(src / "CMakePresets.json") or {})
    if not configure or not step(steps, "configure", ["cmake", "--preset", configure], cwd=src):
        if not configure:
            steps.append({"name": "configure", "exit_code": EXIT_VALIDATION})
        return None
    build = f"start /belownormal /wait /b cmake --build --preset {build_preset} -j 8 --target {' '.join(clis)} " \
            "& call exit %^errorlevel%"
    if not step(steps, "build", ["cmd", "/c", build], cwd=src):
        return None
    exe = next((p for p in sorted((src / "build").rglob(f"{clis[0]}.exe")) if p.parent.name == "Release"), None)
    if exe is None:
        steps.append({"name": "build_output", "exit_code": EXIT_IO})
        return None
    shutil.copytree(exe.parent, work / "bin" / "release")
    return work / "bin"


def cleanroom(root: Path, a) -> dict:
    """Check the commit out into a fresh detached worktree, (build,) run the pipeline, bundle, compare, clean up."""
    ref = Path(a.reference).resolve()
    if not ref.is_file():
        raise Fail(EXIT_IO, f"reference bundle {ref.name} missing")
    sha = (git(root, "rev-parse", "--verify", "--quiet", f"{a.commit}^{{commit}}") or "").strip()
    rid = f"cleanroom-{datetime.datetime.now(datetime.timezone.utc).strftime('%Y%m%dT%H%M%SZ')}-{(sha or 'nocommit')[:10]}"
    base = root / CLEANROOM_DIR
    n, work = 1, base / rid
    while work.exists() or (base / f"{work.name}-report").exists():
        n += 1
        work = base / f"{rid}-{n}"
    src, steps = work / "src", []
    doc = {"mode": "dev" if a.dev_bin else "registered", "commit": sha or None,
           "worktree": work.relative_to(root).as_posix() + "/src", "steps": steps}
    before = checkout_state(root)
    try:
        work.mkdir(parents=True)
        ok = bool(sha) and step(steps, "worktree_add", ["git", "-C", str(root), "worktree", "add", "--detach",
                                                       str(src), sha], timeout=600)
        if not sha:
            steps.append({"name": "worktree_add", "exit_code": EXIT_USAGE})
        if ok:
            bins = (["--dev-bin", str(Path(a.dev_bin).resolve())] if a.dev_bin else None)
            if bins is None:
                bin_root = cleanroom_build(src, root, work, steps)
                bins = ["--bin-root", str(bin_root)] if bin_root else None
            run = work / "run"
            ok = bins is not None and step(steps, "run_all", [sys.executable, "-I", str(src / "scripts/experiments/evidence.py"),
                                                              "run-all", "--root", str(src), "--out", str(run), *bins],
                                           cwd=str(work))
            cand = run / "bundle.zip"
            if ok and not cand.is_file():
                steps.append({"name": "bundle", "exit_code": EXIT_IO})
                ok = False
            if ok:
                doc.update(compare_bundles(ref, cand))
                steps.append({"name": "compare", "exit_code": 0})
    finally:
        removed = step(steps, "worktree_remove", ["git", "-C", str(root), "worktree", "remove", "--force", str(src)],
                       timeout=600) if src.exists() else True
        git(root, "worktree", "prune")
        if src.exists():
            shutil.rmtree(src, ignore_errors=True)
            git(root, "worktree", "prune")
        doc["worktree_removed"] = removed and not src.exists()
        if work.is_dir() and not any(work.iterdir()):
            work.rmdir()  # nothing ran: leave only the report
        after = checkout_state(root)
        doc["main_checkout"] = {"before": before, "after": after, "unchanged": before == after}
    failed = next((s["name"] for s in steps if s["exit_code"] != 0), None)
    if "outcome" not in doc or failed:
        doc.setdefault("reference", {"bundle": ref.name, "content_root": None})
        doc["outcome"], doc["failed_step"] = "cleanroom_failed", failed
    doc["report_dir"] = (Path(a.report_dir).resolve() if a.report_dir else base / f"{work.name}-report")
    return doc


def cleanroom_md(doc) -> str:
    lines = [f"# Clean-room report ({doc['mode']})", "", f"- Outcome: **{doc['outcome']}**",
             f"- Commit: {doc.get('commit') or 'n/a'}",
             f"- Reference content root: {(doc.get('reference') or {}).get('content_root')}",
             f"- Candidate content root: {(doc.get('candidate') or {}).get('content_root')}"]
    if doc.get("failed_step"):
        lines.append(f"- Failed step: {doc['failed_step']}")
    if doc.get("main_checkout"):
        lines.append(f"- Main checkout unchanged: {doc['main_checkout']['unchanged']}; worktree removed: "
                     f"{doc.get('worktree_removed')}")
    lines += ["", "## Content differences", ""]
    lines += [f"- {d['path']}: {d['kind']}" + (f" at offset {d['offset']}" if "offset" in d else "")
              for d in doc.get("content_differences", [])] or ["- none"]
    lines += ["", "## Environment differences", ""]
    lines += [f"- {d['path']}: {', '.join(d['fields'])}" for d in doc.get("environment_differences", [])] or ["- none"]
    for inv in doc.get("invalid", []):
        lines.append(f"- invalid {inv['bundle']} bundle: " + ", ".join(f"{m['path']} ({m['reason']})"
                                                                         for m in inv["mismatches"]))
    return "\n".join(lines) + "\n"


def cleanroom_main(args) -> int:
    """`evidence.py cleanroom` (MG-795): compare two bundles, or rebuild a commit in a clean room and compare."""
    ap = argparse.ArgumentParser(prog="evidence.py cleanroom")
    for opt in ("--reference", "--candidate", "--commit", "--dev-bin", "--report-dir", "--root"):
        ap.add_argument(opt)
    try:
        a = ap.parse_args(args)
    except SystemExit as e:
        return EXIT_OK if e.code == 0 else EXIT_USAGE
    root = Path(a.root).resolve() if a.root else Path(__file__).resolve().parents[2]
    try:
        if not a.reference or bool(a.candidate) == bool(a.commit) or (a.dev_bin and not a.commit):
            raise Fail(EXIT_USAGE, "cleanroom needs --reference and exactly one of --candidate and --commit "
                                   "(--dev-bin only with --commit)")
        if a.candidate:
            for p in (a.reference, a.candidate):
                if not Path(p).is_file():
                    raise Fail(EXIT_IO, f"bundle {Path(p).name} missing")
            doc = dict(compare_bundles(Path(a.reference).resolve(), Path(a.candidate).resolve()), mode="compare",
                       commit=None, steps=[], worktree=None, worktree_removed=None, main_checkout=None)
            report = Path(a.report_dir).resolve() if a.report_dir else root / CLEANROOM_DIR / "compare-report"
        else:
            doc = cleanroom(root, a)
            report = doc.pop("report_dir")
        doc = dict({"schema": CLEANROOM_SCHEMA, "failed_step": None, "invalid": [], "candidate": None,
                    "content_differences": [], "environment_differences": []}, **doc)
        report.mkdir(parents=True, exist_ok=True)
        text = json.dumps(doc, sort_keys=True, indent=2, ensure_ascii=False) + "\n"
        atomic_write(report / "cleanroom-report.json", text.encode("utf-8"))
        atomic_write(report / "cleanroom-report.md", cleanroom_md(doc).encode("utf-8"))
        print(text, end="")
        return EXIT_OK
    except Fail as f:
        print(f"error: {f}", file=sys.stderr)
        return f.code


# ------------------------------------------------------------------------------------------------------ lineage (MG-796)
TABLE_LIST_SCHEMA = "midigenesis.r6.table_list.v1"
LINEAGE_SCHEMA = "midigenesis.r6.lineage.v1"
LINEAGE_CHECK_SCHEMA = "midigenesis.r6.lineage_check.v1"
PROV_PREFIX = {"r6": "urn:midigenesis:r6:", "prov": "http://www.w3.org/ns/prov#"}
PROV_SECTIONS = ("prefix", "entity", "activity", "agent", "used", "wasGeneratedBy", "wasDerivedFrom",
                 "wasAssociatedWith", "wasAttributedTo", "wasInformedBy", "bundle")
PROV_ENDPOINTS = {"used": ("prov:activity", "prov:entity"), "wasGeneratedBy": ("prov:entity", "prov:activity"),
                  "wasDerivedFrom": ("prov:generatedEntity", "prov:usedEntity")}


def open_bundle(path: Path) -> dict:
    """Every entry of a bundle zip (name -> bytes); exit 3 when it is missing or not a zip."""
    try:
        with zipfile.ZipFile(path) as z:
            return {n: z.read(n) for n in z.namelist()}
    except (OSError, zipfile.BadZipFile) as e:
        raise Fail(EXIT_IO, f"cannot read bundle {path.name}: {e}")


def bundle_json(entries: dict, rel: str, raw=False):
    """A JSON file of the bundle's content part (or its raw environment copy, falling back to content)."""
    data = entries.get("environment/raw/" + rel) if raw else None
    data = data if data is not None else entries.get("content/" + rel)
    return None if data is None else json.loads(data)


def run_facts(entries: dict, folder: str):
    """The chain facts of one entry folder of a bundle, or the missing bundle path."""
    for rel in (f"{folder}/result.json", f"{folder}/manifest.json"):
        if "content/" + rel not in entries:
            return None, rel
    man, raw = bundle_json(entries, f"{folder}/manifest.json"), bundle_json(entries, f"{folder}/manifest.json", raw=True)
    exes = {}
    for cfg, c in sorted(((raw or man).get("configurations") or {}).items()):
        for prog, info in sorted((c.get("clis") or {}).items()):
            exes[f"{cfg}/{prog}"] = {"binary_sha256_informational": info.get("binary_sha256_informational"),
                                     "r6:version_json": info.get("version_json") or {}}
    att = entries.get(f"environment/raw/{folder}/attempts.jsonl") or entries.get(f"content/{folder}/attempts.jsonl") or b""
    cmds = [[a.get("program"), *a.get("args", [])] for a in
            (json.loads(ln) for ln in att.decode("utf-8").splitlines() if ln.strip()) if a.get("kind") == "call"]
    return {"result_sha256": sha256(entries[f"content/{folder}/result.json"]),
            "manifest_sha256": sha256(entries[f"content/{folder}/manifest.json"]),
            "entry": man.get("entry") or folder.replace("E-", "E"), "entry_sha256": man.get("entry_sha256"),
            "fixture_manifest_sha256": man.get("fixture_manifest_sha256"),
            "fixture_set_sha256": man.get("fixture_set_sha256"), "seeds": man.get("seeds"), "exes": exes,
            "commands": cmds}, None


def lineage_record(item: dict, facts: dict) -> dict:
    """The PROV-JSON record of one table or number; `facts` maps each entry folder to run_facts()."""
    kind = item["kind"]
    tid, rid = f"r6:{kind}/{item['id']}", f"r6:render/{item['id']}"
    doc = {"prefix": dict(PROV_PREFIX), "entity": {}, "activity": {}, "used": {}, "wasGeneratedBy": {},
           "wasDerivedFrom": {}, "bundle": {"r6:record": {"id": item["id"], "kind": kind, "schema": LINEAGE_SCHEMA}}}
    n = {"g": 0, "u": 0, "d": 0}

    def rel(section, key, a, b):
        n[key] += 1
        names = {"g": ("prov:entity", "prov:activity"), "u": ("prov:activity", "prov:entity"),
                 "d": ("prov:generatedEntity", "prov:usedEntity")}[key]
        doc[section][f"_:{key}{n[key]}"] = {names[0]: a, names[1]: b}

    doc["entity"][tid] = {"prov:type": "r6:Table" if kind == "table" else "r6:Number"}
    if item.get("field"):
        doc["entity"][tid]["r6:field"] = item["field"]
    doc["activity"][rid] = {"prov:type": "r6:Render"}
    rel("wasGeneratedBy", "g", tid, rid)
    for path in item["results"]:
        folder = path.split("/")[0]
        x = facts[folder]
        res, man, run = f"r6:result/{folder}", f"r6:manifest/{folder}", f"r6:run/{folder}"
        ent, fix, seeds = f"r6:entry/{x['entry']}", f"r6:fixture/{folder}", f"r6:seeds/{folder}"
        doc["entity"][res] = {"prov:type": "r6:Result", "r6:path": path, "r6:sha256": x["result_sha256"]}
        doc["entity"][man] = {"prov:type": "r6:RunManifest", "r6:path": f"{folder}/manifest.json",
                              "r6:sha256": x["manifest_sha256"]}
        doc["entity"][ent] = {"prov:type": "r6:Entry", "r6:entry_sha256": x["entry_sha256"]}
        doc["entity"][fix] = {"prov:type": "r6:FixtureSet", "r6:manifest_sha256": x["fixture_manifest_sha256"],
                              "r6:set_sha256": x["fixture_set_sha256"]}
        doc["entity"][seeds] = {"prov:type": "r6:Seeds", "r6:values": x["seeds"]}
        doc["activity"][run] = {"prov:type": "r6:Run", "r6:commands": x["commands"]}
        rel("used", "u", rid, res)
        rel("wasDerivedFrom", "d", tid, res)
        rel("wasGeneratedBy", "g", res, run)
        rel("wasGeneratedBy", "g", man, run)
        rel("wasDerivedFrom", "d", res, ent)
        for e in (ent, fix, seeds):
            rel("used", "u", run, e)
        for key, attrs in x["exes"].items():
            exe = f"r6:exe/{key}"
            doc["entity"][exe] = dict(attrs, **{"prov:type": "r6:Executable"})
            rel("used", "u", run, exe)
    return doc


def record_name(rid: str) -> str:
    return rid.replace("/", "__") + ".prov.json"


def table_items(path: Path, entries: dict) -> list:
    """The tables and numbers of a table list, validated against the bundle (exit 5 on any defect)."""
    try:
        lst = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, ValueError) as e:
        raise Fail(EXIT_IO if isinstance(e, OSError) else EXIT_VALIDATION, f"table list {path.name}: {e}")
    if not isinstance(lst, dict) or lst.get("schema") != TABLE_LIST_SCHEMA:
        raise Fail(EXIT_VALIDATION, f"table list {path.name}: schema is not {TABLE_LIST_SCHEMA}")
    items = [{"kind": "table", "id": t.get("id"), "results": t.get("results") or []} for t in lst.get("tables", [])]
    items += [{"kind": "number", "id": x.get("id"), "results": [x.get("result")], "field": x.get("field")}
              for x in lst.get("numbers", [])]
    ids = [i["id"] for i in items]
    for i in items:
        if not isinstance(i["id"], str) or not i["id"] or ids.count(i["id"]) > 1 or not i["results"]:
            raise Fail(EXIT_VALIDATION, f"table list: id {i['id']!r} missing, repeated or without result files")
        for r in i["results"]:
            if not isinstance(r, str) or "content/" + r not in entries:
                raise Fail(EXIT_VALIDATION, f"{i['id']}: result file {r} not in the bundle")
        if i["kind"] == "number" and i["field"] not in (json.loads(entries["content/" + i["results"][0]]) or {}):
            raise Fail(EXIT_VALIDATION, f"{i['id']}: field {i['field']} not in {i['results'][0]}")
    return items


def lineage_write(bundle_zip: Path, tables: Path, out: Path) -> dict:
    entries = open_bundle(bundle_zip)
    items = table_items(tables, entries)
    facts = {}
    for i in items:
        for r in i["results"]:
            folder = r.split("/")[0]
            if folder not in facts:
                facts[folder], missing = run_facts(entries, folder)
                if missing:
                    raise Fail(EXIT_VALIDATION, f"{i['id']}: {missing} not in the bundle")
    docs = {record_name(i["id"]): lineage_record(i, facts) for i in items}
    out.mkdir(parents=True, exist_ok=True)
    for name, doc in sorted(docs.items()):
        atomic_write(out / name, (json.dumps(doc, indent=2, sort_keys=True, ensure_ascii=False) + "\n").encode("utf-8"))
    return {"schema": "midigenesis.r6.lineage_write.v1", "outcome": "written", "records": len(docs)}


def prov_structure(doc) -> list:
    bad = [f"unknown section {k}" for k in doc if k not in PROV_SECTIONS]
    ents, acts = doc.get("entity") or {}, doc.get("activity") or {}
    for rel, keys in PROV_ENDPOINTS.items():
        for rid, r in sorted((doc.get(rel) or {}).items()):
            for key in keys:
                ref = r.get(key) if isinstance(r, dict) else None
                if ref not in (acts if key == "prov:activity" else ents):
                    bad.append(f"{rel} {rid}: {key} {ref} not defined")
    return bad


def lineage_chain(doc):
    """Walk a record from its table: (ordered chain of ids, the first missing link or None)."""
    ents, acts = doc.get("entity") or {}, doc.get("activity") or {}
    gen = {g.get("prov:entity"): g.get("prov:activity") for g in (doc.get("wasGeneratedBy") or {}).values()}
    used = {}
    for u in (doc.get("used") or {}).values():
        used.setdefault(u.get("prov:activity"), []).append(u.get("prov:entity"))
    tables = [i for i, a in ents.items() if a.get("prov:type") in ("r6:Table", "r6:Number")]
    if len(tables) != 1:
        return [], "no single table or number entity"
    chain, tid = [tables[0]], tables[0]
    render = gen.get(tid)
    if render not in acts:
        return chain, "table not generated by a render activity"
    chain.append(render)
    results = sorted(e for e in used.get(render, []) if ents.get(e, {}).get("prov:type") == "r6:Result")
    if not results:
        return chain, "render used no result file"
    for res in results:
        chain.append(res)
        run = gen.get(res)
        if acts.get(run, {}).get("prov:type") != "r6:Run":
            return chain, f"{res} not generated by a run"
        chain.append(run)
        inputs = sorted(used.get(run, []))
        types = [ents.get(e, {}).get("prov:type") for e in inputs]
        for need in ("r6:Entry", "r6:FixtureSet", "r6:Executable", "r6:Seeds"):
            if need not in types:
                return chain, f"{run} used no {need[3:]}"
        if not acts[run].get("r6:commands"):
            return chain, f"{run} has no command lines"
        chain += inputs
        man = next((e for e, a in gen.items() if a == run and ents.get(e, {}).get("prov:type") == "r6:RunManifest"),
                   None)
        if man is None:
            return chain, f"{run} generated no run manifest"
        chain.append(man)
    return chain, None


def lineage_hashes(doc, entries: dict):
    """The first recorded value that differs from the bundle, or the first missing bundle path, or None."""
    ents, acts = doc.get("entity") or {}, doc.get("activity") or {}
    cache = {}
    for eid in sorted(ents):
        a = ents[eid]
        t, folder = a.get("prov:type"), eid.rsplit("/", 1)[-1]
        if t in ("r6:Result", "r6:RunManifest"):
            data = entries.get("content/" + str(a.get("r6:path")))
            if data is None:
                return f"missing {a.get('r6:path')}"
            if sha256(data) != a.get("r6:sha256"):
                return f"hash: {eid} r6:sha256"
    for run in sorted(i for i, a in acts.items() if a.get("prov:type") == "r6:Run"):
        folder = run.rsplit("/", 1)[-1]
        if folder not in cache:
            cache[folder], missing = run_facts(entries, folder)
            if missing:
                return f"missing {missing}"
        x = cache[folder]
        want = {f"r6:entry/{x['entry']}": {"r6:entry_sha256": x["entry_sha256"]},
                f"r6:fixture/{folder}": {"r6:manifest_sha256": x["fixture_manifest_sha256"],
                                         "r6:set_sha256": x["fixture_set_sha256"]},
                f"r6:seeds/{folder}": {"r6:values": x["seeds"]}}
        want.update({f"r6:exe/{k}": v for k, v in x["exes"].items()})
        used = {u.get("prov:entity") for u in (doc.get("used") or {}).values() if u.get("prov:activity") == run}
        for eid in sorted(used):
            a = ents.get(eid, {})
            if a.get("prov:type") in ("r6:Entry", "r6:FixtureSet", "r6:Seeds", "r6:Executable"):
                if eid not in want:
                    return f"missing {eid} in the bundle"
                for k, v in want[eid].items():
                    if a.get(k) != v:
                        return f"hash: {eid} {k}"
        if acts[run].get("r6:commands") != x["commands"]:
            return f"hash: {run} r6:commands"
    return None


def lineage_check(bundle_zip: Path, folder: Path) -> dict:
    entries = open_bundle(bundle_zip)
    if not folder.is_dir():
        raise Fail(EXIT_IO, f"lineage folder {folder.name} missing")
    broken, n = [], 0
    for p in sorted(folder.glob("*.prov.json")):
        n += 1
        try:
            doc = json.loads(p.read_text(encoding="utf-8"))
            rid = ((doc.get("bundle") or {}).get("r6:record") or {}).get("id") or p.name
        except ValueError as e:
            broken.append({"id": p.name, "reason": f"structure: not JSON ({e})"})
            continue
        bad = prov_structure(doc)
        if bad:
            broken.append({"id": rid, "reason": "structure: " + bad[0]})
            continue
        _, missing = lineage_chain(doc)
        if missing:
            broken.append({"id": rid, "reason": "incomplete: " + missing})
            continue
        diff = lineage_hashes(doc, entries)
        if diff:
            broken.append({"id": rid, "reason": diff})
    return {"schema": LINEAGE_CHECK_SCHEMA, "outcome": "lineage_broken" if broken or not n else "lineage_ok",
            "records": n, "broken": sorted(broken, key=lambda b: b["id"])}


def lineage_query(folder: Path, rid: str) -> dict:
    p = folder / record_name(rid)
    if not p.is_file():
        raise Fail(EXIT_IO, f"no lineage record for {rid}")
    doc = json.loads(p.read_text(encoding="utf-8"))
    chain, missing = lineage_chain(doc)
    pool = dict(doc.get("entity") or {}, **(doc.get("activity") or {}))
    return {"id": rid, "complete": missing is None, "missing": missing,
            "chain": [dict(pool.get(i, {}), id=i) for i in chain]}


def lineage_main(args) -> int:
    """`evidence.py lineage write|query|check` (MG-796): per-table PROV-JSON lineage records."""
    ap = argparse.ArgumentParser(prog="evidence.py lineage")
    ap.add_argument("action", choices=("write", "query", "check"))
    ap.add_argument("target", help="bundle zip (write, check) or record id (query)")
    for opt in ("--tables", "--out", "--lineage"):
        ap.add_argument(opt)
    try:
        a = ap.parse_args(args)
    except SystemExit as e:
        return EXIT_OK if e.code == 0 else EXIT_USAGE
    try:
        if a.action == "query":
            doc = lineage_query(Path(a.lineage or "lineage").resolve(), a.target)
        else:
            z = Path(a.target).resolve()
            default = z.parent / "lineage"
            if a.action == "write":
                if not a.tables:
                    raise Fail(EXIT_USAGE, "lineage write needs --tables")
                doc = lineage_write(z, Path(a.tables).resolve(), Path(a.out).resolve() if a.out else default)
            else:
                if not z.is_file():
                    raise Fail(EXIT_IO, f"bundle {z.name} missing")
                doc = lineage_check(z, Path(a.lineage).resolve() if a.lineage else default)
        print(json.dumps(doc, indent=2, sort_keys=True, ensure_ascii=False))
        return EXIT_OK
    except Fail as f:
        print(f"error: {f}", file=sys.stderr)
        return f.code


# ------------------------------------------------------------------------------------------------------ claims
# MG-820 (R6-242): the Paper v2 claim table. `claims holm` adjusts each claim family once over its preregistered
# members (stats.holm, m = members, unrun counted with p = 1 and named) and once across all registered primaries;
# `claims table` gives every inventory reason its before status (inventory column (e)) and its after status by the
# frozen rules R2 (docs/lab/engineering/rounds/round6/claim-table-rules.md). Result files are only read.

FAMILY_SCHEMA = "midigenesis.r6.family_table.v1"
CLAIM_SCHEMA = "midigenesis.r6.claim_table.v1"
INVENTORY = "docs/lab/round6/inventory.md"
EVIDENCE_RELEASE = "docs/lab/engineering/rounds/round6/evidence-release"
ROUND_THRESHOLD = 6  # R4: at least six reasons newly backed
RUN_OUTCOMES = ("support", "null", "contrary")
HOLM_BOUND = re.compile(r"holm_p\s*<=?\s*([0-9]*\.?[0-9]+)")


def rule_threshold(rule) -> float:
    """The `holm_p < X` bound of a support predicate; 0.05 when it states none."""
    m = HOLM_BOUND.search(rule or "")
    return float(m.group(1)) if m else 0.05


def claims_inputs(root: Path):
    """(entries, registry rows by id, rules sha256); refuses (exit 3/5) like the contract says."""
    if not (root / freeze.EXPERIMENTS).is_file():
        raise Fail(EXIT_IO, f"{freeze.EXPERIMENTS} missing")
    got, frozen = freeze.rules_sha256(root), freeze.read_frozen(root)
    if got is None or frozen is None:
        raise Fail(EXIT_VALIDATION, f"{freeze.RULES if got is None else freeze.FROZEN} missing")
    want = (frozen.get("claim_table_rules") or {}).get("sha256")
    if got != want:
        raise Fail(EXIT_VALIDATION, f"claim-table-rules.md sha256 {got} differs from the frozen {want}")
    reg = results_build(root)
    if reg["problems"]:
        raise Fail(EXIT_VALIDATION, "results registry problem: " + "; ".join(reg["problems"]))
    entries, _ = freeze.load(root)
    return entries, {r["id"]: r for r in reg["entries"]}, got


def member(e, row) -> dict:
    run = row["outcome"] in RUN_OUTCOMES and isinstance(row["p_raw"], (int, float)) and not isinstance(row["p_raw"], bool)
    return {"id": e.id, "weight": e.weight, "family": e.family, "moves": e.moves, "support_rule": e.support_rule,
            "threshold": rule_threshold(e.support_rule), "outcome": row["outcome"], "status": row["status"],
            "reason": row["reason"], "p_raw": row["p_raw"], "p_used": float(row["p_raw"]) if run else 1.0, "run": run}


def adjust(members: list) -> list:
    """One stats.holm call over the whole member list; adds adjusted_p and rule_holds."""
    for m, h in zip(members, stats.holm([(m["id"], m["p_raw"] if m["run"] else None) for m in members])):
        m["adjusted_p"] = h["adjusted_p"]
        m["rule_holds"] = m["outcome"] == "support" and m["run"] and h["adjusted_p"] < m["threshold"]
    return members


def family_table(root: Path) -> dict:
    entries, rows, rules = claims_inputs(root)
    primaries = [e for e in entries.values() if e.weight == "contrast" and e.family]
    families = []
    for fam in sorted({e.family for e in primaries}):
        ms = adjust([member(e, rows[e.id]) for e in primaries if e.family == fam])
        families.append({"family": fam, "m": len(ms), "members": ms,
                         "p1_named": [{"id": m["id"], "outcome": m["outcome"], "reason": m["reason"]}
                                      for m in ms if not m["run"]]})
    level = adjust([member(e, rows[e.id]) for e in primaries])
    return {"schema": FAMILY_SCHEMA, "rules_sha256": rules, "alpha": 0.05, "families": families,
            "round_level": {"m": len(level), "members": level, "threshold": ROUND_THRESHOLD}}


def inventory_reasons(root: Path) -> list:
    """[(id CNN-RN, claim title, before status)] in inventory order: `### CNN - title` sections, `| RN |` rows, column (e)."""
    p = root / INVENTORY
    if not p.is_file():
        raise Fail(EXIT_IO, f"{INVENTORY} missing")
    out, claim, title = [], None, ""
    for line in freeze.read_text_lf(p).split("\n"):
        m = re.match(r"^(#+)\s+(C\d\d)\s+-\s+(.*)$", line)
        if m and m.group(1) == "###":
            claim, title = m.group(2), m.group(3).strip()
            continue
        if line.startswith("#"):
            claim = None
            continue
        r = re.match(r"^\|\s*(R\d+)\s*\|", line)
        if claim and r:
            cells = [c.strip() for c in re.split(r"(?<!\\)\|", line)[1:-1]]
            out.append((f"{claim}-{r.group(1)}", title, cells[5] if len(cells) > 5 else ""))
    return out


def status_after(members: list) -> str:
    """R2: contrary > newly backed > null (some ran, all ran null) > not backed after Holm > untested."""
    ran = [m for m in members if m["outcome"] in RUN_OUTCOMES]
    if any(m["outcome"] == "contrary" for m in members):
        return "measured: contrary"
    if any(m["rule_holds"] for m in members):
        return "newly backed"
    if ran and all(m["outcome"] == "null" for m in ran):
        return "measured: null"
    if ran:
        return "measured: not backed after Holm"
    return "untested"


def claim_table(root: Path, ft: dict) -> dict:
    entries, rows, rules = claims_inputs(root)
    if ft.get("rules_sha256") != rules:
        raise Fail(EXIT_VALIDATION, "family-table.json was made under other claim-table rules; run claims holm again")
    fams = {f["family"]: f for f in ft.get("families", [])}
    level = {m["id"]: m for m in ft.get("round_level", {}).get("members", [])}

    def listed(reason):
        out = []
        for e in entries.values():
            if reason in e.moves or e.family == reason:
                fam = fams.get(e.family) if e.family == reason and e.weight == "contrast" else None
                m = next((x for x in fam["members"] if x["id"] == e.id), None) if fam else None
                row = m or dict(member(e, rows[e.id]), adjusted_p=None, rule_holds=False)
                out.append(dict(row, role="family member" if m else "description or check"))
        return out

    reasons, known = [], set()
    for rid, claim, before in inventory_reasons(root):
        known.add(rid)
        fam = fams.get(rid)
        members = fam["members"] if fam else []
        reasons.append({"id": rid, "claim": claim, "before": before, "after": status_after(members),
                        "entries": listed(rid), "p1_named": fam["p1_named"] if fam else []})
    counted = sorted(f for f, x in fams.items()
                     if not any(m["outcome"] == "contrary" for m in x["members"])
                     and any(level.get(m["id"], {}).get("rule_holds") for m in x["members"]))
    named = sorted({r for e in entries.values() for r in e.moves + ([e.family] if e.family else [])} - known)
    unknown = [{"id": r, "entries": [e.id for e in entries.values() if r in e.moves or e.family == r]} for r in named]
    return {"schema": CLAIM_SCHEMA, "rules_sha256": rules, "reasons": reasons, "unknown_reasons": unknown,
            "round_level": {"count": len(counted), "threshold": ft["round_level"]["threshold"],
                            "met": len(counted) >= ft["round_level"]["threshold"], "reasons": counted}}


def claim_table_md(t: dict) -> str:
    def c(v):
        return _cell(f"{v:.6g}" if isinstance(v, float) else v)
    rl = t["round_level"]
    lines = ["# Round 6 claim table", "",
             "Rendered by `python -I scripts/experiments/evidence.py claims table` from family-table.json, the frozen "
             f"claim-table rules (sha256 `{t['rules_sha256']}`) and the inventory. Do not edit.", "",
             f"Round level: {rl['count']} reasons newly backed on the round-level Holm (threshold {rl['threshold']}, "
             f"{'met' if rl['met'] else 'not met'}).", "",
             "| reason | claim | before | after | entries | counted with p = 1 |", "|---|---|---|---|---|---|"]
    for r in t["reasons"]:
        lines.append(f"| {r['id']} | {c(r['claim'])} | {c(r['before'])} | {r['after']} | "
                     f"{c([e['id'] for e in r['entries']])} | {c([p['id'] for p in r['p1_named']])} |")
    cols = ["id", "role", "weight", "family", "moves", "outcome", "p_raw", "adjusted_p", "support_rule", "reason"]
    lines += ["", "## Entries", "", "| reason | " + " | ".join(cols) + " |", "|" + "---|" * (len(cols) + 1)]
    for r in t["reasons"]:
        lines += [f"| {r['id']} | " + " | ".join(c(e[k]) for k in cols) + " |" for e in r["entries"]]
    if t["unknown_reasons"]:
        lines += ["", "## Unknown reasons", ""] + [f"- {u['id']}: {', '.join(u['entries'])}" for u in t["unknown_reasons"]]
    return "\n".join(lines) + "\n"


def claims_main(args) -> int:
    """`evidence.py claims holm|table [--root DIR] [--out DIR]` (MG-820)."""
    ap = argparse.ArgumentParser(prog="evidence.py claims")
    ap.add_argument("action", choices=("holm", "table"))
    ap.add_argument("--root")
    ap.add_argument("--out")
    try:
        a = ap.parse_args(args)
    except SystemExit as e:
        return EXIT_OK if e.code == 0 else EXIT_USAGE
    root = Path(a.root).resolve() if a.root else Path(__file__).resolve().parents[2]
    out = Path(a.out).resolve() if a.out else root / EVIDENCE_RELEASE
    try:
        if a.action == "holm":
            ft = family_table(root)
            out.mkdir(parents=True, exist_ok=True)
            atomic_write(out / "family-table.json", dumps(ft).encode("utf-8"))
            doc = {"outcome": "family_table_written", "families": len(ft["families"]),
                   "round_level_m": ft["round_level"]["m"]}
        else:
            ft = read_json(out / "family-table.json")
            if ft is None:
                raise Fail(EXIT_IO, "family-table.json missing; run claims holm first")
            t = claim_table(root, ft)
            md = claim_table_md(t)
            atomic_write(out / "claim-table.json", dumps(t).encode("utf-8"))
            atomic_write(out / "claim-table.md", md.encode("utf-8"))
            doc = {"outcome": "claim_table_written", "reasons": len(t["reasons"]),
                   "round_level": {k: t["round_level"][k] for k in ("count", "threshold", "met")}}
        print(json.dumps(doc, sort_keys=True))
        return EXIT_OK
    except Fail as f:
        print(f"error: {f}", file=sys.stderr)
        return f.code


# ------------------------------------------------------------------------------------------------------ tables (MG-821)
# `tables [--root DIR] [--out DIR] [--family-table FILE]`: the Results v2 tables of the Paper v2 evidence pack (R6-082),
# rendered only from the result files (through results_build), the experiments file and the claims family table.
TABLE_SPECS = EVIDENCE_RELEASE + "/table-specs"
TABLE_SPEC_SCHEMA = "midigenesis.r6.table_spec.v1"
TABLE_FIELDS = ("id", "title", "weight", "family", "outcome", "n", "estimate", "interval", "mde", "p_raw", "adjusted_p",
                "reason", "label")
NUMERIC_FIELDS = ("estimate", "interval", "mde", "p_raw", "adjusted_p")
NUMBER_FIELDS = ("estimate", "interval", "mde", "p_raw", "adjusted_p", "n", "outcome")
SAMPLING_WEIGHTS = ("contrast", "reanalysis")  # only entries that sample print an interval
REANALYSIS_LABEL = "re-analysis of units X8 already examined"


def table_specs(root: Path, entries: dict) -> list:
    """Every table spec of table-specs/ in file-name order, validated (exit 3 no folder, exit 5 any defect)."""
    folder = root / TABLE_SPECS
    if not folder.is_dir():
        raise Fail(EXIT_IO, f"{TABLE_SPECS} missing")
    specs = []
    for p in sorted(folder.glob("*.json")):
        s = read_json(p)
        where = f"table spec {p.name}"
        if not isinstance(s, dict) or s.get("schema") != TABLE_SPEC_SCHEMA:
            raise Fail(EXIT_VALIDATION, f"{where}: not JSON with schema {TABLE_SPEC_SCHEMA}")
        if s.get("id", p.stem) != p.stem:
            raise Fail(EXIT_VALIDATION, f"{where}: id {s.get('id')} is not the file name")
        ids = s.get("entries")
        if ids != "all" and (not isinstance(ids, list) or not ids or any(i not in entries for i in ids)):
            raise Fail(EXIT_VALIDATION, f"{where}: entries must be \"all\" or ids of the experiments file ({ids})")
        cols = s.get("columns")
        if not isinstance(cols, list) or not cols:
            raise Fail(EXIT_VALIDATION, f"{where}: no columns")
        places = {}
        for c in cols:
            f = c.get("field") if isinstance(c, dict) else None
            if f not in TABLE_FIELDS or not isinstance(c.get("heading"), str):
                raise Fail(EXIT_VALIDATION, f"{where}: column {c} has an unknown field or no heading")
            if f in NUMERIC_FIELDS and not (isinstance(c.get("places"), int) and 0 <= c["places"] <= 6):
                raise Fail(EXIT_VALIDATION, f"{where}: numeric column {f} needs places 0..6")
            places[f] = c.get("places")
        nums = s.get("numbers") or []
        for f in nums:
            if f not in NUMBER_FIELDS or f not in places:
                raise Fail(EXIT_VALIDATION, f"{where}: published number {f} is not a number field and column")
        specs.append({"id": p.stem, "title": str(s.get("title") or p.stem), "entries": ids, "columns": cols,
                      "numbers": list(nums), "places": places})
    if not specs:
        raise Fail(EXIT_IO, f"{TABLE_SPECS} holds no table spec")
    return specs


def table_rows(root: Path, entries: dict, family: dict) -> dict:
    """Registry rows by id plus n, adjusted_p (from the family table), label; intervals only for sampling entries."""
    reg = results_build(root)
    if reg["problems"]:
        raise Fail(EXIT_VALIDATION, "results registry problem: " + "; ".join(reg["problems"]))
    if not isinstance(family, dict) or family.get("schema") != FAMILY_SCHEMA:
        raise Fail(EXIT_VALIDATION, f"family table is not {FAMILY_SCHEMA}")
    adjusted = {m["id"]: m for fam in family.get("families", []) for m in fam.get("members", [])}
    rows = {}
    for r in reg["entries"]:
        e = entries[r["id"]]
        res = read_json(root / RESULTS / f"E-{e.number}" / "result.json") or {}
        m = adjusted.get(r["id"])
        if m is not None and m.get("p_raw") != r["p_raw"]:
            raise Fail(EXIT_VALIDATION, f"{r['id']}: family table p_raw {m.get('p_raw')} is not the result's "
                                        f"{r['p_raw']}; run claims holm again")
        rows[r["id"]] = dict(r, folder=f"E-{e.number}", outcome=r["outcome"] or "not_run",
                             reason=r["reason"] if r["outcome"] else "not_run",
                             n=(res.get("primary") or {}).get("n_units"),
                             adjusted_p=m.get("adjusted_p") if m else None,
                             interval=r["interval"] if e.weight in SAMPLING_WEIGHTS else None,
                             label=REANALYSIS_LABEL if e.weight == "reanalysis" else None)
    return rows


def render_value(v, field: str, places) -> str:
    """Half-even rounding at the declared places; p below 0.001 as `< 0.001`; missing as `-`; text escaped."""
    if v is None or v == []:
        return "-"
    if field == "interval":
        if not isinstance(v, (list, tuple)) or len(v) != 2:
            return "-"
        return "[" + ", ".join(render_value(x, "estimate", places) for x in v) + "]"
    if field in NUMERIC_FIELDS and isinstance(v, (int, float)) and not isinstance(v, bool):
        if field in ("p_raw", "adjusted_p") and v < 0.001:
            return "< 0.001"
        q = decimal.Decimal(repr(v)).quantize(decimal.Decimal(1).scaleb(-places), rounding=decimal.ROUND_HALF_EVEN)
        return format(q, "f")
    return " ".join(str(v).split()).replace("|", "\\|")


def table_fragment(spec: dict, rows: dict) -> str:
    ids = list(rows) if spec["entries"] == "all" else spec["entries"]
    cols = spec["columns"]
    lines = [f"**{spec['title']}**", "", "| " + " | ".join(c["heading"] for c in cols) + " |", "|" + "---|" * len(cols)]
    lines += ["| " + " | ".join(render_value(rows[i][c["field"]], c["field"], c.get("places")) for c in cols) + " |"
              for i in ids]
    content = "\n".join(lines) + "\n"
    digest = hashlib.sha256(content.encode("utf-8")).hexdigest()
    return (f"<!-- r6:table {spec['id']} sha256={digest} lineage=r6:table/{spec['id']} -->\n{content}"
            f"<!-- /r6:table {spec['id']} -->\n")


def table_numbers(specs: list, rows: dict) -> list:
    """[(folder, field, value)] for every published field of every support/null/contrary entry of a spec, sorted, once."""
    found = {}
    for spec in specs:
        ids = list(rows) if spec["entries"] == "all" else spec["entries"]
        for i in ids:
            if rows[i]["outcome"] not in RUN_OUTCOMES:
                continue
            for f in spec["numbers"]:
                value = render_value(rows[i][f], f, spec["places"][f])
                key = (rows[i]["folder"], f)
                if found.setdefault(key, value) != value:
                    raise Fail(EXIT_VALIDATION, f"{key[0]}/{f}: two table specs publish it with different places")
    return sorted((k[0], k[1], v) for k, v in found.items())


def tables_render(root: Path, family: dict):
    """({file name: text}, specs, numbers) for every table spec plus numbers.md; nothing is written."""
    entries, _ = freeze.load(root)
    specs = table_specs(root, entries)
    rows = table_rows(root, entries, family)
    files = {f"{s['id']}.md": table_fragment(s, rows) for s in specs}
    nums = table_numbers(specs, rows)
    files["numbers.md"] = "\n".join(
        ["# Round 6 inline numbers", "",
         "Rendered by `python -I scripts/experiments/evidence.py tables` from the result files. Do not edit.", ""]
        + [f"- {d}/{f}: <!-- r6:num {d}/{f} -->{v}" for d, f, v in nums]) + "\n"
    return files, specs, nums


def tables_main(args) -> int:
    """`evidence.py tables [--root DIR] [--out DIR] [--family-table FILE]` (MG-821)."""
    ap = argparse.ArgumentParser(prog="evidence.py tables")
    for opt in ("--root", "--out", "--family-table"):
        ap.add_argument(opt)
    try:
        a = ap.parse_args(args)
    except SystemExit as e:
        return EXIT_OK if e.code == 0 else EXIT_USAGE
    root = Path(a.root).resolve() if a.root else Path(__file__).resolve().parents[2]
    out = Path(a.out).resolve() if a.out else root / EVIDENCE_RELEASE / "tables"
    ft_path = Path(a.family_table).resolve() if a.family_table else root / EVIDENCE_RELEASE / "family-table.json"
    try:
        if out == root / "docs/lab/paper" or (root / "docs/lab/paper") in out.parents:
            raise Fail(EXIT_USAGE, "tables never writes under docs/lab/paper/ (the research lead pastes the fragments)")
        if not (root / freeze.EXPERIMENTS).is_file():
            raise Fail(EXIT_IO, f"{freeze.EXPERIMENTS} missing")
        if not ft_path.is_file():
            raise Fail(EXIT_IO, f"{ft_path.name} missing; run `evidence.py claims holm` first")
        files, specs, nums = tables_render(root, read_json(ft_path))
        try:
            out.mkdir(parents=True, exist_ok=True)
            for name, text in sorted(files.items()):
                atomic_write(out / name, text.encode("utf-8"))
        except OSError as e:
            raise Fail(EXIT_IO, f"cannot write {out.name}: {e}")
        print(json.dumps({"numbers": len(nums), "outcome": "tables_written", "tables": len(specs)}, sort_keys=True))
        return EXIT_OK
    except Fail as f:
        print(f"error: {f}", file=sys.stderr)
        return f.code

# ------------------------------------------------------------------------------------------------------ reproduce (MG-823)
# `reproduce --build-dir DIR [--root DIR] [--out DIR]`: rebuild every reported number on the evidence build (R6-243).
# The build is checked against the evidence-build record first; then run-all re-runs every registered entry with reuse
# off, the claim table and the Results v2 tables are re-rendered from the re-run results in a shadow root, and every
# value is compared with the committed one under the three frozen classes below.
REPRODUCE_SCHEMA = "midigenesis.r6.reproduce.v1"
REPRODUCE_OUT = "out/reproduce"
# timing: listed with both values, never failing (clarification Q1; the runner spells start/end started_utc/ended_utc)
TIMING_KEYS = ("start_utc", "end_utc", "started_utc", "ended_utc", "wall_ms", "duration_s", "duration_ms")
TIMING_ENTRIES = ("E46",)  # every value of E46 (its primary is a wall-time slope)
# volatile: ignored and counted; the bundle's volatile keys (MG-791) minus the timing ones, ISO-time and absolute-path
# strings, and the commit of the checkout that drove the run (the evidence commit itself is held by the build check)
REPRODUCE_VOLATILE = tuple(sorted((set(VOLATILE_KEYS) | {"driving_commit"}) - set(TIMING_KEYS)))
COMMITTED_RUN_FILES = ("result.json", "manifest.json")


class Compare:
    def __init__(self):
        self.diffs, self.timing, self.volatile, self.values = [], [], 0, 0

    def note(self, where, path, old, new, timing):
        (self.timing if timing else self.diffs).append(
            {"where": where, "path": path, "committed": old, "rebuilt": new, "class": "timing" if timing else "exact"})

    def json(self, where, old, new, path="", timing=False, parent=None):
        """Walk two JSON values; dict keys sorted; lists by length then element."""
        if isinstance(old, dict) and isinstance(new, dict):
            for k in sorted(set(old) | set(new)):
                sub = f"{path}.{k}" if path else k
                if k in TIMING_KEYS or (path.split(".")[-1:] == ["stages"] and re.search(r"_(s|ms)$", k)):
                    self.values += 1
                    if old.get(k) != new.get(k):
                        self.note(where, sub, old.get(k), new.get(k), True)
                elif k in REPRODUCE_VOLATILE or (k == "detail" and old.get("step") == "clean_tree"):
                    self.volatile += 1
                elif k not in old or k not in new:
                    self.note(where, sub, old.get(k, "<absent>"), new.get(k, "<absent>"), timing)
                else:
                    self.json(where, old[k], new[k], sub, timing, old)
            return
        if isinstance(old, list) and isinstance(new, list):
            if len(old) != len(new):
                self.note(where, f"{path}.length", len(old), len(new), timing)
                return
            for i, (a, b) in enumerate(zip(old, new)):
                tag = a.get("step") if isinstance(a, dict) and a.get("step") else i
                self.json(where, a, b, f"{path}[{tag}]", timing)
            return
        if volatile_str(old) and volatile_str(new):
            self.volatile += 1
            return
        self.values += 1
        if old != new or type(old) is not type(new):
            self.note(where, path, old, new, timing)

    def text(self, where, old: str, new: str):
        a, b = old.replace("\r\n", "\n").split("\n"), new.replace("\r\n", "\n").split("\n")
        for i in range(max(len(a), len(b))):
            x, y = (a[i] if i < len(a) else "<absent>"), (b[i] if i < len(b) else "<absent>")
            self.values += 1
            if x != y:
                e46 = all(re.search(r"^\| E46 \||r6:num E-46/", s) for s in (x, y) if s != "<absent>")
                self.note(where, f"line {i + 1}", x, y, e46)


def shadow_root(root: Path, run: Path, shadow: Path, entries: dict):
    """The committed inputs of the renderers plus the re-run results (never the committed results)."""
    for rel in (freeze.EXPERIMENTS, freeze.FROZEN, freeze.RULES, freeze.REGISTRY, INVENTORY):
        if (root / rel).is_file():
            (shadow / rel).parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(root / rel, shadow / rel)
    if (root / TABLE_SPECS).is_dir():
        shutil.copytree(root / TABLE_SPECS, shadow / TABLE_SPECS)
    for e in entries.values():
        src = run / f"E-{e.number}"
        if src.is_dir():
            for name in COMMITTED_RUN_FILES:
                if (src / name).is_file():
                    (shadow / RESULTS / src.name).mkdir(parents=True, exist_ok=True)
                    shutil.copyfile(src / name, shadow / RESULTS / src.name / name)


def reproduce(root: Path, build: Path, out: Path) -> dict:
    record = read_json(root / EVIDENCE_BUILD)
    if not isinstance(record, dict) or not record.get("source_commit"):
        raise Fail(EXIT_IO, f"{EVIDENCE_BUILD} missing: no evidence build to reproduce (MG-769 pending)")
    if not build.is_dir():
        raise Fail(EXIT_IO, f"build folder {build.name} missing")
    classes = {"timing_keys": list(TIMING_KEYS), "timing_stages": "keys under stages ending in _s or _ms",
               "timing_entries": list(TIMING_ENTRIES), "volatile_keys": list(REPRODUCE_VOLATILE),
               "volatile_strings": "ISO times and absolute paths", "exact": "every other value and rendered line"}
    ok, why, _ = RX.check_evidence_build(record, build, sorted(record.get("configurations") or {}))
    doc = {"schema": REPRODUCE_SCHEMA, "build_check": {"ok": ok, "reason": why}, "classes": classes}
    if not ok:
        return dict(doc, outcome="wrong_build", first_difference=None)
    if out.exists() and any(out.iterdir()):
        raise Fail(EXIT_IO, f"run folder {out.name} exists and is not empty")
    out.mkdir(parents=True, exist_ok=True)
    child = subprocess.run([sys.executable, "-I", str(Path(__file__).resolve()), "run-all", "--rerun-all",
                            "--bin-root", str(build), "--out", str(out / "pipeline"), "--root", str(root)],
                           capture_output=True, text=True)
    summary = json.loads(child.stdout) if child.returncode == 0 and child.stdout.strip().startswith("{") else None
    if summary is None:
        raise Fail(EXIT_IO, f"run-all could not re-run the entries (exit {child.returncode}): {child.stderr[-400:]}")
    entries, _ = freeze.load(root)
    cmp, compared, not_committed = Compare(), {"entries": 0, "files": 0}, []
    for e in entries.values():
        old_dir, new_dir = root / RESULTS / f"E-{e.number}", out / "pipeline" / f"E-{e.number}"
        for name in COMMITTED_RUN_FILES:
            old, new = read_json(old_dir / name), read_json(new_dir / name)
            if old is None and new is None:
                continue
            where = f"E-{e.number}/{name}"
            compared["files"] += 1
            if old is None or new is None:
                cmp.note(where, "", "<absent>" if old is None else "present", "<absent>" if new is None else "present",
                         False)
            else:
                cmp.json(where, old, new, timing=e.id in TIMING_ENTRIES)
        compared["entries"] += (old_dir / "result.json").is_file() or (new_dir / "result.json").is_file()
    shadow = out / "shadow"
    shadow_root(root, out / "pipeline", shadow, entries)
    rendered = {}
    if (root / INVENTORY).is_file() or (root / TABLE_SPECS).is_dir():
        ft = family_table(shadow)
        if (root / INVENTORY).is_file():
            rendered["claim-table.md"] = claim_table_md(claim_table(shadow, ft))
        if (root / TABLE_SPECS).is_dir():
            files, _, _ = tables_render(shadow, ft)
            rendered.update({f"tables/{k}": v for k, v in files.items()})
    for rel in sorted(rendered, key=lambda r: (r != "claim-table.md", r)):
        committed = root / EVIDENCE_RELEASE / rel
        if not committed.is_file():
            not_committed.append(rel)
            continue
        compared["files"] += 1
        cmp.text(rel, committed.read_bytes().decode("utf-8"), rendered[rel])
    outcome = "differs" if cmp.diffs else "reproduced"
    return dict(doc, outcome=outcome, run=out.name, pipeline=summary.get("outcome"), compared=dict(compared,
                values=cmp.values), first_difference=cmp.diffs[0] if cmp.diffs else None, differences=cmp.diffs,
                timing=cmp.timing, volatile_ignored=cmp.volatile, not_committed=not_committed)


def reproduce_main(args) -> int:
    """`evidence.py reproduce --build-dir DIR [--root DIR] [--out DIR]` (MG-823)."""
    ap = argparse.ArgumentParser(prog="evidence.py reproduce")
    ap.add_argument("--build-dir", required=True)
    ap.add_argument("--root")
    ap.add_argument("--out")
    try:
        a = ap.parse_args(args)
    except SystemExit as e:
        return EXIT_OK if e.code == 0 else EXIT_USAGE
    root = Path(a.root).resolve() if a.root else Path(__file__).resolve().parents[2]
    try:
        if a.out:
            out = Path(a.out).resolve()
        else:
            head = (git(root, "rev-parse", "--short=10", "HEAD") or "nogit").strip()
            n = 1
            while (root / REPRODUCE_OUT / f"{head}-{n}").exists():
                n += 1
            out = root / REPRODUCE_OUT / f"{head}-{n}"
        doc = reproduce(root, Path(a.build_dir).resolve(), out)
        if out.is_dir():
            atomic_write(out / "reproduce-report.json", dumps(doc).encode("utf-8"))
        print(dumps(doc), end="")
        return EXIT_OK if doc["outcome"] == "reproduced" else EXIT_VALIDATION
    except Fail as f:
        print(f"error: {f}", file=sys.stderr)
        return f.code

# ---------------------------------------------------------------------------------------------------- drift-check (MG-824)
DRIFT_SCHEMA = "midigenesis.r6.drift_check.v1"
MANUSCRIPT = "docs/lab/paper/manuscript.md"
DRIFT_OPEN = re.compile(r"^<!-- r6:table (\S+)(?: [^>]*)? -->$")
DRIFT_NUM = re.compile(r"<!-- r6:num (E-\d\d/\w+) -->")
DRIFT_TOKEN = re.compile(r"\[[^\]]*\]|<\s*\d+(?:\.\d+)?|-?\d+(?:\.\d+)?|[A-Za-z_]+|-")
DRIFT_NUMERAL = re.compile(r"(?<![\w.\-])-?\d+(?:\.\d+)?")
DRIFT_COMMENT = re.compile(r"<!--.*?-->")
DRIFT_HEADING = re.compile(r"^#{1,6}\s")


def drift_fragments(tables: Path):
    """({table id: [LF lines]}, {E-NN/field: value}) from a folder rendered by `evidence.py tables`."""
    frags, nums = {}, {}
    for f in sorted(tables.glob("*.md")):
        lines = [ln.rstrip() for ln in f.read_text(encoding="utf-8").replace("\r\n", "\n").split("\n")]
        if f.name == "numbers.md":
            for ln in lines:
                m = re.match(r"^- (E-\d\d/\w+): <!-- r6:num \1 -->(.*)$", ln)
                if m:
                    nums[m.group(1)] = m.group(2)
        else:
            frags[f.stem] = lines[:-1] if lines and lines[-1] == "" else lines
    return frags, nums


def drift_numerals(text: str) -> int:
    return len(DRIFT_NUMERAL.findall(text))


def drift_check(text: str, frags: dict, nums: dict) -> dict:
    """The drift report of one manuscript text against rendered fragments and inline numbers (nothing is written)."""
    lines = [ln.rstrip() for ln in text.replace("\r\n", "\n").split("\n")]
    items, marked, total, seen = [], 0, 0, False
    n_tables = n_numbers = 0
    in_results, i = False, 0
    while i < len(lines):
        ln, no = lines[i], i + 1
        m = DRIFT_OPEN.match(ln)
        if m:
            seen, n_tables, tid = True, n_tables + 1, m.group(1)
            if tid not in frags:
                raise Fail(EXIT_IO, f"line {no}: table {tid} has no rendered fragment")
            close = f"<!-- /r6:table {tid} -->"
            end = next((j for j in range(i + 1, len(lines)) if lines[j] == close), None)
            if end is None:
                items.append({"kind": "unclosed", "line": no, "marker": tid, "manuscript": ln, "rendered": close})
                end = len(lines) - 1
            region, frag = lines[i:end + 1], frags[tid]
            diff = next((k for k in range(max(len(region), len(frag)))
                         if k >= len(region) or k >= len(frag) or region[k] != frag[k]), None)
            if diff is not None and not (items and items[-1]["kind"] == "unclosed" and items[-1]["line"] == no):
                items.append({"kind": "table", "line": no + min(diff, len(region) - 1), "marker": tid,
                              "manuscript": region[diff] if diff < len(region) else None,
                              "rendered": frag[diff] if diff < len(frag) else None})
            if in_results:
                n = sum(drift_numerals(DRIFT_COMMENT.sub(" ", r)) for r in region)
                marked, total = marked + n, total + n
            i = end + 1
            continue
        if ln == "<!-- r6:results-section -->":
            seen, in_results, i = True, True, i + 1
            continue
        if ln == "<!-- /r6:results-section -->" or DRIFT_HEADING.match(ln):
            seen = seen or not DRIFT_HEADING.match(ln)
            in_results, i = False, i + 1
            continue
        rest, pos = [], 0
        for nm in DRIFT_NUM.finditer(ln):
            seen, n_numbers, nid = True, n_numbers + 1, nm.group(1)
            if nid not in nums:
                raise Fail(EXIT_IO, f"line {no}: number {nid} has no rendered value")
            tm = DRIFT_TOKEN.match(ln, nm.end())
            value = tm.group(0) if tm else ""
            if value != nums[nid]:
                items.append({"kind": "number", "line": no, "marker": nid, "manuscript": value, "rendered": nums[nid]})
            if in_results:
                n = drift_numerals(value)
                marked, total = marked + n, total + n
            rest.append(ln[pos:nm.start()])
            pos = nm.end() + len(value)
        rest.append(ln[pos:])
        if in_results:
            for um in DRIFT_NUMERAL.finditer(DRIFT_COMMENT.sub(" ", " ".join(rest))):
                total += 1
                items.append({"kind": "unmarked", "line": no, "marker": None, "manuscript": um.group(0), "rendered": None})
        i += 1
    cov = {"marked": marked, "total": total, "ratio": round(marked / total, 4) if total else 0}
    return {"schema": DRIFT_SCHEMA, "outcome": "drift" if items else "clean", "items": items, "coverage": cov,
            "regions": {"numbers": n_numbers, "tables": n_tables},
            "warnings": [] if seen else ["no r6 marker in the manuscript"]}


def drift_main(args) -> int:
    """`evidence.py drift-check [--manuscript FILE] [--tables DIR]` (MG-824); reads only."""
    ap = argparse.ArgumentParser(prog="evidence.py drift-check")
    ap.add_argument("--manuscript")
    ap.add_argument("--tables")
    try:
        a = ap.parse_args(args)
    except SystemExit as e:
        return EXIT_OK if e.code == 0 else EXIT_USAGE
    root = Path(__file__).resolve().parents[2]
    ms = Path(a.manuscript).resolve() if a.manuscript else root / MANUSCRIPT
    tables = Path(a.tables).resolve() if a.tables else root / EVIDENCE_RELEASE / "tables"
    try:
        if not ms.is_file():
            raise Fail(EXIT_IO, f"manuscript {ms.name} missing")
        if not tables.is_dir():
            raise Fail(EXIT_IO, f"tables folder {tables.name} missing; run `evidence.py tables` first")
        frags, nums = drift_fragments(tables)
        print(dumps(drift_check(ms.read_bytes().decode("utf-8"), frags, nums)), end="")
        return EXIT_OK
    except Fail as f:
        print(f"error: {f}", file=sys.stderr)
        return f.code


# ------------------------------------------------------------------------------------------------------ main
# ---------------- MG-754 (R6-244): the evidence pack's generated studio CLI reference ----------------
# `cli-reference write|check|deterministic --program <midigenesis_ws|none>`. The reference is rendered only from the
# program's own `studio --help --json` table; the check ties it to every studio command an evidence entry or an
# experiment script calls. Offline: one child process, no shell, no provider, 0 USD.
CLI_REFERENCE = "docs/lab/engineering/rounds/round6/evidence-release/cli.md"
CLI_REFERENCE_SCHEMA = "midigenesis.r6.cli_reference.v1"
CLI_PLANT = ("E99", "studio planted-undocumented-command")


def studio_catalog(program: str) -> dict:
    """The `result` of `<program> studio --help --json` (schema mg.studio.catalog/1)."""
    if not Path(program).is_file():
        raise Fail(EXIT_IO, f"studio program {Path(program).name} not found")
    program = str(Path(program).resolve())  # the child runs in a temporary folder
    with tempfile.TemporaryDirectory() as cwd:
        try:
            proc = subprocess.run([program, "studio", "--help", "--json"], capture_output=True, cwd=cwd, timeout=120,
                                  shell=False)
        except (OSError, subprocess.TimeoutExpired) as e:
            raise Fail(EXIT_IO, f"cannot run {Path(program).name} studio --help --json: {e}")
    try:
        env = json.loads(proc.stdout.decode("utf-8"))
        cat = env["result"]
        ok = proc.returncode == 0 and cat.get("schema") == "mg.studio.catalog/1" and isinstance(cat.get("commands"), list)
    except (ValueError, KeyError, TypeError, AttributeError):
        ok = False
    if not ok:
        raise Fail(EXIT_VALIDATION, "studio --help --json did not answer with a mg.studio.catalog/1 catalog")
    cat["envelope_fields"] = sorted(env.keys())
    return cat


def render_cli_reference(cat: dict) -> str:
    """The reference as text (LF only; no dates, paths, timings or hosts beyond the catalog's own program name)."""
    out = ["# Studio CLI reference (Paper v2 evidence pack, part d)", "",
           "Generated by `python -I scripts/experiments/evidence.py cli-reference write --program <midigenesis_ws>` from",
           f"`{cat['host']['program']} studio --help --json` (catalog `{cat['schema']}` version "
           f"{cat['version']['major']}.{cat['version']['minor']}, {len(cat['commands'])} commands). Do not edit by hand.", "",
           "How to use the commands: the [studio CLI guide](../../../../../cli/README.md#start-here) and the",
           "[experiment cookbook](../../../../reference/cli/cookbook-experiments.md). Full per-command contracts (parameters,",
           "examples): the [command catalog](../../../../reference/cli/command-catalog.md).", "",
           "## Envelope", "",
           "Every command prints one JSON object (schema `mg.studio.cli/1`) when run with `--json`. Its fields: " +
           ", ".join(f"`{k}`" for k in cat["envelope_fields"]) + "; a failed call adds `error` (`code`, `message`). The",
           "fields listed per command below are those of `result`.", "",
           "## Exit classes", "", "| Code | Key | Meaning |", "|---|---|---|"]
    out += [f"| {e['code']} | {e['key']} | {e['meaning']} |" for e in cat["exit_codes"]]
    out += ["", "## Commands", ""]
    for c in cat["commands"]:
        needs = c.get("needs", {})
        need = [n for n, on in (("song folder", needs.get("persistent_store")), ("consent", needs.get("consent")),
                                ("budget", needs.get("budget"))) if on]
        need.append(f"base revision {needs.get('base_revision', 'none')}")
        fields = sorted((c.get("output_schema") or {}).get("properties") or {})
        out += [f"### studio {c['id']}", "", c["summary"], "",
                f"- Side effect: {c['side_effect']}", f"- Needs: {', '.join(need)}",
                "- Answer fields: " + (", ".join(f"`{f}`" for f in fields) if fields else
                                       "any object (" + (c.get("output_schema") or {}).get("description", "see the catalog") + ")"),
                "- Exit classes: " + ", ".join(f"{e['code']} {e['key']}" for e in c["exit_codes"]), ""]
    return "\n".join(out)


def reference_commands(text: str) -> list:
    return [line[len("### studio "):].strip() for line in text.splitlines() if line.startswith("### studio ")]


def used_studio_commands(root: Path, reg: dict) -> dict:
    """Every studio command named by a registry entry's studio steps or a literal `ctx.studio(...)` call."""
    import ast
    used, catalog_driven, help_only = [], [], []
    for e in reg.get("entries", []):
        for step in e.get("studio_steps") or []:
            words = step.split()
            used.append({"words": words[1:] if words[:1] == ["studio"] else words, "source": f"registry:{e['id']}"})
    for py in sorted((root / "scripts/experiments").rglob("*.py")):
        rel = py.relative_to(root).as_posix()
        for node in ast.walk(ast.parse(py.read_text(encoding="utf-8"), filename=rel)):
            f = node.func if isinstance(node, ast.Call) else None
            if not (isinstance(f, ast.Attribute) and f.attr == "studio" and isinstance(f.value, ast.Name)
                    and f.value.id == "ctx"):
                continue
            where = f"{rel}:{node.lineno}"
            arg = node.args[2] if len(node.args) > 2 else None
            if not isinstance(arg, ast.List):
                catalog_driven.append(where)
                continue
            words, prefix = [], False
            for el in arg.elts:
                if not (isinstance(el, ast.Constant) and isinstance(el.value, str)):
                    prefix = True  # a variable subcommand: the literal words are a command group prefix
                    break
                if el.value.startswith("-"):
                    break
                words.append(el.value)
            if words:
                used.append({"words": words, "source": where, "prefix": prefix})
            else:
                help_only.append(where)
    return {"used": used, "catalog_driven": catalog_driven, "help_only": help_only}


def match_command(words: list, ids) -> str:
    """The longest command id the words start with, or ''."""
    best = ""
    for cid in ids:
        parts = cid.split()
        if words[:len(parts)] == parts and len(cid) > len(best):
            best = cid
    return best


def cli_reference_defects(ref_ids: list, table_ids, used: list) -> list:
    known = set(table_ids) if table_ids is not None else set(ref_ids)
    defects = []
    for u in used:
        cid = match_command(u["words"], known)
        if not cid and u.get("prefix"):  # `studio corpus <command>`: some documented command must start with the group
            group = [c for c in sorted(known) if c.split()[:len(u["words"])] == u["words"]]
            cid = next((c for c in group if c in ref_ids), group[0] if group else "")
        if not cid and table_ids is None:  # without the program the reference is the only list: not documented
            defects.append({"kind": "undocumented", "detail": f"`studio {' '.join(u['words'])}` ({u['source']}) is not in the reference"})
        elif not cid:
            defects.append({"kind": "unknown", "detail": f"`studio {' '.join(u['words'])}` ({u['source']}) is not a studio command"})
        elif cid not in ref_ids:
            defects.append({"kind": "undocumented", "detail": f"`studio {cid}` ({u['source']}) is missing from the reference"})
    if table_ids is not None:
        defects += [{"kind": "not_in_table", "detail": f"the reference lists `studio {c}`, which is not a studio command"}
                    for c in ref_ids if c not in table_ids]
        defects += [{"kind": "missing", "detail": f"`studio {c}` of the command table is missing from the reference"}
                    for c in table_ids if c not in ref_ids]
    return defects


def cli_reference_main(argv) -> int:
    ap = argparse.ArgumentParser(prog="evidence.py cli-reference")
    ap.add_argument("mode", choices=("write", "check", "deterministic"))
    ap.add_argument("--program", required=True)
    ap.add_argument("--root")
    try:
        a = ap.parse_args(argv)
    except SystemExit as e:
        return EXIT_OK if e.code == 0 else EXIT_USAGE
    root = Path(a.root).resolve() if a.root else Path(__file__).resolve().parents[2]
    ref_path = root / CLI_REFERENCE
    have = a.program != "none" and Path(a.program).is_file()
    tag = "r6_cli_reference_" + ("complete" if a.mode == "check" else a.mode)
    try:
        if a.mode == "write":
            if not have:
                raise Fail(EXIT_IO, "write needs the studio program (--program <midigenesis_ws>)")
            atomic_write(ref_path, render_cli_reference(studio_catalog(a.program)).encode("utf-8"))
            print(json.dumps({"schema": CLI_REFERENCE_SCHEMA, "outcome": "complete", "written": CLI_REFERENCE}))
            return EXIT_OK
        committed = ref_path.read_bytes().replace(b"\r\n", b"\n") if ref_path.is_file() else None
        if committed is None:
            raise Fail(EXIT_IO, f"{CLI_REFERENCE} is missing; generate it with cli-reference write")
        if a.mode == "deterministic":
            if not have:
                print("skip: midigenesis_ws is not built in this configuration (Qt-free core build)")
                print(f"{tag}: OK")
                return EXIT_OK
            one = render_cli_reference(studio_catalog(a.program)).encode("utf-8")
            two = render_cli_reference(studio_catalog(a.program)).encode("utf-8")
            defects = [] if one == two else [{"kind": "nondeterministic", "detail": "two generations differ"}]
            if one != committed:
                defects.append({"kind": "stale", "detail": f"{CLI_REFERENCE} differs from a fresh generation; "
                                                           "regenerate it with cli-reference write"})
            doc = {"schema": CLI_REFERENCE_SCHEMA, "outcome": "defects" if defects else "complete", "bytes": len(one),
                   "sha256": sha256(one), "defects": defects}
            print(dumps(doc), end="")
            for d in defects:
                print(f"FAIL {d['kind']} {d['detail']}")
            print(f"{tag}: OK bytes={len(one)} sha256={sha256(one)}" if not defects else f"{tag}: FAILED")
            return EXIT_OK
        # check
        table = [c["id"] for c in studio_catalog(a.program)["commands"]] if have else None
        ref_ids = reference_commands(committed.decode("utf-8"))
        found = used_studio_commands(root, load_registry(root / REGISTRY))
        defects = cli_reference_defects(ref_ids, table, found["used"])
        planted = found["used"] + [{"words": CLI_PLANT[1].split()[1:], "source": f"registry:{CLI_PLANT[0]}"}]
        caught = [d for d in cli_reference_defects(ref_ids, table, planted) if f"registry:{CLI_PLANT[0]}" in d["detail"]]
        if not caught:
            defects.append({"kind": "plant_missed", "detail": f"the planted entry {CLI_PLANT[0]} ({CLI_PLANT[1]}) was not caught"})
        doc = {"schema": CLI_REFERENCE_SCHEMA, "outcome": "defects" if defects else "complete", "commands": len(ref_ids),
               "command_table": "compared" if have else "skipped (no studio program)", "used": len(found["used"]),
               "used_commands": sorted({match_command(u["words"], set(table or ref_ids)) or " ".join(u["words"])
                                        for u in found["used"]}),
               "catalog_driven": found["catalog_driven"], "help_only": len(found["help_only"]),
               "plant": {"entry": CLI_PLANT[0], "caught": bool(caught)}, "defects": defects}
        print(dumps(doc), end="")
        if not have:
            print("skip: midigenesis_ws is not built; the command-table comparison was skipped")
        for d in defects:
            print(f"FAIL {d['kind']} {d['detail']}")
        print(f"{tag}: OK commands={len(ref_ids)} used={len(found['used'])} catalog_driven={len(found['catalog_driven'])}"
              if not defects else f"{tag}: FAILED")
        return EXIT_OK
    except Fail as f:
        print(f"error: {f}", file=sys.stderr)
        return f.code


# ------------------------------------------------------------------------------------------------------ release (MG-826)
# `release assemble` runs every step of the Paper v2 evidence pack (R6-090) in order and writes release-manifest.json and
# README.md; `release check` verifies an assembled release. Each step is an existing command called in-process (its
# JSON summary captured), so the release adds orchestration only. Contract: specs/826-*/contracts/release-cli.md.
RELEASE_SCHEMA = "midigenesis.r6.release_manifest.v1"
RELEASE_CHECK_SCHEMA = "midigenesis.r6.release_check.v1"
RELEASE_PINS_SCHEMA = "midigenesis.r6.release_pins.v1"
RELEASE_OUT = "out/r6-release"
REPRODUCE_COMMAND = "python -I scripts/experiments/evidence.py reproduce --build-dir <evidence build>"
CITATIONS = Path(__file__).resolve().parent / "citations.py"


def captured(fn, args) -> dict:
    """One step run in-process: exit code, the JSON document it printed (or None) and its last error line."""
    out, err = io.StringIO(), io.StringIO()
    with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
        try:
            code = fn(args)
        except Fail as f:
            code = f.code
            print(f"error: {f}", file=sys.stderr)
    try:
        doc = json.JSONDecoder().raw_decode(out.getvalue().lstrip())[0]
    except ValueError:
        doc = None
    lines = err.getvalue().strip().splitlines()
    return {"exit": code, "doc": doc, "error": lines[-1] if lines else ""}


def studio_program(a):
    """midigenesis_ws for the CLI reference: --studio, else the first build folder that has it."""
    if a.studio:
        return Path(a.studio).resolve()
    for d in (a.bin_root and Path(a.bin_root) / "release", a.bin_root, a.dev_bin,
              a.reproduce_build and Path(a.reproduce_build) / "release"):
        if d and RX.exe(Path(d).resolve(), "midigenesis_ws").is_file():
            return RX.exe(Path(d).resolve(), "midigenesis_ws")
    return None


def table_list(root: Path, out: Path, entries: dict) -> dict:
    """The lineage table list (D8): one table per spec of table-specs/ over the entries with a result in the bundle; one
    number per published inline number, attributed to the result's `primary` block when the field is not top-level."""
    specs = table_specs(root, freeze.load(root)[0])
    folder = {eid: f"E-{e.number}" for eid, e in freeze.load(root)[0].items()}
    have = lambda f: f"content/{f}/result.json" in entries  # noqa: E731
    tables = []
    for s in specs:
        ids = list(folder) if s["entries"] == "all" else s["entries"]
        res = [f"{folder[i]}/result.json" for i in ids if have(folder[i])]
        if res:
            tables.append({"id": s["id"], "results": res})
    numbers = []
    for line_ in (out / "tables" / "numbers.md").read_text(encoding="utf-8").splitlines():
        m = re.match(r"^- (E-\d+)/(\w+): ", line_)
        if m and have(m.group(1)):
            top = json.loads(entries[f"content/{m.group(1)}/result.json"])
            numbers.append({"id": f"{m.group(1)}/{m.group(2)}", "result": f"{m.group(1)}/result.json",
                            "field": m.group(2) if m.group(2) in top else "primary"})
    return {"schema": TABLE_LIST_SCHEMA, "tables": tables, "numbers": numbers}


def release_rows(root: Path, reg: dict, summary: dict, ft: dict) -> list:
    """One row per registry entry, registry order (FR-002, D5)."""
    frozen, _ = freeze.load(root)
    results = {r["id"]: r for r in results_build(root)["entries"]}
    status = {s["id"]: s for s in summary.get("entries", [])}
    fam = {m["id"]: m for f in ft.get("families", []) for m in f.get("members", [])}
    level = {m["id"]: m for m in ft.get("round_level", {}).get("members", [])}
    rows = []
    for e in reg["entries"]:
        eid, fe, r, s = e["id"], frozen.get(e["id"]), results.get(e["id"], {}), status.get(e["id"], {})
        st = s.get("status")
        result = {"ran": "re-run", "reused": "reused"}.get(st, "not_run")
        reason = (s.get("rerun_because") or s.get("reason") or "") if result != "not_run" else \
            (s.get("reason") or (f"blocked by {', '.join(s['blocked_by'])}" if s.get("blocked_by") else st) or
             "not in the run")
        if r.get("outcome") == "not_estimable":
            reason = r.get("reason") or reason
        rows.append({"id": eid, "weight": fe.weight if fe else None, "family": fe.family if fe else None,
                     "p_raw": r.get("p_raw"), "adjusted_p": fam.get(eid, {}).get("adjusted_p"),
                     "round_adjusted_p": level.get(eid, {}).get("adjusted_p"),
                     "outcome": r.get("outcome") if result != "not_run" or r.get("outcome") else None,
                     "result": result, "reason": reason})
    return rows


def readme_md(m: dict) -> str:
    ev = m["evidence"]
    lines = ["# Round 6 evidence release (Paper v2 evidence pack)", "",
             "Written by `python -I scripts/experiments/evidence.py release assemble`. Do not edit; verify with "
             "`python -I scripts/experiments/evidence.py release check`.", "",
             f"- Of record: {'yes' if m['of_record'] else 'no (development assembly, not evidence)'}",
             f"- Evidence source commit: `{ev.get('source_commit')}`, preset `{ev.get('preset')}`, "
             f"compiler `{ev.get('compiler')}`",
             f"- Bundle content root: `{m['bundle'].get('content_root')}`", "",
             "## Contents", "",
             "- [Claim table (before and after)](claim-table.md), from [family-table.json](family-table.json)",
             "- [Results v2 tables](tables/) and [inline numbers](tables/numbers.md), with [lineage](lineage/)",
             "- [Studio CLI reference](cli.md)",
             f"- Reproduce every number: `{REPRODUCE_COMMAND}` (MG-823)",
             "- [Release manifest](release-manifest.json): every registered entry with weight, family, raw and "
             "Holm-adjusted p, outcome or not_run reason, and whether it was reused or re-run", "",
             "## Findings for the research lead", "",
             f"- Round level: {m['holm']['round_level'].get('count')} reasons newly backed "
             f"(threshold {m['holm']['round_level'].get('threshold')})",
             f"- Drift: {m['drift'].get('outcome')}; citations: {m['citations'].get('outcome')}; "
             f"reproduce: {m['reproduce'].get('outcome')}; E26: {m['e26'].get('outcome')}",
             f"- Self-check: {m['selfcheck'].get('outcome')}", ""]
    return "\n".join(lines)


def release_assemble(root: Path, a) -> dict:
    out = Path(a.out).resolve() if a.out else root / EVIDENCE_RELEASE
    if out == root / "docs/lab/paper" or (root / "docs/lab/paper") in out.parents:
        raise Fail(EXIT_USAGE, "release never writes under docs/lab/paper/")
    reg = load_registry(a.registry_path)
    stamp = datetime.datetime.now(datetime.timezone.utc).strftime("%Y%m%dT%H%M%SZ")
    work = root / RELEASE_OUT / stamp
    steps = []

    def scrub(text):  # no machine paths in a committed manifest (FR-008)
        for form in (str(root), root.as_posix()):
            text = text.replace(form, "<root>")
        return text

    def step_(name, fn, args):
        r = captured(fn, args)
        doc = r["doc"] if isinstance(r["doc"], dict) else {}
        steps.append({"name": name, "exit": r["exit"], "outcome": doc.get("outcome"), "error": scrub(r["error"])})
        return r

    if a.run:
        run, mode = Path(a.run).resolve(), "run"
        if not run.is_dir():
            raise Fail(EXIT_IO, f"run folder {run.name} missing")
    else:
        run, mode = work / "pipeline", "bin_root" if a.bin_root else "dev_bin"
        src = ["--bin-root", a.bin_root] if a.bin_root else ["--dev-bin", a.dev_bin]
        step_("run-all", main, ["run-all", "--out", str(run), *src, "--root", str(root), "--registry",
                                str(a.registry_path)])
    summary, zip_ = read_json(run / "summary.json"), run / "bundle.zip"
    if not isinstance(summary, dict) or not zip_.is_file():
        return {"schema": RELEASE_SCHEMA, "outcome": "run_failed", "run": rel_to(root, str(run)), "steps": steps,
                "reason": "the pipeline run left no summary.json" if not isinstance(summary, dict) else
                f"no bundle (run outcome {summary.get('outcome')})"}
    of_record = mode == "bin_root" and summary.get("mode") == "registered" and current_key(root, "")[0] is not None
    if of_record:  # re-run results of record replace the committed ones before the claims are computed
        for s in summary.get("entries", []):
            if s.get("status") == "ran":
                d = f"E-{s['id'][1:].zfill(2)}"
                for name in RX.RUN_FILES:
                    if (run / d / name).is_file():
                        (root / RESULTS / d).mkdir(parents=True, exist_ok=True)
                        shutil.copyfile(run / d / name, root / RESULTS / d / name)
    out.mkdir(parents=True, exist_ok=True)
    ver = step_("verify", main, ["verify", str(zip_)])
    step_("claims holm", claims_main, ["holm", "--root", str(root), "--out", str(out)])
    step_("claims table", claims_main, ["table", "--root", str(root), "--out", str(out)])
    step_("tables", tables_main, ["--root", str(root), "--out", str(out / "tables"), "--family-table",
                                  str(out / "family-table.json")])
    if (out / "tables" / "numbers.md").is_file():
        lst = run / "release-table-list.json"
        atomic_write(lst, dumps(table_list(root, out, open_bundle(zip_))).encode("utf-8"))
        step_("lineage", lineage_main, ["write", str(zip_), "--tables", str(lst), "--out", str(out / "lineage")])
    build = a.reproduce_build or a.bin_root
    if build:
        rep = step_("reproduce", reproduce_main, ["--build-dir", build, "--root", str(root), "--out",
                                                  str(work / "reproduce")])["doc"] or {}
        reproduce_ = {"outcome": rep.get("outcome") or "not_run", "reason": rep.get("first_difference") or
                      steps[-1]["error"] or None}
    else:
        reproduce_ = {"outcome": "not_run", "reason": "no build given (--reproduce-build or --bin-root)"}
    prog = studio_program(a)
    step_("cli-reference", cli_reference_main, ["write", "--program", str(prog or "none"), "--root", str(root)])
    if (root / CLI_REFERENCE).is_file() and out != root / EVIDENCE_RELEASE:
        shutil.copyfile(root / CLI_REFERENCE, out / "cli.md")
    ms = Path(a.manuscript).resolve() if a.manuscript else root / MANUSCRIPT
    dr = step_("drift-check", drift_main, ["--manuscript", str(ms), "--tables", str(out / "tables")])
    drift = {"outcome": dr["doc"].get("outcome"), **{k: v for k, v in dr["doc"].items() if isinstance(v, int)}} \
        if isinstance(dr["doc"], dict) else {"outcome": "not_run", "reason": dr["error"], "exit": dr["exit"]}
    if isinstance(dr["doc"], dict):
        atomic_write(out / "drift.json", dumps(dr["doc"]).encode("utf-8"))
    try:
        c = subprocess.run([sys.executable, "-I", str(CITATIONS), "--paper-dir", str(root / "docs/lab/paper"),
                            "--out-dir", str(work / "citations"), "--json"], capture_output=True, text=True,
                           timeout=900)
        cdoc = json.JSONDecoder().raw_decode(c.stdout.lstrip())[0] if c.stdout.strip() else None
        code, err = c.returncode, scrub((c.stderr.strip().splitlines() or [""])[-1])
    except (ValueError, subprocess.TimeoutExpired, OSError) as e:
        cdoc, code, err = None, None, str(e)
    steps.append({"name": "citations", "exit": code, "outcome": ((cdoc or {}).get("result") or {}).get("outcome"),
                  "error": err})
    citations_ = {"outcome": steps[-1]["outcome"], "ok": (cdoc or {}).get("ok")} if cdoc else \
        {"outcome": "not_run", "reason": err, "exit": code}
    if cdoc:
        atomic_write(out / "citations.json", dumps(cdoc).encode("utf-8"))
    ft = read_json(out / "family-table.json") or {}
    ct = read_json(out / "claim-table.json") or {}
    sc = read_json(run / "selfcheck.json") or {}
    e26 = read_json(root / RESULTS / "E-26" / "result.json") or {}
    rec = read_json(root / EVIDENCE_BUILD) or {}
    cfg = (rec.get("configurations") or {}).get("release") or {}
    bm = read_json(run / "bundle-manifest.json") or {}
    m = {"schema": RELEASE_SCHEMA, "of_record": of_record,
         "evidence": {"source_commit": rec.get("source_commit"), "preset": cfg.get("preset"),
                      "compiler": cfg.get("compiler")},
         "run": {"folder": rel_to(root, str(run)), "mode": mode, "outcome": summary.get("outcome"),
                 "source_commit": (git(root, "rev-parse", "HEAD") or "").strip() or None,
                 "counts": summary.get("counts")},
         "bundle": {"path": rel_to(root, str(zip_)), "sha256": sha256(zip_.read_bytes()),
                    "content_root": bm.get("content_root"), "environment_root": bm.get("environment_root"),
                    "verify": (ver["doc"] or {}).get("outcome")},
         "selfcheck": {"outcome": sc.get("outcome") or "missing",
                       "failed": [c_["check"] for c_ in sc.get("checks", []) if c_.get("status") == "fail"]},
         "entries": release_rows(root, reg, summary, ft),
         "holm": {"families": [{"family": f["family"], "m": f["m"], "p1_named": [p["id"] for p in f["p1_named"]]}
                               for f in ft.get("families", [])],
                  "round_level": {"m": ft.get("round_level", {}).get("m"),
                                  **{k: (ct.get("round_level") or {}).get(k) for k in ("count", "threshold", "met")}}},
         "steps": steps, "reproduce": reproduce_,
         "e26": {"outcome": e26.get("outcome") or "not_run", "reason": e26.get("reason")},
         "drift": drift, "citations": citations_,
         "claim_statuses": {r["id"]: r["after"] for r in ct.get("reasons", [])},
         "outputs": {p.relative_to(out).as_posix(): sha256(p.read_bytes()) for p in sorted(out.rglob("*"))
                     if p.is_file() and p.name not in ("README.md", "release-manifest.json")}}
    findings = (drift["outcome"] != "clean" or citations_["outcome"] not in ("pass", "ok") or
                reproduce_["outcome"] != "reproduced" or m["selfcheck"]["outcome"] != "pass" or
                any(s["exit"] not in (0,) for s in steps))
    m["outcome"] = "assembled_with_findings" if findings else "assembled"
    atomic_write(out / "release-manifest.json", dumps(m).encode("utf-8"))
    atomic_write(out / "README.md", readme_md(m).encode("utf-8"))
    return {"schema": RELEASE_SCHEMA, "outcome": m["outcome"], "of_record": of_record, "out": rel_to(root, str(out)),
            "entries": len(m["entries"]), "steps": [{k: s[k] for k in ("name", "exit", "outcome")} for s in steps]}


def pinned_records(folder: Path):
    """(name, record) for every JSON record directly in folder that pins input sha256 values: `inputs` [{path, sha256}]
    read under run.paper_dir (citations.py's citation-integrity.json, and its copy citations.json in an assembly)."""
    for p in sorted(folder.glob("*.json")):
        doc = read_json(p)
        ins = doc.get("inputs") if isinstance(doc, dict) else None
        if isinstance(ins, list) and ins and isinstance(doc.get("run"), dict) and \
                all(isinstance(i, dict) and "path" in i and "sha256" in i for i in ins):
            yield p.name, doc


def checkout_bytes(root: Path, commit: str, rel: str):
    """A file's bytes at a commit as a checkout writes them (eol and filters applied, as the pins hash them), or None."""
    p = git_run(root, "cat-file", "--filters", f"{commit}:{rel}")
    return p.stdout if p.returncode == 0 else None


def pin_defects(root: Path, folder: Path, commit=None) -> tuple:
    """C41: each pinned record names its source_commit and each pinned input sha256 verifies against the candidate tree
    (the working tree under root, or the tree of commit). Returns (defects, records, inputs)."""
    defects, n_rec, n_in = [], 0, 0
    for name, doc in pinned_records(folder):
        n_rec += 1
        if not doc["run"].get("source_commit"):
            defects.append({"code": "no_source_commit", "detail": f"{name} pins input sha256 values but names no "
                                                                  "source_commit"})
        base = Path(str(doc["run"].get("paper_dir") or "."))
        if base.is_absolute() and root in base.resolve().parents:  # a record made outside the repository's own paper
            base = base.resolve().relative_to(root)
        for i in doc["inputs"]:
            n_in += 1
            rel = (base / str(i["path"])).as_posix()
            data = checkout_bytes(root, commit, rel) if commit else \
                ((root / rel).read_bytes() if (root / rel).is_file() else None)
            if data is None or sha256(data) != i["sha256"]:
                defects.append({"code": "stale_input", "detail": f"{name}: {rel} "
                                f"{'missing' if data is None else 'differs from the pinned sha256'} at "
                                f"{commit or 'the working tree'}; regenerate the record at the candidate commit"})
    return defects, n_rec, n_in


def release_pins(root: Path, a) -> dict:
    """`release pins`: the certificate-B input-pin check of the committed evidence-release folder (needs no manifest)."""
    rel = Path(a.release).resolve() if a.release else root / EVIDENCE_RELEASE
    if not rel.is_dir():
        raise Fail(EXIT_IO, f"release folder {rel.name} missing")
    commit = resolve(root, a.commit) if a.commit else None
    if a.commit and not commit:
        raise Fail(EXIT_USAGE, f"--commit {a.commit} is not a commit of {root.name}")
    defects, n_rec, n_in = pin_defects(root, rel, commit)
    return {"schema": RELEASE_PINS_SCHEMA, "outcome": "defects" if defects else "verified", "commit": commit,
            "records": n_rec, "inputs": n_in, "defects": defects}


def release_check(root: Path, a) -> dict:
    rel = Path(a.release).resolve() if a.release else root / EVIDENCE_RELEASE
    m = read_json(rel / "release-manifest.json")
    if not isinstance(m, dict):
        raise Fail(EXIT_IO, f"{rel.name}/release-manifest.json missing or unreadable")
    defects = []

    def bad(code, detail):
        defects.append({"code": code, "detail": detail})

    ids = [r.get("id") for r in m.get("entries", [])]
    for e in load_registry(a.registry_path)["entries"]:
        if ids.count(e["id"]) != 1:
            bad("incomplete", f"{e['id']} listed {ids.count(e['id'])} times")
    for i in sorted(set(ids) - {e["id"] for e in load_registry(a.registry_path)["entries"]}):
        bad("incomplete", f"{i} is not a registered entry")
    z = Path(a.bundle).resolve() if a.bundle else root / (m.get("bundle") or {}).get("path", "")
    if not z.is_file():
        raise Fail(EXIT_IO, f"bundle {z.name} missing")
    b = m.get("bundle") or {}
    if sha256(z.read_bytes()) != b.get("sha256"):
        bad("hash_mismatch", "bundle sha256 differs from the manifest")
    try:
        v = verify(z)
        with zipfile.ZipFile(z) as zf:
            zm = json.loads(zf.read("bundle-manifest.json")) if "bundle-manifest.json" in zf.namelist() else \
                {"content_root": v.get("content_root")}
    except (Fail, zipfile.BadZipFile, KeyError, ValueError, OSError) as e:
        v, zm = {"outcome": "unreadable", "mismatches": str(e)}, {}
    if v["outcome"] != "verified":
        bad("hash_mismatch", f"bundle does not verify: {v.get('mismatches')}")
    for k in ("content_root", "environment_root"):
        if k in zm and zm.get(k) != b.get(k):
            bad("hash_mismatch", f"manifest {k} {b.get(k)} differs from the bundle's {zm.get(k)}")
    for name, h in sorted((m.get("outputs") or {}).items()):
        p = rel / name
        if not p.is_file() or sha256(p.read_bytes()) != h:
            bad("hash_mismatch", f"{name} changed or missing since assembly")
    if (m.get("selfcheck") or {}).get("outcome") != "pass":
        bad("selfcheck_failed", f"failed checks: {(m.get('selfcheck') or {}).get('failed')}")
    ft, ct = read_json(rel / "family-table.json"), read_json(rel / "claim-table.json")
    if isinstance(ft, dict) and isinstance(ct, dict):
        want = claim_table(root, ft)
        got = {r["id"]: r["after"] for r in ct.get("reasons", [])}
        for r in want["reasons"]:
            if got.get(r["id"]) != r["after"]:
                bad("claim_status_mismatch", f"{r['id']}: {got.get(r['id'])} where the frozen rules give {r['after']}")
        for k in ("count", "met"):
            if (ct.get("round_level") or {}).get(k) != want["round_level"][k]:
                bad("claim_status_mismatch", f"round level {k} {(ct.get('round_level') or {}).get(k)} where the frozen "
                                             f"rules give {want['round_level'][k]}")
        fresh = family_table(root)

        def adj(t):
            return {(f["family"], x["id"]): x.get("adjusted_p") for f in t.get("families", []) for x in f["members"]} | \
                {("round", x["id"]): x.get("adjusted_p") for x in t.get("round_level", {}).get("members", [])}
        old, new = adj(ft), adj(fresh)
        for k in sorted(set(old) | set(new)):
            if old.get(k) != new.get(k):
                bad("holm_mismatch", f"{k[0]} {k[1]}: adjusted p {old.get(k)}, recomputed {new.get(k)}")
    else:
        bad("claim_status_mismatch", "family-table.json or claim-table.json missing")
    for d in pin_defects(root, rel)[0]:
        bad(d["code"], d["detail"])
    rp = (m.get("reproduce") or {}).get("outcome")
    if rp in ("differs", "wrong_build") or (rp != "reproduced" and m.get("of_record")):
        bad("reproduce_differs", f"reproduce {rp}: {(m.get('reproduce') or {}).get('reason')}")
    return {"schema": RELEASE_CHECK_SCHEMA, "outcome": "defects" if defects else "verified", "defects": defects,
            "of_record": m.get("of_record"),
            "findings": {"drift": m.get("drift"), "citations": m.get("citations"), "e26": m.get("e26"),
                         "claim_statuses": m.get("claim_statuses")}}


def release_main(args) -> int:
    """`evidence.py release assemble|check|pins` (MG-826; pins C41)."""
    ap = argparse.ArgumentParser(prog="evidence.py release")
    ap.add_argument("action", choices=("assemble", "check", "pins"))
    for opt in ("--root", "--out", "--registry", "--bin-root", "--dev-bin", "--run", "--reproduce-build",
                "--manuscript", "--studio", "--release", "--bundle", "--commit"):
        ap.add_argument(opt)
    try:
        a = ap.parse_args(args)
    except SystemExit as e:
        return EXIT_OK if e.code == 0 else EXIT_USAGE
    root = Path(a.root).resolve() if a.root else Path(__file__).resolve().parents[2]
    a.registry_path = Path(a.registry).resolve() if a.registry else root / REGISTRY
    try:
        if a.action == "assemble":
            if sum(bool(x) for x in (a.bin_root, a.dev_bin, a.run)) != 1:
                raise Fail(EXIT_USAGE, "assemble needs exactly one of --bin-root, --dev-bin, --run")
            doc = release_assemble(root, a)
        elif a.action == "pins":
            doc = release_pins(root, a)
            print(dumps(doc), end="")
            print(f"release pins: {doc['outcome']} records={doc['records']} inputs={doc['inputs']} "
                  f"defects={len(doc['defects'])}")
            return EXIT_OK if doc["outcome"] == "verified" else EXIT_VALIDATION
        else:
            doc = release_check(root, a)
        print(dumps(doc), end="")
        return EXIT_OK
    except Fail as f:
        print(f"error: {f}", file=sys.stderr)
        return f.code


# ------------------------------------------------------------------------------------------------------ validity (MG-807)
# `validity write|check|summary-check|test`: E41, E43 and E44 results, read only through the results registry (the R6-058
# bridge), folded into card-results files, the metric cards re-rendered by the shipped renderer
# (`midigenesis_ws studio metrics card --all`) and the validity summary written. Contract:
# specs/807-*/contracts/validity-command.md.
VALIDITY_SCHEMA = "mg.r6.validity/1"
VALIDITY_INDEX_SCHEMA = "mg.r6.validity_index/1"
CARD_RESULTS_SCHEMA = "midigenesis.r6.metric_card_results.v1"
VALIDITY_DIR = RESULTS + "/validity"
METRIC_CARDS = "docs/lab/engineering/rounds/round6/metric-cards"
VALIDITY_SUMMARY = "docs/lab/engineering/rounds/round6/validity-summary.md"
VALIDITY_SOURCES = {"E41": "pairs.json", "E43": "metrics.json", "E44": "matrix.json"}
SUPPORT_RANK = {"not_supported": 0, "undetermined": 1, "supported": 2}  # worst case first (E43 metric in two constructs)


def card_render(root: Path, studio: Path, files=(), markdown=None) -> dict:
    """One call of the shipped renderer; its `result` ({count, cards[, pages]}). Refusal -> exit 5 naming it."""
    cmd = [str(studio), "studio", "metrics", "card", "--all"]
    if files:
        cmd += ["--results", ",".join(files)]
    if markdown:
        cmd += ["--markdown", markdown, "--overwrite"]
    try:
        r = subprocess.run(cmd + ["--json"], cwd=str(root), capture_output=True, text=True, timeout=600,
                           env=dict(os.environ, QT_QPA_PLATFORM="offscreen"))
        doc = json.loads(r.stdout)
    except (OSError, ValueError, subprocess.TimeoutExpired) as e:
        raise Fail(EXIT_IO, f"card renderer {Path(studio).name} failed: {e}")
    if not doc.get("ok"):
        raise Fail(EXIT_VALIDATION, f"card renderer refused: {(doc.get('error') or {}).get('message')}")
    return doc["result"]


def support(verdict, estimate=None, interval=None) -> dict:
    out = {"verdict": verdict}
    if isinstance(estimate, (int, float)) and not isinstance(estimate, bool) and math.isfinite(estimate):
        out["estimate"] = estimate
    if (isinstance(interval, list) and len(interval) == 2 and all(isinstance(x, (int, float)) and math.isfinite(x)
                                                                    for x in interval) and interval[0] <= interval[1]):
        out["interval"] = list(interval)
    return out


def fold_e41(res, side):
    """pairs.json: held -> holds, violated -> fails; every other state stays untested (FR-003, Research R3)."""
    rows = {}
    for p in side or []:
        word = {"held": "holds", "violated": "fails"}.get(p.get("state"))
        if word:
            rows.setdefault(p["metric"], {"metric": p["metric"], "relations": {}})["relations"][p["relation"]] = word
    return rows


def fold_e43(res, side):
    """metrics.json stratum H, control rows dropped: monotonicity from the row verdict (holds -> supported, fails ->
    not_supported, else undetermined; median song rho with its interval), known groups from the AUC interval (lower bound
    above 0.5 -> supported, upper bound at or below 0.5 -> not_supported, else undetermined); a metric of two constructs
    takes its worst row. A not_estimable result, or one without metric rows, marks every mapped metric undetermined
    (FR-006, never supported)."""
    rows = {}
    if res.get("outcome") == "not_estimable" or not side:
        cmap = (res.get("secondary") or {}).get("construct_map") or {}
        metrics = sorted({m for ms in cmap.values() for m, _ in ms} |
                         {r["metric"] for r in side or [] if not r.get("control")})
        return {m: {"metric": m, "known_groups": support("undetermined"), "monotonicity": support("undetermined")}
                for m in metrics}
    for r in side:
        if r.get("stratum") != "H" or r.get("control"):
            continue
        mono = support({"holds": "supported", "fails": "not_supported"}.get(r.get("verdict"), "undetermined"),
                       r.get("median_song_rho"), r.get("median_interval"))
        auc = r.get("auc") or {}
        iv = auc.get("interval") or [None, None]
        kv = ("supported" if isinstance(iv[0], (int, float)) and iv[0] > 0.5 else
              "not_supported" if isinstance(iv[1], (int, float)) and iv[1] <= 0.5 else "undetermined")
        kg = support(kv, auc.get("estimate"), iv)
        old = rows.get(r["metric"])
        if old:
            for k, v in (("known_groups", kg), ("monotonicity", mono)):
                if SUPPORT_RANK[v["verdict"]] < SUPPORT_RANK[old[k]["verdict"]]:
                    old[k] = v
        else:
            rows[r["metric"]] = {"metric": r["metric"], "known_groups": kg, "monotonicity": mono}
    return rows


def fold_e44(res, side):
    """matrix.json (the primary block, no control column): cluster label = the cluster's alphabetically first metric;
    a metric in no multi-metric cluster gets cluster `none` and no partners."""
    if not side:
        return {}
    names = side["metrics"]
    rho = [[float("nan") if v is None else v for v in row] for row in side["rho"]]
    ix = {m: i for i, m in enumerate(names)}
    rows = {}
    for c in stats.clusters_at(names, rho):
        for m in c:
            partners = [{"metric": o, "rho": round(rho[ix[m]][ix[o]], 6)} for o in c
                        if o != m and math.isfinite(rho[ix[m]][ix[o]])] if len(c) > 1 else []
            rows[m] = {"metric": m, "redundancy": {"cluster": c[0] if len(c) > 1 else "none", "partners": partners}}
    return rows


FOLDERS = {"E41": fold_e41, "E43": fold_e43, "E44": fold_e44}


def validity_fold(root: Path, studio: Path) -> dict:
    """Write results/validity/ (card-results files and index.json), the cards and the summary; the JSON summary."""
    reg = results_build(root)
    rows = {r["id"]: r for r in reg["entries"]}
    frozen, _ = freeze.load(root)
    known = {c["id"] for c in card_render(root, studio)["cards"]}
    out = root / VALIDITY_DIR
    out.mkdir(parents=True, exist_ok=True)
    for old in out.glob("E-*.json"):
        old.unlink()
    index = {"schema": VALIDITY_INDEX_SCHEMA, "files": [], "refused": [], "not_run": [], "entries": []}
    for eid, side_name in VALIDITY_SOURCES.items():
        e, row = frozen.get(eid), rows.get(eid) or {}
        folder = root / RESULTS / f"E-{e.number}" if e else None
        res = read_json(folder / "result.json") if folder else None
        if e is not None and res is None:
            index["not_run"].append(eid)
            index["entries"].append({"entry": eid, "state": "not run"})
            continue
        why = "not in the experiments file" if e is None else None
        res = res or {}
        disk = sha256_file(folder / "result.json") if folder else None
        problems = [p for p in reg["problems"] if p.startswith(f"{eid}:") or (e and p.startswith(f"E-{e.number}:"))]
        if why is None and problems:
            why = "results registry: " + "; ".join(problems)
        elif why is None and row.get("result_sha256") != disk:
            why = f"result.json sha256 {disk} differs from the registry's {row.get('result_sha256')}"
        side_path = folder / side_name if folder else None
        side = read_json(side_path) if why is None and side_path.is_file() else None
        folded = {}
        if why is None:
            try:
                folded = FOLDERS[eid](res, side)
            except (KeyError, TypeError, ValueError, AttributeError, IndexError) as ex:
                why = f"{side_name} malformed ({type(ex).__name__}: {ex})"
        unknown = sorted({m for r in folded.values() for m in [r["metric"]] +
                          [p["metric"] for p in (r.get("redundancy") or {}).get("partners", [])]} - known)
        if why is None and unknown:
            why = f"metric not in the metric registry: {', '.join(unknown)}"
        if why is not None:
            index["refused"].append({"entry": eid, "reason": why})
            index["entries"].append({"entry": eid, "state": "refused", "outcome": res.get("outcome"), "reason": why})
            continue
        doc = {"schema": CARD_RESULTS_SCHEMA, "entry": f"E-{e.number}", "entry_hash": e.sha256,
               "metrics": [folded[m] for m in sorted(folded)]}
        rel = f"{VALIDITY_DIR}/E-{e.number}.json"
        data = (json.dumps(doc, indent=1, sort_keys=True) + "\n").encode("utf-8")
        atomic_write(root / rel, data)
        index["files"].append({"file": rel, "sha256": sha256(data), "entry": eid,
                               "source_result": f"{RESULTS}/E-{e.number}/result.json", "source_result_sha256": disk,
                               "source_side": f"{RESULTS}/E-{e.number}/{side_name}" if side is not None else None,
                               "source_side_sha256": sha256_file(side_path) if side is not None else None})
        prim = res.get("primary") or {}
        index["entries"].append({"entry": eid, "state": "folded", "outcome": res.get("outcome"), "file": rel,
                                 "reason": res.get("reason"), "metrics": len(folded),
                                 "effective_number": {k: prim.get(k) for k in ("estimate", "interval")}
                                 if eid == "E44" else None})
    files = [f["file"] for f in index["files"]]
    atomic_write(out / "index.json", (json.dumps(index, indent=1, sort_keys=True) + "\n").encode("utf-8"))
    (root / METRIC_CARDS).mkdir(parents=True, exist_ok=True)
    cards = card_render(root, studio, files, METRIC_CARDS)["cards"]
    atomic_write(root / VALIDITY_SUMMARY, validity_summary_md(cards, index).encode("utf-8"))
    return {"schema": VALIDITY_SCHEMA, "outcome": "complete", "folded": [f["entry"] for f in index["files"]],
            "refused": index["refused"], "not_run": index["not_run"], "counts": card_counts(cards)}


def card_counts(cards) -> dict:
    """failing (relation fails, known groups / monotonicity not_supported), redundant (a cluster other than none),
    undetermined, untested (every untested field)."""
    n = {"failing": 0, "redundant": 0, "undetermined": 0, "untested": 0}
    for c in cards:
        r = c["results"]
        for v in [x["verdict"] for x in r["relations"].values()] + [r["known_groups"]["verdict"],
                                                                      r["monotonicity"]["verdict"]]:
            n["failing"] += v in ("fails", "not_supported")
            n["undetermined"] += v == "undetermined"
            n["untested"] += v == "untested"
        red = r["redundancy"]
        n["untested"] += red["verdict"] == "untested"
        n["redundant"] += red["verdict"] != "untested" and red.get("cluster") != "none"
    return n


def counts_line(n) -> str:
    return (f"Counts: failing {n['failing']}, redundant {n['redundant']}, undetermined {n['undetermined']}, "
            f"untested {n['untested']}.")


def validity_summary_md(cards, index) -> str:
    src = {f["file"]: f for f in index["files"]}

    def cite(v):
        f = (v.get("citation") or {}).get("file")
        return f"`{f}` | `{src[f]['source_result'] if f in src else '-'}`"

    lines = ["# Round 6 validity summary", "",
             "Written by `python -I scripts/experiments/evidence.py validity write` (MG-807) from the E41, E43 and E44 "
             "results read through the results registry; the metric cards in metric-cards/ are rendered from the same "
             "card-results files. Do not edit. Null, contrary and not-estimable results are listed like supporting ones; "
             "metric values are diagnostic, not quality.", "", counts_line(card_counts(cards)), "",
             "## Entries", "", "| entry | state | outcome | card-results file | reason |", "|---|---|---|---|---|"]
    for e in index["entries"]:
        lines.append(f"| {e['entry']} | {e['state']} | {e.get('outcome') or '-'} | "
                     f"{('`' + e['file'] + '`') if e.get('file') else '-'} | {_cell(e.get('reason') or '-')} |")
    fail, und, red = [], [], {}
    for c in cards:
        r = c["results"]
        fields = [(f"relation {k}", v) for k, v in sorted(r["relations"].items())] + \
                 [("known groups", r["known_groups"]), ("monotonicity", r["monotonicity"])]
        for name, v in fields:
            extra = "".join(f", {k} {_cell(v[k])}" for k in ("estimate", "interval") if k in v)
            if v["verdict"] in ("fails", "not_supported"):
                fail.append(f"| `{c['id']}` | {name} | {v['verdict']}{extra} | {cite(v)} |")
            elif v["verdict"] == "undetermined":
                und.append(f"| `{c['id']}` | {name} | undetermined{extra} | {cite(v)} |")
        if r["redundancy"]["verdict"] != "untested" and r["redundancy"].get("cluster") != "none":
            red.setdefault(r["redundancy"]["cluster"], []).append((c["id"], r["redundancy"]))
    head = ["| metric | field | verdict | card-results file | source result |", "|---|---|---|---|---|"]
    lines += ["", "## Failing relations and unsupported validity results", ""] + head + (fail or ["| - | - | - | - | - |"])
    lines += ["", "## Undetermined results", ""] + head + (und or ["| - | - | - | - | - |"])
    lines += ["", "## Redundancy clusters", "", "| cluster | metrics | card-results file | source result |",
              "|---|---|---|---|"]
    for k in sorted(red):
        lines.append(f"| `{k}` | {', '.join('`' + m + '`' for m, _ in red[k])} | {cite(red[k][0][1])} |")
    if not red:
        lines.append("| - | - | - | - |")
    unt = {"relations": 0, "known groups": 0, "monotonicity": 0, "redundancy": 0}
    for c in cards:
        r = c["results"]
        unt["relations"] += sum(v["verdict"] == "untested" for v in r["relations"].values())
        unt["known groups"] += r["known_groups"]["verdict"] == "untested"
        unt["monotonicity"] += r["monotonicity"]["verdict"] == "untested"
        unt["redundancy"] += r["redundancy"]["verdict"] == "untested"
    lines += ["", "## Untested fields", "", "| field | untested |", "|---|---|"] + \
        [f"| {k} | {v} |" for k, v in unt.items()]
    e44 = next((e for e in index["entries"] if e["entry"] == "E44"), {})
    p = e44.get("effective_number") or {}
    lines += ["", "## Effective number of metrics (E44)", ""]
    if e44.get("state") == "folded" and p.get("estimate") is not None:
        lines.append(f"Participation ratio {_cell(p['estimate'])}, interval [{_cell(p.get('interval'))}] "
                     f"({e44.get('outcome')}; `{RESULTS}/E-44/result.json`).")
    else:
        st = e44.get("state", "not run")
        lines.append("not run." if st == "not run" else f"not available ({st}; {e44.get('outcome') or '-'}).")
    return "\n".join(lines) + "\n"


def index_counts(text: str) -> dict:
    """The four counts re-derived from the committed metric-cards/index.md table."""
    n = {"failing": 0, "redundant": 0, "undetermined": 0, "untested": 0}
    for ln in text.replace("\r\n", "\n").split("\n"):
        cells = [c.strip() for c in ln.strip().strip("|").split(" | ")]
        if not ln.startswith("| [`") or len(cells) != 7:
            continue
        _h, f, u = (int(x) for x in cells[3].split(" / "))
        kg, mono, red = cells[4], cells[5], cells[6]
        n["failing"] += f + (kg == "not_supported") + (mono == "not_supported")
        n["undetermined"] += (kg == "undetermined") + (mono == "undetermined")
        n["untested"] += u + (kg == "untested") + (mono == "untested") + (red == "untested")
        n["redundant"] += red.startswith("cluster ") and red != "cluster none"
    return n


def validity_summary_check(root: Path) -> dict:
    idx, summ = root / METRIC_CARDS / "index.md", root / VALIDITY_SUMMARY
    if not idx.is_file() or not summ.is_file():
        raise Fail(EXIT_IO, f"{METRIC_CARDS}/index.md or {VALIDITY_SUMMARY} missing")
    n = index_counts(idx.read_text(encoding="utf-8"))
    ok = counts_line(n) in summ.read_text(encoding="utf-8").replace("\r\n", "\n").split("\n")
    return {"schema": VALIDITY_SCHEMA, "outcome": "ok" if ok else "stale", "counts": n,
            "findings": [] if ok else [f"{VALIDITY_SUMMARY} does not state `{counts_line(n)}`"]}


def validity_check(root: Path, studio: Path) -> dict:
    """The citation chain link by link, then a fresh rendering compared byte for byte with the committed pages."""
    broken, stale = [], []
    index = read_json(root / VALIDITY_DIR / "index.json")
    if not isinstance(index, dict) or index.get("schema") != VALIDITY_INDEX_SCHEMA:
        raise Fail(EXIT_IO, f"{VALIDITY_DIR}/index.json missing or not {VALIDITY_INDEX_SCHEMA}")
    reg = {r["id"]: r for r in results_build(root)["entries"]}
    files = {}
    for f in index.get("files", []):
        got = sha256_file(root / f["file"])
        if got != f["sha256"]:
            broken.append(f"{f['entry']}: {f['file']} sha256 {got} differs from the index's {f['sha256']}")
        src = sha256_file(root / f["source_result"])
        if src != f["source_result_sha256"]:
            broken.append(f"{f['entry']}: {f['source_result']} sha256 {src} differs from the folded "
                          f"{f['source_result_sha256']}")
        elif reg.get(f["entry"], {}).get("result_sha256") != f["source_result_sha256"]:
            broken.append(f"{f['entry']}: the registry's result_sha256 {reg.get(f['entry'], {}).get('result_sha256')} "
                          f"differs from the folded {f['source_result_sha256']}")
        if f.get("source_side") and sha256_file(root / f["source_side"]) != f.get("source_side_sha256"):
            broken.append(f"{f['entry']}: {f['source_side']} changed since the fold")
        files[f["file"]] = f["sha256"]
    tmp = root / "out" / f"validity-check-{os.getpid()}"
    tmp.mkdir(parents=True, exist_ok=True)
    try:
        cards = card_render(root, studio, list(files), tmp.relative_to(root).as_posix())["cards"]
        for c in cards:
            r = c["results"]
            for name, v in [(f"relations/{k}", x) for k, x in r["relations"].items()] + \
                    [("known_groups", r["known_groups"]), ("monotonicity", r["monotonicity"]),
                     ("redundancy", r["redundancy"])]:
                cit = v.get("citation") or {}
                if v["verdict"] != "untested" and files.get(cit.get("file")) != cit.get("sha256"):
                    broken.append(f"{c['id']}/{name}: cites {cit.get('file')} outside the fold index")
        for p in sorted(tmp.glob("*.md")):
            mine = root / METRIC_CARDS / p.name
            if not mine.is_file() or mine.read_bytes().replace(b"\r\n", b"\n") != p.read_bytes().replace(b"\r\n", b"\n"):
                stale.append(f"{METRIC_CARDS}/{p.name} differs from its regeneration")
        extra = {p.name for p in (root / METRIC_CARDS).glob("*.md")} - {p.name for p in tmp.glob("*.md")}
        stale += [f"{METRIC_CARDS}/{n} is not a rendered page" for n in sorted(extra)]
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    summ = validity_summary_check(root)
    stale += summ["findings"]
    return {"schema": VALIDITY_SCHEMA, "outcome": "broken" if broken else "stale" if stale else "ok",
            "broken": broken, "stale": stale, "counts": summ["counts"]}


def validity_plant(root: Path, eid: str, outcome: str, side, primary=None, reason=None, secondary=None):
    """A planted result folder recorded through the results registry (self-test only)."""
    e = freeze.load(root)[0][eid]
    d = root / RESULTS / f"E-{e.number}"
    d.mkdir(parents=True, exist_ok=True)
    res = {"entry": eid, "entry_sha256": e.sha256, "weight": e.weight, "family": e.family, "outcome": outcome,
           "primary": primary or {}, "reason": reason, "secondary": secondary or {}}
    (d / "result.json").write_text(json.dumps(res, indent=1, sort_keys=True) + "\n", encoding="utf-8")
    (d / "manifest.json").write_text(json.dumps({"entry": eid, "outcome": outcome}) + "\n", encoding="utf-8")
    for old in d.glob("*s.json"):
        if old.name in VALIDITY_SOURCES.values():
            old.unlink()
    if side is not None:
        (d / VALIDITY_SOURCES[eid]).write_text(json.dumps(side, indent=1, sort_keys=True), encoding="utf-8")


def validity_self_test(studio: Path) -> list:
    """US1-US3 and the four planted breaks of SC-004 on a temporary root; the failure list (empty = pass)."""
    fails = []

    def expect(ok, what):
        if not ok:
            fails.append(what)

    repo = Path(__file__).resolve().parents[2]
    with tempfile.TemporaryDirectory(prefix="mg807-") as td:
        root = Path(td) / "root"
        (root / freeze.EXPERIMENTS).parent.mkdir(parents=True)
        shutil.copyfile(repo / freeze.EXPERIMENTS, root / freeze.EXPERIMENTS)
        shutil.copytree(repo / METRIC_CARDS, root / METRIC_CARDS)
        paper = root / "docs/lab/paper/manuscript.md"
        paper.parent.mkdir(parents=True)
        paper.write_text("planted\n", encoding="utf-8")
        ids = [c["id"] for c in card_render(root, studio)["cards"]]
        a, b, c3, d4, e5 = ids[:5]
        doc = validity_fold(root, studio)
        expect(doc["not_run"] == ["E41", "E43", "E44"] and doc["counts"]["failing"] == 0,
               f"no-result state: {doc['not_run']} {doc['counts']}")
        expect("not run" in (root / VALIDITY_SUMMARY).read_text(encoding="utf-8"), "E44 not run in the summary")
        validity_plant(root, "E41", "contrary", [
            {"metric": a, "relation": "transpose", "state": "held"},
            {"metric": a, "relation": "tempo_scale", "state": "violated"},
            {"metric": b, "relation": "transpose", "state": "unchecked"},
            {"metric": b, "relation": "track_reorder", "state": "outside"}], reason="planted contrary")
        validity_plant(root, "E43", "not_estimable", None, reason="planted: holdout not verified",
                       secondary={"construct_map": {"planted": [[c3, 1]]}})
        validity_plant(root, "E44", "support", {"metrics": [a, d4, e5], "n": 24,
                                                "rho": [[1, 0.95, 0.1], [0.95, 1, 0.2], [0.1, 0.2, 1]]},
                       primary={"estimate": 2.4, "interval": [2.1, 2.7]})
        doc = validity_fold(root, studio)
        expect(doc["folded"] == ["E41", "E43", "E44"], f"folded {doc}")
        chk = validity_check(root, studio)
        expect(chk["outcome"] == "ok", f"US1/AC1 every cited field chains to the registry: {chk}")
        files = [f["file"] for f in read_json(root / VALIDITY_DIR / "index.json")["files"]]
        cards = {x["id"]: x["results"] for x in card_render(root, studio, files)["cards"]}
        expect(cards[a]["relations"]["transpose"]["verdict"] == "holds" and
               cards[a]["relations"]["tempo_scale"]["verdict"] == "fails" and
               cards[b]["relations"]["transpose"]["verdict"] == "untested", "FR-003 E41 mapping")
        expect(cards[c3]["known_groups"]["verdict"] == "undetermined" and
               cards[c3]["monotonicity"]["verdict"] == "undetermined" and cards[c3]["monotonicity"].get("citation"),
               f"US3/AC1 not_estimable E43 -> undetermined with citation: {cards[c3]}")
        expect(cards[a]["redundancy"].get("cluster") == min(a, d4) and cards[e5]["redundancy"].get("cluster") == "none",
               f"FR-003 E44 clusters: {cards[a]['redundancy']} {cards[e5]['redundancy']}")
        summ = (root / VALIDITY_SUMMARY).read_text(encoding="utf-8")
        expect("| E41 | folded | contrary |" in summ, "US2/AC2 a contrary result listed like a passing one")
        expect("Participation ratio 2.4, interval [2.1, 2.7]" in summ and "E-44/result.json" in summ,
               "US2/AC3 effective number with interval and file")
        expect(f"`{c3}` | known groups | undetermined" in summ, "US3 undetermined listed in the summary")
        sc = validity_summary_check(root)
        expect(sc["outcome"] == "ok" and sc["counts"] == doc["counts"] and sc["counts"]["failing"] == 1 and
               sc["counts"]["redundant"] == 2 and sc["counts"]["undetermined"] == 2,
               f"SC-003 summary counts equal card counts: {sc} {doc['counts']}")
        res41 = root / RESULTS / "E-41" / "result.json"
        saved = res41.read_bytes()
        res41.write_bytes(saved.replace(b"planted contrary", b"edited by hand"))
        chk = validity_check(root, studio)
        expect(chk["outcome"] == "broken" and any("E41" in x and "result.json" in x and "differs" in x
                                                  for x in chk["broken"]),
               f"US1/AC3 an edited result breaks the chain naming entry, file and hashes: {chk['broken']}")
        res41.write_bytes(saved)
        page = root / METRIC_CARDS / f"{a}.md"
        kept = page.read_bytes()
        page.write_bytes(kept.replace(b"| holds |", b"| fails |", 1))
        chk = validity_check(root, studio)
        expect(chk["outcome"] == "stale" and any(f"{a}.md" in x for x in chk["stale"]),
               f"US1/AC4 a hand-edited card differs from its regeneration: {chk['stale']}")
        page.write_bytes(kept)
        summ_p = root / VALIDITY_SUMMARY
        sk = summ_p.read_bytes()
        summ_p.write_bytes(sk.replace(b"Counts: failing 1,", b"Counts: failing 0,"))
        expect(validity_summary_check(root)["outcome"] == "stale", "SC-004 a stale summary is reported")
        summ_p.write_bytes(sk)
        validity_plant(root, "E41", "null", [{"metric": a, "relation": "transpose", "state": "held"}], reason="planted null")
        validity_fold(root, studio)
        expect("| E41 | folded | null |" in (root / VALIDITY_SUMMARY).read_text(encoding="utf-8"),
               "US3 a null E41 result listed in the Entries table like a supporting one")
        validity_plant(root, "E44", "support", {"metrics": [a, d4], "rho": "not a matrix"},
                       primary={"estimate": 2.4, "interval": [2.1, 2.7]})
        doc = validity_fold(root, studio)
        expect(any(r["entry"] == "E44" and "matrix.json malformed" in r["reason"] for r in doc["refused"]),
               f"FR-001 a malformed side file refuses the entry naming the file: {doc['refused']}")
        validity_plant(root, "E44", "support", {"metrics": [a, d4, e5], "n": 24,
                                                "rho": [[1, 0.95, 0.1], [0.95, 1, 0.2], [0.1, 0.2, 1]]},
                       primary={"estimate": 2.4, "interval": [2.1, 2.7]})
        validity_plant(root, "E41", "support", [{"metric": "no.such_metric", "relation": "transpose", "state": "held"}])
        doc = validity_fold(root, studio)
        expect(any(r["entry"] == "E41" and "no.such_metric" in r["reason"] for r in doc["refused"]),
               f"SC-004 an unregistered metric refuses the file naming it: {doc['refused']}")
        files = [f["file"] for f in read_json(root / VALIDITY_DIR / "index.json")["files"]]
        cards = {x["id"]: x["results"] for x in card_render(root, studio, files)["cards"]}
        expect(cards[a]["relations"]["transpose"]["verdict"] == "untested", "US1/AC2 a refused entry leaves untested")
        expect(validity_check(root, studio)["outcome"] == "ok", "the refused state still chains")
        expect(paper.read_text(encoding="utf-8") == "planted\n", "FR-008 docs/lab/paper/ unchanged")
    return fails


def validity_main(args) -> int:
    """`evidence.py validity write|check|summary-check|test [--studio EXE] [--root DIR]` (MG-807)."""
    ap = argparse.ArgumentParser(prog="evidence.py validity")
    ap.add_argument("action", choices=("write", "check", "summary-check", "test"))
    ap.add_argument("--studio")
    ap.add_argument("--root")
    try:
        a = ap.parse_args(args)
    except SystemExit as e:
        return EXIT_OK if e.code == 0 else EXIT_USAGE
    root = Path(a.root).resolve() if a.root else Path(__file__).resolve().parents[2]
    try:
        if a.action != "summary-check" and not a.studio:
            raise Fail(EXIT_USAGE, f"validity {a.action} needs --studio <midigenesis_ws>")
        studio = Path(a.studio).resolve() if a.studio else None
        if studio is not None and not studio.is_file():
            raise Fail(EXIT_IO, f"studio program {studio.name} missing")
        if a.action == "write":
            print(dumps(validity_fold(root, studio)), end="")
        elif a.action == "check":
            doc = validity_check(root, studio)
            print(dumps(doc), end="")
            if doc["outcome"] == "ok":
                print("r6_validity_cards_cite_results: OK")
        elif a.action == "summary-check":
            doc = validity_summary_check(root)
            print(dumps(doc), end="")
            n = doc["counts"]
            if doc["outcome"] == "ok":
                print(f"r6_validity_summary: OK (failing {n['failing']}, redundant {n['redundant']}, undetermined "
                      f"{n['undetermined']}, untested {n['untested']})")
        else:
            fails = validity_self_test(studio)
            for f in fails:
                print(f"FAIL {f}")
            doc = validity_check(root, studio)  # the committed state chains and is current too
            for x in doc["broken"] + doc["stale"]:
                print(f"FAIL committed: {x}")
            print("r6_validity_cards_cite_results: OK" if not fails and doc["outcome"] == "ok" else
                  f"r6_validity_cards_cite_results: FAILED ({len(fails)} self-test, committed {doc['outcome']})")
        return EXIT_OK
    except Fail as f:
        print(f"error: {f}", file=sys.stderr)
        return f.code


# ------------------------------------------------------------------------------- evidence build freeze (MG-769)
BUILD_SCHEMA = "midigenesis.r6.evidence_build.v1"
PRECONDITIONS = "docs/lab/engineering/rounds/round6/evidence-build-preconditions.json"
PRECONDITIONS_SCHEMA = "midigenesis.r6.evidence_build_preconditions.v1"
PARSER_INPUTS = "docs/lab/engineering/rounds/round6/parser-inputs.json"
PARSER_KEYS = ("prompt_key_parser_fix", "prompt_tempo_parser_fix")
LEDGER = ".autonomy/ledger.json"
HOLDOUT_HASH_FILE = "tests/fixtures/r6/holdout/sealed.sha256"   # the committed hash file only, never the sealed set
EVIDENCE_ROOT = "out/r6-evidence"
REHEARSAL_ROOT = "out/r6-evidence-rehearsal"   # --rehearse builds here; never a record
FREEZE_ID = "MG-769"
SHA_NOTE = ("binary sha256 values are informational only: MSVC binaries embed paths and link timestamps; builds are "
            "matched on source commit, build type, /fp mode, Qt flag and compiler")
STEP_LIMIT = 3 * 3600   # seconds per configure or build step
# name -> (configure preset, named as, extra environment flags, CLIs)
FREEZE_CONFIGS = {
    "release": ("windows-msvc", "windows-msvc-release", "",
                ("midigenesis", "midigenesis_ws", "midigenesis_ws_mcp", "midigenesis_studio_core")),
    "core-release": ("windows-msvc-core", "windows-msvc-core-release", "", ("midigenesis", "midigenesis_studio_core")),
    "fp-fast-probe": ("windows-msvc", "windows-msvc-release with /fp:fast", "CXXFLAGS=/fp:fast",
                      ("midigenesis", "midigenesis_ws", "midigenesis_ws_mcp", "midigenesis_studio_core")),
}
CONFIG_FIELDS = ("preset", "named_as", "configure_command", "build_command", "extra_flags", "compile_flags",
                 "build_type", "fp_mode", "qt", "compiler", "engine_version", "clis", "bin_dir", "build_tree",
                 "binary_sha256")
RECORD_FIELDS = ("schema", "feature", "source_commit", "recorded_utc", "bin_root", "source_worktree", "fixture_set",
                 "fixture_set_sha256", "holdout_hash_file", "parser_inputs", "checked", "supersedes",
                 "binary_sha256_note", "configurations")
SLASH_PATH = re.compile(r"(?:^|\s)/[^/\s]+/")   # a leading-slash path (/x/y), not a compiler flag (/O2, /fp:fast)
HEX40 = re.compile(r"[0-9a-f]{40}")


def build_input(path: str) -> bool:
    """A file the evidence binaries are built from (ledger acceptance): src/, include/, cmake/, CMakePresets.json and
    any CMakeLists.txt outside tests/."""
    return (path.startswith(("src/", "include/", "cmake/")) or path == "CMakePresets.json"
            or (path.rsplit("/", 1)[-1] == "CMakeLists.txt" and not path.startswith("tests/")))


def git_run(root: Path, *args, timeout=120):
    try:
        return subprocess.run(["git", "-C", str(root), *args], capture_output=True, timeout=timeout)
    except (OSError, subprocess.TimeoutExpired) as e:
        raise Fail(EXIT_IO, f"git {args[0]} could not run: {type(e).__name__}")


def resolve(root: Path, rev: str):
    p = git_run(root, "rev-parse", "--verify", "--quiet", f"{rev}^{{commit}}")
    return p.stdout.decode().strip() if p.returncode == 0 else None


def is_ancestor(root: Path, a: str, b: str) -> bool:
    return git_run(root, "merge-base", "--is-ancestor", a, b).returncode == 0


def show(root: Path, commit: str, rel: str):
    """Bytes of a file at a commit, or None."""
    p = git_run(root, "show", f"{commit}:{rel}")
    return p.stdout if p.returncode == 0 else None


def show_json(root: Path, commit: str, rel: str):
    raw = show(root, commit, rel)
    if raw is None:
        return None
    try:
        return json.loads(raw.decode("utf-8"))
    except ValueError:
        raise Fail(EXIT_VALIDATION, f"{rel} at {commit[:12]} is not valid JSON")


def main_checkout(root: Path) -> Path:
    """The main checkout of the repository `root` belongs to (the parent of the common git dir)."""
    p = git_run(root, "rev-parse", "--path-format=absolute", "--git-common-dir")
    if p.returncode != 0:
        raise Fail(EXIT_IO, "not a git checkout")
    return Path(p.stdout.decode().strip()).parent


def required_ids(ledger, preconditions) -> list:
    """The full MG-769 predecessor list of the ledger plus the later freeze-precondition ids."""
    if not isinstance(ledger, dict) or not isinstance(ledger.get("features"), list):
        raise Fail(EXIT_VALIDATION, "ledger without a features list")
    me = next((f for f in ledger["features"] if isinstance(f, dict) and f.get("id") == FREEZE_ID), None)
    if me is None or not isinstance(me.get("predecessors"), list):
        raise Fail(EXIT_VALIDATION, f"ledger has no {FREEZE_ID} entry with predecessors")
    later = [i.get("id") for i in (preconditions or {}).get("ids") or [] if isinstance(i, dict)]
    return sorted(set(me["predecessors"]) | set(later))


def check_ids(root: Path, ledger, ids, commit: str):
    """(checked rows, problems): each id passed (or not_applicable without a revision) with a gated revision that is an
    ancestor of `commit`."""
    feats = {f.get("id"): f for f in ledger["features"] if isinstance(f, dict)}
    rows, problems, seen = [], [], {}

    def verdict(rev):   # (known, ancestor), once per revision: many features share one gated revision
        if rev not in seen:
            known = bool(resolve(root, rev))
            seen[rev] = (known, known and is_ancestor(root, rev, commit))
        return seen[rev]

    for fid in ids:
        f = feats.get(fid)
        if f is None:
            problems.append(f"{fid}: not in the ledger (open)")
            continue
        state, rev = f.get("state"), f.get("source_revision")
        if state == "not_applicable" and not rev:
            rows.append({"id": fid, "state": state, "revision": None})
        elif state not in ("pass", "not_applicable"):
            problems.append(f"{fid}: state {state}")
        elif not rev:
            problems.append(f"{fid}: {state} without a source_revision")
        elif not verdict(rev)[0]:
            problems.append(f"{fid}: source_revision {rev} not in the history")
        elif not verdict(rev)[1]:
            problems.append(f"{fid}: source_revision {rev[:12]} is not an ancestor of {commit[:12]}")
        else:
            rows.append({"id": fid, "state": state, "revision": rev})
    return rows, problems


def parser_problems(root: Path, doc, commit: str) -> list:
    if not isinstance(doc, dict):
        return [f"{PARSER_INPUTS} missing"]
    out = []
    for key in PARSER_KEYS:
        d = doc.get(key) if isinstance(doc.get(key), dict) else {}
        branch = d.get("branch") or key
        if d.get("decision") == "merged":
            mc = d.get("merge_commit")
            if not mc or not resolve(root, mc) or not is_ancestor(root, mc, commit):
                out.append(f"{key} ({branch}): merged but merge_commit {mc} is not an ancestor of {commit[:12]}")
        elif d.get("decision") == "excluded":
            if not d.get("commit_checked"):
                out.append(f"{key} ({branch}): excluded without commit_checked")
        else:
            out.append(f"{key} ({branch}): decision {d.get('decision')!r} is neither merged nor excluded")
    return out


def parser_record(doc) -> dict:
    return {k: {f: doc[k].get(f) for f in ("decision", "merge_commit", "commit_checked")} for k in PARSER_KEYS}


def freeze_preconditions(root: Path, commit: str) -> dict:
    """The freeze verdict before anything is built (plan Design 1); everything is read at the freeze commit."""
    if not is_ancestor(root, commit, "main"):
        return {"outcome": "refused_commit_not_on_main", "problems": [f"{commit} is neither main nor an ancestor of it"]}
    ledger = show_json(root, commit, LEDGER)
    if ledger is None:
        raise Fail(EXIT_IO, f"{LEDGER} missing at {commit[:12]}")
    pre = show_json(root, commit, PRECONDITIONS)
    problems = [] if isinstance(pre, dict) and pre.get("schema") == PRECONDITIONS_SCHEMA else \
        [f"{PRECONDITIONS} missing or not {PRECONDITIONS_SCHEMA} at {commit[:12]}"]
    rows, open_ids = check_ids(root, ledger, required_ids(ledger, pre), commit)
    if problems or open_ids:
        return {"outcome": "refused_preconditions", "problems": problems + open_ids}
    parser = show_json(root, commit, PARSER_INPUTS)
    bad = parser_problems(root, parser, commit)
    if bad:
        return {"outcome": "refused_parser_inputs", "problems": bad}
    return {"outcome": "preconditions_ok", "problems": [], "checked": rows, "parser_inputs": parser_record(parser)}


def cache_flags(tree: Path) -> str:
    vals = {}
    try:
        for ln in (tree / "CMakeCache.txt").read_text(encoding="utf-8", errors="replace").splitlines():
            for key in ("CMAKE_CXX_FLAGS", "CMAKE_CXX_FLAGS_RELEASE"):
                if ln.startswith(key + ":"):
                    vals[key] = ln.split("=", 1)[1].strip()
    except OSError:
        pass
    return " ".join(v for v in (vals.get("CMAKE_CXX_FLAGS"), vals.get("CMAKE_CXX_FLAGS_RELEASE")) if v)


def config_record(name: str, bin_root: Path, commit: str, tree: Path = None, rel_root=EVIDENCE_ROOT,
                  dir_name=None):
    """(configuration entry, problems) from the binaries in bin_root/<name> (their own --version --json) and the
    tree's CMakeCache.txt; all paths relative to the main checkout."""
    preset, named_as, extra, clis = FREEZE_CONFIGS[name]
    folder, tree = bin_root / name, tree or bin_root / "trees" / name
    rel = f"{rel_root}/{dir_name or commit}"
    docs, sums, problems = {}, {}, []
    for cli in clis:
        p = RX.exe(folder, cli)
        doc, detail = RX.version_json(p) if p.is_file() else (None, "missing")
        if doc is None:
            problems.append(f"{name}: {cli} --version --json {detail}")
            continue
        docs[cli], sums[cli] = doc, sha256(p.read_bytes())
    fields = ("sourceCommit", "buildType", "fpMode", "qt", "compiler", "engineVersion")
    seen = {tuple(d.get(k) for k in fields) for d in docs.values()}
    if len(seen) > 1:
        problems.append(f"{name}: the CLIs disagree on {', '.join(fields)}")
    first = next(iter(docs.values()), {})
    if docs and first.get("sourceCommit") != commit:
        problems.append(f"{name}: sourceCommit {first.get('sourceCommit')!r} != freeze commit {commit}")
    entry = {"preset": preset, "named_as": named_as,
             "configure_command": f"cmake -S src --preset {preset} -B trees/{name}",
             "build_command": f"cmake --build trees/{name} --config Release -j 8 --target {' '.join(clis)}",
             "extra_flags": extra, "compile_flags": cache_flags(tree), "build_type": first.get("buildType"),
             "fp_mode": first.get("fpMode"), "qt": first.get("qt"), "compiler": first.get("compiler"),
             "engine_version": first.get("engineVersion"), "clis": list(clis), "bin_dir": f"{rel}/{name}",
             "build_tree": f"{rel}/trees/{name}", "binary_sha256": sums}
    return entry, problems


def freeze_record(root: Path, commit: str, pre: dict, configs: dict) -> dict:
    fm_raw = show(root, commit, FIXTURE_MANIFEST) or b""
    try:
        set_sha = json.loads(fm_raw.decode("utf-8")).get("set_sha256")
    except ValueError:
        set_sha = None
    hold = show(root, commit, HOLDOUT_HASH_FILE)
    prev = read_json(root / EVIDENCE_BUILD)
    rel = f"{EVIDENCE_ROOT}/{commit}"
    return {"schema": BUILD_SCHEMA, "feature": FREEZE_ID, "source_commit": commit,
            "recorded_utc": datetime.datetime.now(datetime.timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ"),
            "bin_root": rel, "source_worktree": f"{rel}/src",
            "fixture_set": {"path": FIXTURE_MANIFEST, "sha256": sha256(fm_raw), "set_sha256": set_sha},
            "fixture_set_sha256": set_sha,
            "holdout_hash_file": {"path": HOLDOUT_HASH_FILE, "sha256": sha256(hold) if hold is not None else None},
            "parser_inputs": pre["parser_inputs"], "checked": pre["checked"],
            "supersedes": prev.get("source_commit") if isinstance(prev, dict) else None,
            "binary_sha256_note": SHA_NOTE, "configurations": configs}


def freeze_step(base: Path, logs: Path, label: str, cmd, env=None) -> bool:
    """One configure or build step with its output in logs/<label>.log; below-normal priority for builds."""
    logs.mkdir(parents=True, exist_ok=True)
    with open(logs / f"{label}.log", "wb") as log:
        try:
            p = subprocess.run(cmd, cwd=str(base), stdout=log, stderr=subprocess.STDOUT, env=env, timeout=STEP_LIMIT)
            return p.returncode == 0
        except (OSError, subprocess.TimeoutExpired) as e:
            log.write(f"\nstep stopped: {type(e).__name__}\n".encode())
            return False


def deploy_qt(base: Path, logs: Path, name: str, tree: Path) -> bool:
    """Put the Qt runtime beside the Qt-linking CLIs of base/<name> with the local Qt's windeployqt (no download), so
    the bin folder runs without Qt on PATH; a tree whose CMakeCache.txt names no Qt6_DIR (core-release) needs none."""
    cache = tree / "CMakeCache.txt"
    qt_dir = next((ln.split("=", 1)[1].strip() for ln in cache.read_text(encoding="utf-8", errors="replace").splitlines()
                   if ln.startswith("Qt6_DIR:")), "") if cache.is_file() else ""
    exes = [p for p in sorted((base / name).glob("*.exe")) if b"Qt6Core.dll" in p.read_bytes()]
    if not qt_dir or not exes:
        return True
    tool = Path(qt_dir).parents[2] / "bin" / "windeployqt.exe"
    return freeze_step(base, logs, f"{name}-deploy", [str(tool), "--release", "--no-translations",
                                                      "--no-compiler-runtime", *map(str, exes)])


def freeze_build(main: Path, commit: str, base: Path, names) -> dict:
    """Configure, build and copy each configuration from a detached worktree at base/src; outcome build_failed names
    the configuration and step."""
    src, logs = base / "src", base / "logs"
    if not src.is_dir():
        # core.longpaths: the bin-root adds out/r6-evidence/<40-hex commit>/src/ before the deepest tracked paths
        p = git_run(main, "-c", "core.longpaths=true", "worktree", "add", "--detach", str(src), commit, timeout=1800)
        if p.returncode != 0:
            why = p.stderr.decode("utf-8", "replace").strip().splitlines()[-1:] or [""]
            return {"outcome": "build_failed", "problems": [f"worktree: git worktree add failed ({why[0]})"]}
    retried = []
    try:
        for name in names:
            preset, _, extra, clis = FREEZE_CONFIGS[name]
            env = {k: v for k, v in os.environ.items() if k.upper() != "CXXFLAGS"}
            env["MSBUILDDISABLENODEREUSE"] = "1"   # no MSBuild node outlives the step and locks src/ or the trees
            if extra:
                k, v = extra.split("=", 1)
                env[k] = v
            tree = base / "trees" / name
            if tree.exists():
                shutil.rmtree(tree)   # always a fresh tree (CXXFLAGS act only at the first configure)
            if not freeze_step(base, logs, f"{name}-configure",
                               ["cmake", "-S", "src", "--preset", preset, "-B", f"trees/{name}"], env):
                return {"outcome": "build_failed", "problems": [f"{name}: configure (logs/{name}-configure.log)"]}
            build = (f"start /belownormal /wait /b cmake --build trees/{name} --config Release -j 8 --target "
                     f"{' '.join(clis)} & call exit %^errorlevel%")
            if not freeze_step(base, logs, f"{name}-build", ["cmd", "/c", build], env):
                # one incremental retry: under load a child process can fail to start (0xc0000142, seen in the
                # 2026-12-06 rehearsal); a second failure ends the run
                retried.append(name)
                if not freeze_step(base, logs, f"{name}-build-retry", ["cmd", "/c", build], env):
                    return {"outcome": "build_failed", "retried": retried,
                            "problems": [f"{name}: build (logs/{name}-build.log, logs/{name}-build-retry.log)"]}
            out = tree / "Release"
            if not RX.exe(out, clis[0]).is_file():
                found = next((p.parent for p in sorted(tree.rglob(RX.exe(Path(), clis[0]).name))
                              if p.parent.name == "Release"), None)
                if found is None:
                    return {"outcome": "build_failed", "problems": [f"{name}: copy ({clis[0]} not found in the tree)"]}
                out = found
            if (base / name).exists():
                shutil.rmtree(base / name)
            shutil.copytree(out, base / name)
            if not deploy_qt(base, logs, name, tree):
                return {"outcome": "build_failed", "retried": retried,
                        "problems": [f"{name}: Qt runtime (logs/{name}-deploy.log)"]}
    finally:
        for _ in range(3):   # a just-ended build can hold files for a moment
            if git_run(main, "-c", "core.longpaths=true", "worktree", "remove", "--force", str(src),
                       timeout=1800).returncode == 0 or not src.exists():
                break
            time.sleep(20)
        git_run(main, "worktree", "prune")
    if src.exists():
        return {"outcome": "build_failed", "retried": retried,
                "problems": [f"worktree: {src.name}/ could not be removed (git worktree remove --force)"]}
    return {"outcome": "built", "problems": [], "retried": retried}


REBUILD_KEYS = ("build_type", "fp_mode", "qt", "compiler", "engine_version")


def next_rebuild(folder: Path, commit: str) -> Path:
    n = 1
    while (folder / f"{commit}-rebuild-{n}").exists():
        n += 1
    return folder / f"{commit}-rebuild-{n}"


def rebuild_compare(main: Path, commit: str, want: dict, rel_root: str) -> dict:
    """Build release once more into <rel_root>/<commit>-rebuild-<n> and compare its version fields (never sha256)."""
    rb = next_rebuild(main / rel_root, commit)
    built = freeze_build(main, commit, rb, ["release"])
    if built["outcome"] != "built":
        return built
    entry, problems = config_record("release", rb, commit, rel_root=rel_root, dir_name=rb.name)
    differs = [f"release {k}: {entry.get(k)!r} != {want.get(k)!r}" for k in REBUILD_KEYS if entry.get(k) != want.get(k)]
    return {"outcome": "rebuild_differs" if differs or problems else "rebuild_matches", "problems": problems + differs,
            "rebuild_root": f"{rel_root}/{rb.name}", "compared": {k: entry.get(k) for k in REBUILD_KEYS},
            "binary_sha256_differs": sorted(c for c, s in entry["binary_sha256"].items()
                                            if (want.get("binary_sha256") or {}).get(c) != s),
            "binary_sha256": entry["binary_sha256"]}


def split_problems(cfgs: dict) -> list:
    """The /fp:fast, Qt and compiler splits of the three configurations (as build-check configurations judges them)."""
    out = [f"{n}: compile_flags {c['compile_flags']!r}, fp_mode {c['fp_mode']!r}" for n, c in sorted(cfgs.items())
           if (("/fp:fast" in c["compile_flags"] or c["fp_mode"] != "precise") if n != "fp-fast-probe" else
               ("/fp:fast" not in c["compile_flags"] or c["fp_mode"] != "fast"))]
    out += [f"{n}: qt {c['qt']!r}" for n, c in sorted(cfgs.items()) if c["qt"] is not (n != "core-release")]
    if len({c["compiler"] for c in cfgs.values()}) != 1:
        out.append("compilers differ: " + ", ".join(f"{n} {c['compiler']}" for n, c in sorted(cfgs.items())))
    return out


def rehearse(root: Path, commit: str, pre: dict, a) -> dict:
    """--rehearse (lead decision 2026-12-06, reversible): the real build path without the precondition refusal, only
    under out/r6-evidence-rehearsal/<commit>/ of the main checkout; never writes the evidence-build record."""
    doc = {"schema": "midigenesis.r6.evidence_build_rehearsal.v1", "commit": commit,
           "preconditions": {"outcome": pre["outcome"], "problems": pre["problems"]}, "record_written": False}
    main = main_checkout(root)
    base = main / REHEARSAL_ROOT / commit
    if a.rebuild:
        prev = read_json(base / "rehearsal.json")
        want = ((prev or {}).get("configurations") or {}).get("release")
        if not isinstance(want, dict):
            raise Fail(EXIT_USAGE, f"--rehearse --rebuild needs a rehearsal whose release configuration built, in {REHEARSAL_ROOT}/{commit}")
        res = rebuild_compare(main, commit, want, REHEARSAL_ROOT)
        return dict(doc, **res, against={k: want.get(k) for k in REBUILD_KEYS})
    times, configs, problems, retried, failed = {}, {}, [], [], None
    for name in FREEZE_CONFIGS:
        t0 = time.monotonic()
        built = freeze_build(main, commit, base, [name])
        times[name] = round(time.monotonic() - t0, 1)
        retried += built.get("retried") or []
        if built["outcome"] != "built":
            failed = built["problems"]
            break
        configs[name], bad = config_record(name, base, commit, rel_root=REHEARSAL_ROOT)
        problems += bad
    if failed is None and not problems:
        problems = split_problems(configs)
    # Written on failure too, with the configurations that did build, so --rebuild can still compare release.
    doc = dict(doc, outcome="build_failed" if failed or problems else "rehearsed", problems=(failed or []) + problems,
               seconds=times, retried=retried, configurations=configs, bin_root=f"{REHEARSAL_ROOT}/{commit}")
    base.mkdir(parents=True, exist_ok=True)
    (base / "rehearsal.json").write_bytes(dumps(doc).encode("utf-8"))
    return doc


def build_freeze(root: Path, a) -> dict:
    commit = resolve(root, a.commit)
    if commit is None:
        raise Fail(EXIT_USAGE, f"--commit {a.commit}: not a commit")
    pre = freeze_preconditions(root, commit)
    if a.rehearse:
        return rehearse(root, commit, pre, a)
    doc = {"schema": "midigenesis.r6.evidence_build_freeze.v1", "commit": commit, **pre}
    if pre["outcome"] != "preconditions_ok" or a.check_only:
        return doc
    main = main_checkout(root)
    base = main / EVIDENCE_ROOT / commit
    record = read_json(root / EVIDENCE_BUILD)
    if a.rebuild:
        if not isinstance(record, dict) or record.get("source_commit") != commit:
            raise Fail(EXIT_USAGE, "--rebuild needs a committed record for the same commit")
        return dict(doc, **rebuild_compare(main, commit, record["configurations"]["release"], EVIDENCE_ROOT))
    if (base / "record.json").is_file():
        return dict(doc, outcome="already_frozen", problems=[f"{EVIDENCE_ROOT}/{commit} already holds a freeze"])
    built = freeze_build(main, commit, base, list(FREEZE_CONFIGS))
    if built["outcome"] != "built":
        return dict(doc, **built)
    configs, problems = {}, []
    for name in FREEZE_CONFIGS:
        configs[name], bad = config_record(name, base, commit)
        problems += bad
    if problems:
        return dict(doc, outcome="build_inconsistent", problems=problems)
    rec = freeze_record(root, commit, pre, configs)
    rec["runtime"] = runtime_record(read_texts(sorted((base / "logs").glob("*.log"))), base / "trees" / "release")
    text = dumps(rec)
    (root / EVIDENCE_BUILD).write_bytes(text.encode("utf-8"))
    (base / "record.json").write_bytes(text.encode("utf-8"))
    return dict(doc, outcome="frozen", record=EVIDENCE_BUILD, bin_root=rec["bin_root"])


def absolute_paths(v, at="") -> list:
    if isinstance(v, dict):
        return [p for k, x in v.items() for p in absolute_paths(x, f"{at}.{k}" if at else k)]
    if isinstance(v, list):
        return [p for i, x in enumerate(v) for p in absolute_paths(x, f"{at}[{i}]")]
    if isinstance(v, str) and (ABS.search(v) or SLASH_PATH.search(v)):
        return [at]
    return []


def record_problems(rec) -> list:
    """Missing or malformed fields of an evidence-build record (data-model.md)."""
    if not isinstance(rec, dict):
        return ["record is not a JSON object"]
    out = [f"field {k} missing" for k in RECORD_FIELDS if k not in rec]
    if rec.get("schema") != BUILD_SCHEMA:
        out.append(f"schema is not {BUILD_SCHEMA}")
    if not HEX40.fullmatch(str(rec.get("source_commit"))):
        out.append("source_commit is not a full commit id")
    for k, sub in (("fixture_set", ("path", "sha256", "set_sha256")), ("holdout_hash_file", ("path", "sha256"))):
        out += [f"{k}.{s} missing" for s in sub if not isinstance(rec.get(k), dict) or not rec[k].get(s)]
    if not isinstance(rec.get("parser_inputs"), dict) or any(k not in rec["parser_inputs"] for k in PARSER_KEYS):
        out.append("parser_inputs incomplete")
    if not isinstance(rec.get("checked"), list) or not rec.get("checked"):
        out.append("checked list missing or empty")
    cfgs = rec.get("configurations")
    if not isinstance(cfgs, dict) or sorted(cfgs) != sorted(FREEZE_CONFIGS):
        out.append(f"configurations are not exactly {', '.join(FREEZE_CONFIGS)}")
        cfgs = cfgs if isinstance(cfgs, dict) else {}
    for name, c in sorted(cfgs.items()):
        for k in CONFIG_FIELDS:
            if not isinstance(c, dict) or k not in c or c[k] is None or (k != "extra_flags" and c[k] in ("", [], {})):
                out.append(f"{name}.{k} missing")
    return out


def check_record(root: Path, rec) -> tuple:
    bad = record_problems(rec)
    if bad:
        return "record_incomplete", bad
    sc = rec["source_commit"]
    if not resolve(root, sc):
        return "history_missing", [f"source_commit {sc} is not in the history (shallow clone or unknown commit)"]
    p = git_run(root, "log", "--format=%H", "--name-only", f"{sc}..HEAD", timeout=300)
    if p.returncode != 0:
        return "history_missing", [f"git log {sc[:12]}..HEAD failed"]
    hits, commit = [], None
    for ln in p.stdout.decode("utf-8", "replace").splitlines():
        if HEX40.fullmatch(ln):
            commit = ln
        elif ln and build_input(ln):
            hits.append(f"{commit[:12]} changes build input {ln}")
    return ("build_input_after_freeze", hits) if hits else ("ok", [])


def check_after_products(root: Path, rec) -> tuple:
    bad = record_problems(rec)
    if bad:
        return "record_incomplete", bad
    sc = rec["source_commit"]
    if not resolve(root, sc):
        return "history_missing", [f"source_commit {sc} is not in the history"]
    ledger, pre = read_json(root / LEDGER), read_json(root / PRECONDITIONS)
    if ledger is None:
        raise Fail(EXIT_IO, f"{LEDGER} missing or not JSON")
    ids = required_ids(ledger, pre)
    _, open_ids = check_ids(root, ledger, ids, sc)
    if open_ids:
        return "predecessor_open", open_ids
    got = sorted(r.get("id") for r in rec["checked"] if isinstance(r, dict))
    if got != ids:
        return "checked_list_differs", [f"record checks {len(got)} ids, ledger plus preconditions name {len(ids)}: "
                                        f"missing {sorted(set(ids) - set(got))}, extra {sorted(set(got) - set(ids))}"]
    return "ok", []


def check_configurations(root: Path, rec, bin_root: Path = None) -> tuple:
    bad = record_problems(rec)
    if bad:
        return "record_incomplete", bad
    paths = absolute_paths(rec)
    if paths:
        return "absolute_path_in_record", [f"absolute path in {p}" for p in paths]
    cfgs, sc = rec["configurations"], rec["source_commit"]
    base = f"{EVIDENCE_ROOT}/{sc}"
    fp = [n for n, c in cfgs.items() if (("/fp:fast" in c["compile_flags"] or c["fp_mode"] != "precise")
                                          if n != "fp-fast-probe" else
                                          ("/fp:fast" not in c["compile_flags"] or c["fp_mode"] != "fast"))]
    if fp:
        return "fp_split_wrong", [f"{n}: compile_flags {cfgs[n]['compile_flags']!r}, fp_mode {cfgs[n]['fp_mode']!r}"
                                  for n in fp]
    qt = [n for n, c in cfgs.items() if c["qt"] is not (n != "core-release")]
    if qt:
        return "qt_split_wrong", [f"{n}: qt {cfgs[n]['qt']!r}" for n in qt]
    if len({c["compiler"] for c in cfgs.values()}) != 1:
        return "compiler_differs", [f"{n}: {c['compiler']}" for n, c in sorted(cfgs.items())]
    where = ([] if rec["bin_root"] == base else [f"bin_root {rec['bin_root']}"]) + \
            ([] if rec["source_worktree"] == f"{base}/src" else [f"source_worktree {rec['source_worktree']}"])
    where += [f"{n}: {k} {c[k]}" for n, c in sorted(cfgs.items())
              for k, want in (("bin_dir", f"{base}/{n}"), ("build_tree", f"{base}/trees/{n}")) if c[k] != want]
    if where:
        return "built_outside_bin_root", where
    pi = rec["parser_inputs"]
    undecided = [k for k in PARSER_KEYS if not isinstance(pi.get(k), dict) or
                 pi[k].get("decision") not in ("merged", "excluded")
                 or (pi[k].get("decision") == "merged" and not pi[k].get("merge_commit"))
                 or not pi[k].get("commit_checked")]
    if pi.get("prompt_key_parser_fix", {}).get("decision") != "merged" and "prompt_key_parser_fix" not in undecided:
        undecided.append("prompt_key_parser_fix (must be merged)")
    if undecided:
        return "parser_inputs_undecided", undecided
    if bin_root is not None and bin_root.is_dir():
        ok, why, _ = RX.check_evidence_build(rec, bin_root, list(FREEZE_CONFIGS))
        if not ok:
            return "runner_check_failed", [why]
    return "ok", []


def build_check(root: Path, which: str) -> dict:
    rec = read_json(root / EVIDENCE_BUILD)
    if rec is None:
        if (root / EVIDENCE_BUILD).exists():
            raise Fail(EXIT_VALIDATION, f"{EVIDENCE_BUILD} is not valid JSON")
        return {"check": which, "outcome": "pre_freeze", "problems": []}
    if which == "record":
        outcome, problems = check_record(root, rec)
    elif which == "after-products":
        outcome, problems = check_after_products(root, rec)
    else:
        sc = rec.get("source_commit") if isinstance(rec, dict) else None
        local = main_checkout(root) / EVIDENCE_ROOT / str(sc) if sc else None
        outcome, problems = check_configurations(root, rec, local)
    return {"check": which, "outcome": outcome, "problems": problems}


def build_main(argv) -> int:
    """build-freeze and build-check (MG-769): R6-061 exit classes, verdict in the JSON outcome."""
    ap = argparse.ArgumentParser(prog="evidence.py " + argv[0] if argv else "evidence.py")
    if argv and argv[0] == "build-check":
        ap.add_argument("check", choices=("record", "after-products", "configurations"))
    else:
        ap.add_argument("--commit", default="main")
        ap.add_argument("--check-only", action="store_true")
        ap.add_argument("--rebuild", action="store_true")
        ap.add_argument("--rehearse", action="store_true")
    ap.add_argument("--root")
    try:
        a = ap.parse_args(argv[1:])
    except SystemExit as e:
        return EXIT_OK if e.code == 0 else EXIT_USAGE
    root = Path(a.root).resolve() if a.root else Path(__file__).resolve().parents[2]
    try:
        if argv[0] == "build-check":
            doc = build_check(root, a.check)
            print(dumps(doc), end="")
            if doc["outcome"] in ("ok", "pre_freeze"):
                print(f"evidence build {a.check}: OK")
            return EXIT_OK
        if a.check_only and (a.rebuild or a.rehearse):
            raise Fail(EXIT_USAGE, "--check-only excludes --rebuild and --rehearse")
        print(dumps(build_freeze(root, a)), end="")
        return EXIT_OK
    except Fail as f:
        print(f"error: {f}", file=sys.stderr)
        return f.code


def main(argv=None) -> int:
    argv = sys.argv[1:] if argv is None else argv
    if argv and argv[0] == "results":  # MG-679
        return results_main(argv[1:])
    if argv and argv[0] == "cli-reference":  # MG-754
        return cli_reference_main(argv[1:])
    if argv and argv[0] == "cleanroom":  # MG-795
        return cleanroom_main(argv[1:])
    if argv and argv[0] == "lineage":  # MG-796
        return lineage_main(argv[1:])
    if argv and argv[0] == "claims":  # MG-820
        return claims_main(argv[1:])
    if argv and argv[0] in ("build-freeze", "build-check"):  # MG-769
        return build_main(argv)
    if argv and argv[0] == "tables":  # MG-821
        return tables_main(argv[1:])
    if argv and argv[0] == "reproduce":  # MG-823
        return reproduce_main(argv[1:])
    if argv and argv[0] == "drift-check":  # MG-824
        return drift_main(argv[1:])
    if argv and argv[0] == "validity":  # MG-807
        return validity_main(argv[1:])
    if argv and argv[0] == "release":  # MG-826
        return release_main(argv[1:])
    ap = argparse.ArgumentParser(prog="evidence.py")
    ap.add_argument("command", choices=("check", "registry", "run-all", "bundle", "verify", "selfcheck", "wording"))
    ap.add_argument("target", nargs="?", help="run folder (bundle, selfcheck) or bundle zip (verify)")
    ap.add_argument("paths", nargs="*", help="wording: further result.md files to scan")
    ap.add_argument("--write", action="store_true")
    for opt in ("--root", "--registry", "--out", "--only", "--bin-root", "--dev-bin", "--clock", "--resume"):
        ap.add_argument(opt)
    ap.add_argument("--phase", default="all")
    ap.add_argument("--jobs", type=int, default=1)
    ap.add_argument("--dry-run", action="store_true")
    ap.add_argument("--rerun-all", action="store_true")
    # test-only (MG-789, MG-790), inert unless given
    ap.add_argument("--test-no-verify", action="store_true", help=argparse.SUPPRESS)
    ap.add_argument("--test-pause-file", help=argparse.SUPPRESS)
    ap.add_argument("--test-pause-at", type=int, default=0, help=argparse.SUPPRESS)
    ap.add_argument("--test-probe-cmd", help=argparse.SUPPRESS)
    # Intermixed (fix round F2): Python before 3.12.7 matches the optional positionals `target` and `paths` empty
    # before `--root`, so `wording --root R a.md` was a usage error (exit 2) on Linux's Python 3.12.3.
    try:
        a = ap.parse_intermixed_args(argv)
    except SystemExit as e:
        return EXIT_OK if e.code == 0 else EXIT_USAGE
    root = Path(a.root).resolve() if a.root else Path(__file__).resolve().parents[2]
    a.registry_path = Path(a.registry).resolve() if a.registry else root / REGISTRY
    HOOK.update(file=a.test_pause_file, at=a.test_pause_at, n=0)
    if a.command == "wording":
        return wording(root, ([a.target] if a.target else []) + a.paths)
    if a.paths:
        print(f"error: {a.command} takes at most one path", file=sys.stderr)
        return EXIT_USAGE
    try:
        if a.command in ("bundle", "verify", "selfcheck") and not a.target:
            raise Fail(EXIT_USAGE, f"{a.command} needs a {'bundle' if a.command == 'verify' else 'run folder'}")
        if a.command == "bundle":
            print(dumps(bundle(Path(a.target).resolve(), Path(a.out).resolve() if a.out else None)), end="")
            return EXIT_OK
        if a.command == "verify":
            print(dumps(verify(Path(a.target).resolve())), end="")
            return EXIT_OK
        if a.command == "registry":
            if not a.write:
                raise Fail(EXIT_USAGE, "registry needs --write")
            a.registry_path.write_bytes(dumps(generate(root)).encode("utf-8"))
            print(json.dumps({"schema": CHECK_SCHEMA, "outcome": "complete", "written": REGISTRY}))
            return EXIT_OK
        if not 1 <= a.jobs <= MAX_JOBS:
            raise Fail(EXIT_USAGE, f"--jobs must be 1..{MAX_JOBS}")
        if a.bin_root and a.dev_bin:
            raise Fail(EXIT_USAGE, "--bin-root and --dev-bin exclude each other")
        if a.resume and (a.out or a.dry_run or a.rerun_all):
            raise Fail(EXIT_USAGE, "--resume excludes --out, --dry-run and --rerun-all")
        if a.command == "selfcheck":
            if a.phase not in ("pre", "post", "all"):
                raise Fail(EXIT_USAGE, "--phase must be pre, post or all")
            if a.phase != "post" and not a.bin_root and not a.dev_bin:
                raise Fail(EXIT_USAGE, "selfcheck --phase pre|all needs --dev-bin or --bin-root")
            run = Path(a.target).resolve()
            if not run.is_dir():
                raise Fail(EXIT_IO, f"run folder {run.name} missing or not a folder")
        reg = load_registry(a.registry_path)
        if a.command == "selfcheck":
            lines = ((preflight(root, reg, a, run) if a.phase != "post" else []) +
                     (postflight(root, run) if a.phase != "pre" else []))
            doc = selfcheck_doc(lines, a.phase, "registered" if a.bin_root else "dev" if a.dev_bin else "none")
            atomic_write(run / "selfcheck.json", dumps(doc).encode("utf-8"))
            print(dumps(doc), end="")
            return EXIT_OK
        result = check(root, reg)
        if a.command == "check":
            print(dumps(result), end="")
            return EXIT_OK
        if a.only and a.only.upper().replace("E-", "E") not in {e["id"] for e in reg["entries"]}:
            raise Fail(EXIT_USAGE, f"--only {a.only}: not a registered entry")
        a.only = a.only.upper().replace("E-", "E") if a.only else None
        if result["outcome"] == "selfcheck_failed":
            print(dumps(dict(result, schema=SUMMARY_SCHEMA, entries_run=0)), end="")
            return EXIT_OK
        if a.dry_run:
            print(dumps(plan(root, reg, a.only, a.rerun_all)), end="")
            return EXIT_OK
        if not a.bin_root and not a.dev_bin:
            raise Fail(EXIT_USAGE, "run-all needs --dev-bin (development runs) or --bin-root (evidence build)")
        print(dumps(run_all(root, reg, a)), end="")
        return EXIT_OK
    except Fail as f:
        print(f"error: {f}", file=sys.stderr)
        return f.code

if __name__ == "__main__":
    sys.exit(main())
