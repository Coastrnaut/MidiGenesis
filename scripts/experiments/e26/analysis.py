"""E26 end-to-end autonomous rerun reproducibility (MG-825, R6-087): registered analysis, run by run_experiment.py.

Three arms, each a complete unattended pipeline run with --rerun-all (MG-786), bundled (MG-791): A in the main checkout
on the evidence build, A_repeat the same command again in the same build tree, B a clean room (fresh detached worktree
at the evidence source commit, fresh configure and Release build, fresh run; deviation D4). The pairs A-B and
A-A_repeat are compared with the clean-room comparison (MG-795 `compare_bundles`): every content file is counted (the
census), every mismatch is listed with its entry, stage and first differing offset; environment differences are listed
by field and never decide anything. The positive control plants a token file into two copies of arm A's run folder and
must be the only difference of that pair (D1); a bundle holding the control file is refused.

Outcome (spec FR-007): support when the content roots of A, B and A_repeat are equal and the control was detected
cleanly; contrary on any content mismatch; not_estimable with the reason on a failed arm, an invalid bundle, a missed or
impure control, or a control file in an arm's bundle. No p-value, no family, moves nothing.
"""
import datetime
import json
import re
import secrets
import shutil
import subprocess
import sys
from pathlib import Path

import evidence

CONTROL = "control/e26-token.txt"
ARMS = ("A", "A_repeat", "B")
PAIRS = (("A-B", "A", "B"), ("A-A_repeat", "A", "A_repeat"))
CENSUS_SCHEMA = "mg.r6.e26.census/1"
ARM_TIMEOUT = 6 * 3600

DEVIATIONS = [
    "E26 D1: the entry's positive control is a test-only pipeline stage; the pipeline (MG-786) has no stage hook, so E26 "
    "plants control/e26-token.txt (a random token) into two copies of arm A's run folder after the run and bundles and "
    "compares both with the same MG-791/MG-795 path the arms use; the token file is never in an arm's bundle.",
    "E26 D2: a mismatch's entry and stage come from its bundle path (E-NN/ prefix, file name); the writing engine or "
    "script is named from `evidence.py lineage query` only when the arm has a lineage folder, else `lineage: absent`.",
    "E26 D3: the primary estimate is the file identity rate A vs B (identical content files over the union of the two "
    "bundles' content paths) with mde 'not_applicable (census)'; the verdict is the support predicate, not the rate.",
    "E26 D4: `evidence.py cleanroom --commit` runs run-all without --rerun-all; arm B repeats the clean-room steps "
    "(worktree add --detach, cleanroom_build, run-all --rerun-all, bundle, worktree remove and prune, main checkout "
    "state compared before and after) so every arm reruns every entry.",
]


# ------------------------------------------------------------------------------------------------------- comparison
def classify(path):
    """(entry, stage) of a content path: entry from an `E-NN/` component, stage from the file name."""
    parts = path.split("/")
    entry = next((p for p in parts if re.fullmatch(r"E-\d+", p)), None)
    return entry, parts[-1]


def content(entries):
    return {n.split("/", 1)[1]: b for n, b in entries.items() if n.startswith("content/")}


def writers(lineage, path):
    """The lineage records (MG-796, one PROV-JSON per table) that name a content path, with their activities; None
    when the arm has no lineage folder."""
    if lineage is None or not lineage.is_dir():
        return None
    out = []
    for rec in sorted(lineage.glob("*.json")):
        text = rec.read_text(encoding="utf-8", errors="replace")
        if path in text:
            try:
                acts = sorted((json.loads(text).get("activity") or {}).keys())
            except ValueError:
                acts = []
            out.append({"record": rec.name, "activities": acts})
    return out


def compare_pair(name, ref, cand, lineage=None):
    """Census of one pair: content files (union), identical count and rate, mismatches, environment fields."""
    cmp = evidence.compare_bundles(ref, cand)
    out = {"pair": name, "verdict": cmp["outcome"], "content_roots": [cmp["reference"]["content_root"],
                                                                      cmp["candidate"]["content_root"]]}
    if cmp["outcome"] == "invalid_bundle":
        return dict(out, invalid=cmp["invalid"])
    _, ra, _ = evidence.bundle_entries(ref)
    _, ca, _ = evidence.bundle_entries(cand)
    paths = set(content(ra)) | set(content(ca))
    mism = []
    for d in cmp["content_differences"]:
        entry, stage = classify(d["path"])
        found = writers(lineage, d["path"])
        mism.append(dict(d, pair=name, entry=entry, stage=stage, lineage="absent" if found is None else found))
    out.update(content_files=len(paths), identical=len(paths) - len(mism),
               identity_rate=(len(paths) - len(mism)) / len(paths) if paths else None, mismatches=mism,
               environment=[{"path": e["path"], "fields": e["fields"]} for e in cmp["environment_differences"]])
    return out


def release_problems(bundle):
    """A bundle that holds the control token file is not a release bundle."""
    _, entries, _ = evidence.bundle_entries(bundle)
    return [f"{bundle.name} holds content/{CONTROL}"] if f"content/{CONTROL}" in entries else []


def not_run_of(bundle):
    _, entries, _ = evidence.bundle_entries(bundle)
    try:
        summary = json.loads(entries.get("content/summary.json", b"{}"))
    except ValueError:
        return None
    return sorted(e.get("id") for e in summary.get("entries") or [] if e.get("status") == "not_run")


def stage_times(bundle):
    """Seconds per entry stage from the raw run manifests' start and end times (environment part; descriptive)."""
    _, entries, _ = evidence.bundle_entries(bundle)
    out = {}
    for name, raw in sorted(entries.items()):
        m = re.fullmatch(r"environment/raw/(E-\d+)/manifest\.json", name)
        if not m:
            continue
        try:
            man = json.loads(raw)
            t = [datetime.datetime.fromisoformat(man[k].replace("Z", "+00:00")) for k in ("started_utc", "ended_utc")]
            out[m.group(1)] = (t[1] - t[0]).total_seconds()
        except (ValueError, KeyError, TypeError, AttributeError):
            out[m.group(1)] = None
    return out


# -------------------------------------------------------------------------------------------------- positive control
def plant_control(run, token):
    p = run / CONTROL
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_bytes((token + "\n").encode("utf-8"))


def control_check(run_a, work):
    """Two copies of arm A's run folder with different tokens, bundled and compared: the token file must be the only
    content difference."""
    copies = []
    for k in (1, 2):
        dest = work / f"control-{k}"
        if dest.exists():
            shutil.rmtree(dest)
        shutil.copytree(run_a, dest, ignore=shutil.ignore_patterns(*evidence.NOT_INPUT))
        plant_control(dest, secrets.token_hex(16))
        evidence.bundle(dest)
        copies.append(dest / "bundle.zip")
    cmp = evidence.compare_bundles(*copies)
    diffs = sorted(d["path"] for d in cmp.get("content_differences", []))
    return {"token_path": CONTROL, "differences": diffs, "detected": diffs == [CONTROL]}


# -------------------------------------------------------------------------------------------------------------- arms
def step(steps, name, cmd, cwd=None, timeout=ARM_TIMEOUT):
    """One step, run once; its exit code recorded (never retried)."""
    try:
        code = subprocess.run(cmd, cwd=cwd, capture_output=True, text=True, timeout=timeout).returncode
    except (OSError, subprocess.TimeoutExpired):
        code = -1
    steps.append({"name": name, "exit_code": code})
    return code == 0


def run_arm(ctx, name, work, bin_root, commit):
    """{name, steps, bundle, failed_step}: A and A_repeat in the checkout, B in a clean-room worktree (D4)."""
    steps, run = [], work / name / "run"
    arm = {"name": name, "steps": steps, "bundle": None}
    script = ctx.root / "scripts/experiments/evidence.py"
    if name != "B":
        ok = step(steps, "run_all", [sys.executable, "-I", str(script), "run-all", "--root", str(ctx.root), "--out",
                                     str(run), "--rerun-all", "--bin-root", str(bin_root)], cwd=str(ctx.root))
    else:
        src, before = work / "B" / "src", evidence.checkout_state(ctx.root)
        try:
            ok = step(steps, "worktree_add", ["git", "-C", str(ctx.root), "worktree", "add", "--detach", str(src),
                                              commit], timeout=600)
            built = evidence.cleanroom_build(src, ctx.root, work / "B", steps) if ok else None
            ok = built is not None and step(steps, "run_all", [sys.executable, "-I",
                                                               str(src / "scripts/experiments/evidence.py"), "run-all",
                                                               "--root", str(src), "--out", str(run), "--rerun-all",
                                                               "--bin-root", str(built)], cwd=str(work / "B"))
        finally:
            if src.exists():
                step(steps, "worktree_remove", ["git", "-C", str(ctx.root), "worktree", "remove", "--force", str(src)],
                     timeout=600)
            evidence.git(ctx.root, "worktree", "prune")
            arm["main_checkout_unchanged"] = evidence.checkout_state(ctx.root) == before
    if ok and not (run / "bundle.zip").is_file():
        steps.append({"name": "bundle", "exit_code": evidence.EXIT_IO})
        ok = False
    if ok:
        arm["bundle"], arm["run"] = run / "bundle.zip", run
    arm["failed_step"] = next((s for s in steps if s["exit_code"] != 0), None)
    if arm["failed_step"]:
        ctx.exclude(f"arm {name}", f"step {arm['failed_step']['name']} exit {arm['failed_step']['exit_code']}")
    return arm


# ------------------------------------------------------------------------------------------------------------ verdict
def judge(arms, control, out_dir):
    """The result from three arms ({name: arm}) and the control record; writes census.json."""
    coverage = [{"unit": n, "status": "bundled" if arms[n].get("bundle") else "failed"} for n in ARMS]
    common = {"coverage": coverage, "family": None, "moves": [], "control": control}
    failed = [n for n in ARMS if not arms[n].get("bundle")]
    if failed:
        why = "; ".join(f"arm {n} step {arms[n]['failed_step']['name']} exit {arms[n]['failed_step']['exit_code']}"
                        if arms[n].get("failed_step") else f"arm {n} has no bundle" for n in failed)
        return dict(common, outcome="not_estimable", reason=f"incomplete run, not repeated: {why}")
    held = [p for n in ARMS for p in release_problems(arms[n]["bundle"])]
    if held:
        return dict(common, outcome="not_estimable", reason="control file in an arm bundle: " + "; ".join(held))
    if arms["B"].get("main_checkout_unchanged") is False:
        return dict(common, outcome="not_estimable", reason="the clean-room arm left the main checkout changed")
    pairs = {name: compare_pair(name, arms[a]["bundle"], arms[b]["bundle"],
                                arms[a]["bundle"].parent / "lineage") for name, a, b in PAIRS}
    not_run = {n: not_run_of(arms[n]["bundle"]) for n in ARMS}
    census = {"schema": CENSUS_SCHEMA, "pairs": pairs, "not_run": not_run, "control": control,
              "content_roots": {n: pairs["A-B"]["content_roots"][0] if n == "A" else
                                pairs["A-B" if n == "B" else "A-A_repeat"]["content_roots"][1] for n in ARMS},
              "stage_seconds": {n: stage_times(arms[n]["bundle"]) for n in ARMS},
              "main_checkout_unchanged": arms["B"].get("main_checkout_unchanged")}
    out_dir.mkdir(parents=True, exist_ok=True)
    (out_dir / "census.json").write_bytes((json.dumps(census, indent=1, sort_keys=True) + "\n").encode("utf-8"))
    invalid = [n for n, p in pairs.items() if p["verdict"] == "invalid_bundle"]
    if invalid:
        return dict(common, outcome="not_estimable", reason="invalid bundle in pair " + ", ".join(invalid))
    secondary = {"repeat_identity_rate": pairs["A-A_repeat"]["identity_rate"],
                 "environment_fields": {n: p["environment"] for n, p in pairs.items()},
                 "not_run_counts": {n: len(v) if v is not None else None for n, v in not_run.items()},
                 "stage_seconds": census["stage_seconds"], "control": control}
    primary = {"metric": "file identity rate A vs B (identical content files over the union of content paths)",
               "estimate": pairs["A-B"]["identity_rate"], "mde": "not_applicable (census)",
               "content_roots": census["content_roots"],
               "content_files": pairs["A-B"]["content_files"], "identical": pairs["A-B"]["identical"]}
    mism = [m for p in pairs.values() for m in p["mismatches"]]
    if mism or len(set(census["content_roots"].values())) != 1:
        return dict(common, outcome="contrary", primary=primary, secondary=secondary,
                    reason=f"{len(mism)} content mismatch(es): " + ", ".join(f"{m['pair']} {m['path']}" for m in mism))
    if not control.get("detected"):
        return dict(common, outcome="not_estimable", primary=primary, secondary=secondary,
                    reason="positive control not detected" + (f" (differences: {', '.join(control['differences'])})"
                                                              if control.get("differences") else ""))
    return dict(common, outcome="support", primary=primary, secondary=secondary)


def analyze(ctx):
    if ctx.mode != "registered":
        return {"outcome": "not_estimable", "reason": "arms not run: dry run without the evidence build (the three "
                "pipeline runs happen only in the registered run)", "coverage": [{"unit": n, "status": "not_run"}
                                                                              for n in ARMS],
                "family": None, "moves": []}
    record = json.loads((ctx.root / evidence.EVIDENCE_BUILD).read_text(encoding="utf-8"))
    bin_root = Path(ctx.bin_dirs["release"]).parent
    work = ctx.root / "out" / "e26"
    if work.exists():
        shutil.rmtree(work)
    arms = {n: run_arm(ctx, n, work, bin_root, record.get("source_commit")) for n in ARMS}
    control = control_check(arms["A"]["run"], work) if arms["A"].get("run") else {"detected": False,
                                                                                    "differences": [], "token_path": CONTROL}
    return judge(arms, control, ctx.out_dir)
