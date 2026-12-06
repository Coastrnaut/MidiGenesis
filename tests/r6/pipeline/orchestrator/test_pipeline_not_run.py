"""MG-786 governance.r6_pipeline_not_run: entries whose cost class is not offline (paid, live-local) are recorded
`not_run` with the reason and never attempted (no runner folder, no attempt log, no song folder); their dependant is
`blocked_by` them; every registered entry has exactly one status; such decisions are not failures (outcome
`complete`)."""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import pipeline_plant as PP  # noqa: E402

NAME = "r6_pipeline_not_run"


def main():
    bins = PP.bins_from_args()
    f = []
    with PP.Pipeline(["E81", "E85", "E86", "E87"], {"E85": ["E86"]}, bins=bins) as p:
        out = p.tmp / "run"
        r = p.run("run-all", "--dev-bin", PP.dev_bin(bins), "--out", str(out))
        doc = r.doc or {}
        st = {e["id"]: e for e in doc.get("entries", [])}
        if r.returncode != 0 or doc.get("outcome") != "complete":
            f.append(f"run: exit {r.returncode} outcome {doc.get('outcome')} {r.stderr}")
        if sorted(st) != ["E81", "E85", "E86", "E87"] or len(doc.get("entries", [])) != 4:
            f.append(f"every entry needs exactly one status: {sorted(st)}")
        for eid, cost in (("E86", "paid"), ("E87", "live-local")):
            e = st.get(eid, {})
            if e.get("status") != "not_run" or not str(e.get("reason", "")).startswith(f"cost_class_{cost}"):
                f.append(f"{eid}: {e}")
            if (out / f"E-{eid[1:]}").exists() or (p.root / "out/experiments" / f"E-{eid[1:]}").exists():
                f.append(f"{eid}: a process was started for a non-offline entry")
        if st.get("E85", {}).get("status") != "blocked_by" or st["E85"].get("blocked_by") != ["E86"]:
            f.append(f"E85: {st.get('E85')}")
        if st.get("E81", {}).get("status") != "ran":
            f.append(f"E81: {st.get('E81')}")
        d = p.run("run-all", "--dry-run").doc or {}
        dec = {e["id"]: e["decision"] for e in d.get("entries", [])}
        if dec != {"E81": "run", "E85": "blocked", "E86": "not_run", "E87": "not_run"}:
            f.append(f"dry-run decisions: {dec}")
    return PP.report(NAME, f, "paid and live-local entries recorded, never started")


if __name__ == "__main__":
    sys.exit(main())
