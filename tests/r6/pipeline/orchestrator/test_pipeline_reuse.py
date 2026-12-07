"""MG-786 governance.r6_pipeline_reuse: on a planted root with an evidence-build record, registered results of E81 and
E82 are committed; E81's manifest matches the reuse key and is `reused` (matched values recorded, no runner started);
E82's manifest is planted with a different scripts sha256 and is re-run (the field named), while the committed result
stays byte-identical; the dry-run plan states the decisions; `--rerun-all` re-runs both."""
import hashlib
import json
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import pipeline_plant as PP  # noqa: E402
import evidence  # noqa: E402  (pipeline_plant puts scripts/experiments on sys.path)

NAME = "r6_pipeline_reuse"
RUNNER = PP.REPO / "scripts" / "experiments" / "run_experiment.py"


def digest(folder: Path):
    return {p.relative_to(folder).as_posix(): hashlib.sha256(p.read_bytes()).hexdigest()
            for p in sorted(folder.rglob("*")) if p.is_file()}


def main():
    bins = PP.bins_from_args()
    f = []
    with PP.Pipeline(["E81", "E82"], bins=bins, evidence=True) as p:
        bin_root = str(p.pl.bin_root)
        for eid in ("E81", "E82"):
            r = subprocess.run([sys.executable, "-I", str(RUNNER), eid, "--bin-root", bin_root, "--root", str(p.root)],
                               capture_output=True, text=True, timeout=600, cwd=str(p.tmp))
            if r.returncode != 0:
                f.append(f"registered run {eid}: exit {r.returncode} {r.stdout} {r.stderr}")
                return PP.report(NAME, f)
            p.pl.commit()
        res = p.root / "docs/lab/engineering/rounds/round6/results"
        man = res / "E-82" / "manifest.json"
        doc = json.loads(man.read_text(encoding="utf-8"))
        doc["scripts_r6_sha256"] = "0" * 64
        man.write_bytes((json.dumps(doc, indent=2, sort_keys=True) + "\n").encode("utf-8"))
        p.pl.commit()
        before = {e: digest(res / e) for e in ("E-81", "E-82")}
        plan = p.run("run-all", "--dry-run").doc or {}
        dec = {e["id"]: (e["decision"], e["reason"]) for e in plan.get("entries", [])}
        if dec.get("E81", ("",))[0] != "reuse" or dec.get("E82") != ("run", "reuse key differs: scripts_r6_sha256"):
            f.append(f"dry-run decisions: {dec}")
        out = p.tmp / "pipe"
        r = p.run("run-all", "--bin-root", bin_root, "--out", str(out))
        st = {e["id"]: e for e in (r.doc or {}).get("entries", [])}
        e81, e82 = st.get("E81", {}), st.get("E82", {})
        if r.returncode != 0 or (r.doc or {}).get("outcome") != "complete":
            f.append(f"pipeline run: exit {r.returncode} {r.stdout[:400]} {r.stderr}")
        if e81.get("status") != "reused" or (out / "E-81").exists() or \
                set(e81.get("reuse", {}).get("matched", {})) != set(evidence.REUSE_KEY):
            f.append(f"E81 not reused with its matched key: {e81}")
        if e82.get("status") != "ran" or e82.get("rerun_because") != "reuse key differs: scripts_r6_sha256" or \
                not (out / "E-82" / "result.json").is_file():
            f.append(f"E82 not re-run for the mismatching field: {e82}")
        if {e: digest(res / e) for e in ("E-81", "E-82")} != before:
            f.append("a committed result changed")
        r = p.run("run-all", "--bin-root", bin_root, "--out", str(p.tmp / "all"), "--rerun-all")
        st = {e["id"]: e["status"] for e in (r.doc or {}).get("entries", [])}
        if r.returncode != 0 or st != {"E81": "ran", "E82": "ran"}:
            f.append(f"--rerun-all: exit {r.returncode} {st} {r.stderr}")
    return PP.report(NAME, f, "exact-match reuse, planted mismatch re-run, --rerun-all")


if __name__ == "__main__":
    sys.exit(main())
