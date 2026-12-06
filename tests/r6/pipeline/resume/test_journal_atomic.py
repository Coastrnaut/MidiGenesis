"""MG-789 governance.r6_journal_atomic: a run killed inside each atomic write (after the temporary file is synced, before
the rename) leaves the target absent or a complete earlier version and the partial bytes only in the temporary file;
resume removes the temporary file (listed in resume.json), never reads it and reaches the reference content root. A
stage with a start record and no completion record has its entry folder removed before it re-runs."""
import json
import sys
import zipfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import resume_common as RC  # noqa: E402

PP = RC.PP
NAME = "r6_journal_atomic"


def complete(path: Path) -> bool:
    if path.suffix == ".zip":
        return zipfile.is_zipfile(path)
    try:
        json.loads(path.read_text(encoding="utf-8"))
        return True
    except ValueError:
        return False


def main():
    bins = PP.bins_from_args()
    f = []
    with PP.three(bins) as p:
        _, root, labels = RC.reference(p, bins, "ref")
        atomic = [(i + 1, lab) for i, lab in enumerate(labels) if lab.startswith("atomic:")]
        if len(atomic) < 5:
            f.append(f"expected atomic writes of plan, selfcheck, summary, bundle and manifest: {atomic}")
        for k, (at, lab) in enumerate(atomic):
            out, label = RC.killed(p, bins, f"a{k}", at)
            name = lab.split(":", 1)[1]
            target, tmp = out / name, out / f".{name}.tmp"
            if label != lab:
                f.append(f"point {at}: paused at {label}, want {lab}")
                continue
            if target.exists() and not complete(target):
                f.append(f"{name}: a partial target after the kill")
            if not tmp.is_file():
                f.append(f"{name}: no temporary file after the kill")
            r = RC.resume(p, bins, out)
            rec = RC.resume_doc(out)
            if r.returncode or (r.doc or {}).get("outcome") != "complete":
                f.append(f"{name}: resume exit {r.returncode} {r.stdout[-300:]} {r.stderr[-300:]}")
            if tmp.name not in rec.get("removed", []) or list(out.rglob("*.tmp")):
                f.append(f"{name}: temporary file not removed on resume: {rec.get('removed')}")
            if PP.content_root(out) != root:
                f.append(f"{name}: resumed content root differs from the reference")
        # a start record without a completion record: the entry folder is removed before the re-run
        out, label = RC.killed(p, bins, "partial", labels.index("done:E81") + 1)
        planted = out / "E-81" / "partial-leftover.txt"
        if label != "done:E81" or not (out / "E-81").is_dir():
            f.append(f"partial: paused at {label} without an E-81 folder")
        else:
            planted.write_text("partial\n", encoding="utf-8")
        r = RC.resume(p, bins, out)
        rec = RC.resume_doc(out)
        if r.returncode or "E-81/" not in rec.get("removed", []) or planted.exists():
            f.append(f"partial: E-81 not removed before the re-run: {rec.get('removed')}")
        if PP.content_root(out) != root:
            f.append("partial: resumed content root differs from the reference")
    return PP.report(NAME, f, f"{len(atomic)} atomic kill points and a start-without-done stage resumed cleanly")


if __name__ == "__main__":
    sys.exit(main())
