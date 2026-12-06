"""MG-790 governance.r6_selfcheck_postflight: a clean planted run passes every postflight check (inside run-all and
standalone); a run folder without summary.json (killed run) fails results_complete with exit 0; an entry recorded
not_run with a reason and no folder passes; a missing run folder exits 3, a bad phase or a preflight without binaries
exits 2."""
import json
import shutil
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import selfcheck_common as SC  # noqa: E402

PP = SC.PP
NAME = "r6_selfcheck_postflight"


def main():
    bins = PP.bins_from_args()
    f = []
    with SC.planted(bins) as p:
        out, r = SC.clean_run(p)
        doc = r.doc or {}
        if r.returncode or doc.get("outcome") != "complete" or doc.get("selfcheck") != "pass":
            f.append(f"clean run: exit {r.returncode} {doc.get('outcome')} {doc.get('selfcheck')} {r.stderr[-300:]}")
        inside = json.loads((out / "selfcheck.json").read_text(encoding="utf-8")) if (out / "selfcheck.json").is_file() else {}
        if [c["check"] for c in inside.get("checks", [])] != list(SC.PRE + SC.POST):
            f.append(f"run-all selfcheck.json checks {[c['check'] for c in inside.get('checks', [])]}")
        post = SC.selfcheck(p, out, "post").doc or {}
        if post.get("outcome") != "pass" or [c["check"] for c in post.get("checks", [])] != list(SC.POST):
            f.append(f"standalone postflight on the clean run: {SC.failed(post)}")
        killed = p.tmp / "killed" / "run"
        shutil.copytree(out, killed)
        (killed / "summary.json").unlink()
        r = SC.selfcheck(p, killed, "post")
        if r.returncode or SC.failed(r.doc) != ["results_complete"] or \
                "no summary" not in next(c["detail"] for c in r.doc["checks"] if c["check"] == "results_complete"):
            f.append(f"no summary.json: exit {r.returncode} {SC.failed(r.doc)}")
        skipped = p.tmp / "skipped" / "run"
        shutil.copytree(out, skipped)
        summary = json.loads((skipped / "summary.json").read_text(encoding="utf-8"))
        summary["entries"][1] = {"id": "E82", "status": "not_run", "reason": "planted decision"}
        (skipped / "summary.json").write_text(json.dumps(summary, indent=2), encoding="utf-8")
        shutil.rmtree(skipped / "E-82")
        if SC.failed(SC.selfcheck(p, skipped, "post").doc):
            f.append("a not_run entry with a reason and no folder failed postflight")
        for args, want in ((["selfcheck", str(p.tmp / "absent"), "--phase", "post"], 3),
                           (["selfcheck", str(out), "--phase", "middle"], 2),
                           (["selfcheck", str(out), "--phase", "pre"], 2)):
            if p.run(*args).returncode != want:
                f.append(f"{' '.join(args[2:])}: not exit {want}")
    return PP.report(NAME, f, "clean run passes, missing summary fails results_complete, exit 3/2/2")


if __name__ == "__main__":
    sys.exit(main())
