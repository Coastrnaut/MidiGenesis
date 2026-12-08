"""MG-789 governance.r6_journal_resume: a run killed after its first entry stage completed resumes with that stage
reused and the same content root as an uninterrupted run; a finished run resumed reuses every stage; an output altered
after completion re-runs its stage and every later one (named in resume.json), unless the test-only --test-no-verify
option is given; --resume usage and io errors exit 2 and 3."""
import shutil
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import resume_common as RC  # noqa: E402

PP = RC.PP
NAME = "r6_journal_resume"
STAGES = ["plan", "E81", "E82", "E83", "summary", "bundle"]


def one(bins, f):
    """The unchanged cases for the tool in PP.TOOL; returns the reference content root."""
    with PP.three(bins) as p:
        ref, root, labels = RC.reference(p, bins, "ref")
        # 1. killed at the kill point right after E81's completion record was written
        at = labels.index("done:E81") + 2
        out, label = RC.killed(p, bins, "killed", at)
        if label is None:
            f.append(f"run did not pause at point {at}")
        r = RC.resume(p, bins, out)
        rec = RC.resume_doc(out)
        if r.returncode or (r.doc or {}).get("outcome") != "complete":
            f.append(f"resume after {label}: exit {r.returncode} {r.stdout[-300:]} {r.stderr[-300:]}")
        if rec.get("reused", [])[:2] != ["plan", "E81"] or "E82" not in rec.get("rerun", []):
            f.append(f"after {label}: reused {rec.get('reused')} rerun {rec.get('rerun')}")
        if "start E81" in (out / "run.log").read_text(encoding="utf-8").split("resume:", 1)[-1]:
            f.append("a runner was started again for the reused stage E81")
        if PP.content_root(out) != root:
            f.append(f"resumed content root {PP.content_root(out)} != reference {root}")
        # 2. altered output copies are taken before the finished run is resumed (resume rewrites resume.json only)
        for parent in ("altered", "noverify"):
            shutil.copytree(ref, p.tmp / parent / "run")
        # 3. a finished run resumed reuses every stage
        r = RC.resume(p, bins, ref)
        rec = RC.resume_doc(ref)
        if r.returncode or rec.get("reused") != STAGES or rec.get("rerun"):
            f.append(f"finished run resume: exit {r.returncode} reused {rec.get('reused')} rerun {rec.get('rerun')}")
        if PP.content_root(ref) != root:
            f.append("resuming a finished run changed its content root")
        # 4. an output altered after completion re-runs its stage and every later one
        for parent, extra in (("altered", ()), ("noverify", ("--test-no-verify",))):
            out = p.tmp / parent / "run"
            victim = sorted((out / "E-82").rglob("*.md"))[0]
            rel = victim.relative_to(out).as_posix()
            victim.write_bytes(victim.read_bytes() + b"altered\n")
            r = RC.resume(p, bins, out, *extra)
            rec = RC.resume_doc(out)
            if r.returncode:
                f.append(f"{parent}: exit {r.returncode} {r.stderr[-300:]}")
            if not extra:
                first = rec.get("first_rerun") or {}
                if first.get("stage") != "E82" or rel not in first.get("reason", "") or \
                        rec.get("rerun") != ["E82", "E83", "summary", "bundle"]:
                    f.append(f"altered {rel}: first_rerun {first} rerun {rec.get('rerun')}")
                if PP.content_root(out) != root or victim.read_bytes().endswith(b"altered\n"):
                    f.append("altered output not restored by the re-run")
            else:
                if "E82" not in rec.get("reused", []) or not victim.read_bytes().endswith(b"altered\n"):
                    f.append(f"--test-no-verify did not reuse the altered output: reused {rec.get('reused')}")
                # every later stage is reused too; a fresh bundle of the folder shows the altered content
                again = p.run("bundle", str(out), "--out", str(p.tmp / "noverify.zip")).doc or {}
                if again.get("content_root") in (None, root):
                    f.append("--test-no-verify: re-bundled content root unchanged although an altered output was reused")
        # 5. a registry change since the run: the plan stage's inputs differ, so every stage re-runs
        changed = p.tmp / "registry" / "run"
        shutil.copytree(ref, changed)
        reg = p.root / "scripts/experiments/evidence_registry.json"
        saved = reg.read_bytes()
        reg.write_bytes(saved.replace(b'"depends_reason": "planted"', b'"depends_reason": "planted again"', 1))
        try:
            r = RC.resume(p, bins, changed)
        finally:
            reg.write_bytes(saved)
        rec = RC.resume_doc(changed)
        if r.returncode or (rec.get("first_rerun") or {}) != {"stage": "plan", "reason": "inputs differ"} or                 rec.get("rerun") != STAGES or rec.get("reused"):
            f.append(f"registry change: exit {r.returncode} first_rerun {rec.get('first_rerun')} rerun {rec.get('rerun')}")
        # 6. usage and io errors
        for args, want in ((["--out", str(p.tmp / "x")], 2), (["--dry-run"], 2), (["--rerun-all"], 2)):
            if RC.resume(p, bins, ref, *args).returncode != want:
                f.append(f"--resume with {args[0]}: not exit {want}")
        (p.tmp / "nojournal").mkdir()
        for folder in (p.tmp / "absent", p.tmp / "nojournal"):
            if RC.resume(p, bins, folder).returncode != 3:
                f.append(f"--resume {folder.name}: not exit 3")
    return root


def main():
    """MG-950: once per tool (evidence.py, and `mg_evidence run-all` when --evidence is given); the two tools'
    reference content roots must also agree."""
    bins = PP.bins_from_args()
    f, roots = [], {}
    for tool in PP.tools_from_args():
        PP.TOOL["name"] = tool
        g = []
        roots[tool] = one(bins, g)
        f += [f"{tool}: {x}" for x in g]
    if len(set(roots.values())) > 1:
        f.append(f"reference content roots differ between the tools: {roots}")
    return PP.report(NAME, f, f"tools {', '.join(roots)}: killed run resumed to the reference root, finished run all "
                              "reused, altered output re-run, --test-no-verify reuses it, exit 2/3")


if __name__ == "__main__":
    sys.exit(main())
