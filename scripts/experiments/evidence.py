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
"""
import argparse
import concurrent.futures
import datetime
import hashlib
import json
import os
import re
import subprocess
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import freeze  # noqa: E402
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


def run_all(root: Path, reg: dict, a) -> dict:
    p = plan(root, reg, a.only, a.rerun_all)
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
    (out / "plan.json").write_bytes(dumps(p).encode("utf-8"))
    log = open(out / "run.log", "a", encoding="utf-8")

    def note(msg):
        log.write(f"{datetime.datetime.now(datetime.timezone.utc).strftime('%Y-%m-%dT%H:%M:%SZ')} {msg}\n")
        log.flush()

    bins = ["--bin-root", str(Path(a.bin_root).resolve())] if a.bin_root else ["--dev-bin", str(Path(a.dev_bin).resolve())]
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
            if r["decision"] in ("entry_hash_mismatch", "not_run"):
                status[eid] = {"id": eid, "status": r["decision"], "reason": r["reason"]}
            elif failed_deps:
                status[eid] = {"id": eid, "status": "blocked_by", "blocked_by": failed_deps,
                               "reason": "depends on " + ", ".join(failed_deps)}
            elif r["decision"] == "reuse":
                status[eid] = {"id": eid, "status": "reused", "reason": r["reason"], "reuse": r["reuse"]}
            else:
                todo.append(eid)
        for eid in todo:
            note(f"start {eid}")
        with concurrent.futures.ThreadPoolExecutor(max_workers=max(1, len(todo))) as ex:
            futs = {eid: ex.submit(run_entry, root, eid, out, bins, a.clock) for eid in todo}
            for eid in todo:
                code, res, man, folder = futs[eid].result()
                status[eid] = summarize_status(rows[eid], code, res, man, folder, root)
                if rows[eid].get("reuse", {}).get("field"):
                    status[eid]["rerun_because"] = rows[eid]["reuse"]["reason"]
                note(f"end {eid} exit {code} status {status[eid]['status']}")
        for eid in wave:
            if eid not in todo:
                note(f"{eid} {status[eid]['status']}")
    entries = [status[e] for e in p["order"]]

    def failure(eid):  # failed, or blocked by a failure (a cost-class not_run is a decision, not a failure)
        s = status[eid]
        return s["status"] == "failed" or (s["status"] == "blocked_by" and any(failure(d) for d in s["blocked_by"]))

    outcome = ("entry_hash_mismatch" if any(s["status"] == "entry_hash_mismatch" for s in entries) else
               "run_failed" if any(failure(s["id"]) for s in entries) else "complete")
    rel = out.relative_to(root.resolve()).as_posix() if out.is_relative_to(root.resolve()) else out.name
    summary = {"schema": SUMMARY_SCHEMA, "run_id": out.name, "out": rel, "outcome": outcome,
               "mode": "registered" if a.bin_root else "dev", "only": a.only, "rerun_all": a.rerun_all,
               "registry_sha256": sha256(Path(a.registry_path).read_bytes()),
               "plan_sha256": sha256((out / "plan.json").read_bytes()),
               "counts": {k: sum(1 for s in entries if s["status"] == k) for k in
                          ("ran", "reused", "not_run", "failed", "blocked_by", "entry_hash_mismatch")},
               "entries": entries}
    (out / "summary.json").write_bytes(dumps(summary).encode("utf-8"))
    note(f"outcome {outcome}")
    log.close()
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


def main(argv=None) -> int:
    argv = sys.argv[1:] if argv is None else argv
    if argv and argv[0] == "results":  # MG-679
        return results_main(argv[1:])
    ap = argparse.ArgumentParser(prog="evidence.py")
    ap.add_argument("command", choices=("check", "registry", "run-all", "wording"))
    ap.add_argument("paths", nargs="*", help="wording: result.md files to scan")
    ap.add_argument("--write", action="store_true")
    for opt in ("--root", "--registry", "--out", "--only", "--bin-root", "--dev-bin", "--clock"):
        ap.add_argument(opt)
    ap.add_argument("--jobs", type=int, default=1)
    ap.add_argument("--dry-run", action="store_true")
    ap.add_argument("--rerun-all", action="store_true")
    try:
        a = ap.parse_args(argv)
    except SystemExit as e:
        return EXIT_OK if e.code == 0 else EXIT_USAGE
    root = Path(a.root).resolve() if a.root else Path(__file__).resolve().parents[2]
    a.registry_path = Path(a.registry).resolve() if a.registry else root / REGISTRY
    if a.command == "wording":
        return wording(root, a.paths)
    if a.paths:
        print(f"error: {a.command} takes no paths", file=sys.stderr)
        return EXIT_USAGE
    try:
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
        reg = load_registry(a.registry_path)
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
