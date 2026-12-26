"""E26 end-to-end autonomous rerun reproducibility (MG-825, R6-087): the step list, run by run_experiment.py.

Three arms, each a complete unattended pipeline run with --rerun-all (MG-786), bundled (MG-791): A in the main checkout
on the evidence build, A_repeat the same command again in the same build tree, B a clean room (fresh detached worktree
at the evidence source commit, fresh configure and Release build, fresh run; deviation D4). The positive control plants
a random token file into two copies of arm A's run folder, bundled the same way (D1).
Round 7 MG-948 moved the analysis to C++ (tools/evidence/entries/e26.cpp). This file only runs the arms and the control
copies, in the old order, and names every bundle in steps.json with its sha256. Then `mg_evidence entry analyze --entry
E26` compares the pairs A-B and A-A_repeat (MG-795 comparison), counts every content file (census.json), checks the
control and returns the result (support, contrary or not_estimable; no p-value, no family, moves nothing). A dry run
runs no arm. Constants: `mg_evidence entry describe --entry E26`.
"""
import json
import secrets
import shutil
import sys
from pathlib import Path

import evidence

EVIDENCE_ENTRY = "E26"


def ref(path):
    """A bundle as steps.json names it: {path, sha256}."""
    return {"path": str(path), "sha256": evidence.sha256_file(path)}


def run_arm(ctx, k, name, work, bin_root, commit):
    """{steps, failed_step, bundle, main_checkout_unchanged}: A and A_repeat in the checkout, B in a clean room (D4)."""
    steps, run = [], work / name / "run"
    arm = {"steps": steps, "bundle": None, "run": None}
    step = lambda n, cmd, cwd=None, t=k["ARM_TIMEOUT"]: evidence.step(steps, n, cmd, cwd=cwd, timeout=t)  # noqa: E731
    script = ctx.root / "scripts/experiments/evidence.py"
    if name != "B":
        ok = step("run_all", [sys.executable, "-I", str(script), "run-all", "--root", str(ctx.root), "--out", str(run),
                              "--rerun-all", "--bin-root", str(bin_root)], cwd=str(ctx.root))
    else:
        src, before = work / "B" / "src", evidence.checkout_state(ctx.root)
        try:
            ok = step("worktree_add", ["git", "-C", str(ctx.root), "worktree", "add", "--detach", str(src), commit],
                      t=600)
            built = evidence.cleanroom_build(src, ctx.root, work / "B", steps) if ok else None
            # MG-769 amendment 001 (research ruling (b)): the clean-room record goes on record before the child starts
            # and reaches the child only through argv
            rec = work / "B" / evidence.CLEANROOM_RECORD
            if built is not None:
                arm["cleanroom"] = ref(rec)
                ctx.check("cleanroom_record", "pass", f"{rec} sha256 {arm['cleanroom']['sha256']}")
            ok = built is not None and step("run_all", [sys.executable, "-I",
                                                        str(src / "scripts/experiments/evidence.py"), "run-all",
                                                        "--root", str(src), "--out", str(run), "--rerun-all",
                                                        "--bin-root", str(built), "--cleanroom-record", str(rec)],
                                            cwd=str(work / "B"))
        finally:
            kept = evidence.worktree_kept(src, Path(bin_root) / "release") if src.exists() else []
            if kept:   # MG-4730: a song would be lost with it; not a failed step
                arm["worktree_kept"] = kept
            elif src.exists():
                step("worktree_remove", ["git", "-C", str(ctx.root), "worktree", "remove", "--force", str(src)], t=600)
            evidence.git(ctx.root, "worktree", "prune")
            after = evidence.checkout_state(ctx.root)
            own = evidence.rel_to(ctx.root, str(src))
            if kept and own in after["worktrees"]:   # the kept worktree itself is no change of the main checkout; one entry
                after["worktrees"].remove(own)       # only: worktrees outside the root can share the name <external>/src
            arm["main_checkout_unchanged"] = after == before
    if ok and not (run / "bundle.zip").is_file():
        steps.append({"name": "bundle", "exit_code": evidence.EXIT_IO})
        ok = False
    if ok:
        arm["bundle"], arm["run"] = ref(run / "bundle.zip"), run
    arm["failed_step"] = next((s for s in steps if s["exit_code"] != 0), None)
    return arm


def control_copies(k, run_a, work):
    """Two copies of arm A's run folder, each with its own random token at CONTROL, bundled (D1)."""
    out = []
    for i in (1, 2):
        dest = work / f"control-{i}"
        if dest.exists():
            shutil.rmtree(dest)
        shutil.copytree(run_a, dest, ignore=shutil.ignore_patterns(*evidence.NOT_INPUT))
        token = dest / k["CONTROL"]
        token.parent.mkdir(parents=True, exist_ok=True)
        token.write_bytes((secrets.token_hex(16) + "\n").encode("utf-8"))
        evidence.bundle(dest)
        out.append(ref(dest / "bundle.zip"))
    return out


def analyze(ctx):
    steps = {"arms": None, "control": None}
    if ctx.mode != "registered":
        return ctx.entry_analyze(EVIDENCE_ENTRY, steps)
    k = ctx.entry_constants(EVIDENCE_ENTRY)
    record = json.loads((ctx.root / evidence.EVIDENCE_BUILD).read_text(encoding="utf-8"))
    bin_root = Path(ctx.bin_dirs["release"]).parent
    work = ctx.root / "out" / "e26"
    if work.exists():
        old = work / "B" / "src"   # there only when an earlier run had to keep its worktree (MG-4730)
        if old.exists() and evidence.worktree_kept(old, bin_root / "release"):
            raise evidence.Fail(evidence.EXIT_IO, f"{old} is still there from an earlier run and would be lost; nothing was run")
        shutil.rmtree(work)
    arms = {n: run_arm(ctx, k, n, work, bin_root, record.get("source_commit")) for n in k["ARMS"]}
    if arms["A"]["run"]:
        steps["control"] = control_copies(k, arms["A"]["run"], work)
    steps["arms"] = {n: {x: v for x, v in a.items() if x != "run"} for n, a in arms.items()}
    return ctx.entry_analyze(EVIDENCE_ENTRY, steps)
