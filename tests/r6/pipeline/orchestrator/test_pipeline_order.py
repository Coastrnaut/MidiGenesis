"""MG-786 governance.r6_pipeline_order: a three-entry registry (E83 after E81 and E82) runs in dependency order
through the runner and the studio CLI, outcome `complete`, exit 0; with a failing entry (E84) its dependant (E85) is
`blocked_by` it, the others still run and the outcome is `run_failed`; `--only E83` runs E83 and its dependencies only;
the summary lists each entry's songs block and no home-directory path; `--jobs 5` and a run without binaries exit 2;
a non-empty --out exits 3."""
import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import pipeline_plant as PP  # noqa: E402

NAME = "r6_pipeline_order"


def log_order(out: Path):
    return [ln.split(" ", 1)[1] for ln in (out / "run.log").read_text(encoding="utf-8").splitlines()]


def home_free(f, *paths):
    h = str(Path.home())
    variants = {h, h.replace("\\", "/"), h.replace("\\", "\\\\")}
    for p in paths:
        t = p.read_text(encoding="utf-8")
        if any(v in t for v in variants):
            f.append(f"home-directory path in {p.name}")


def main():
    bins = PP.bins_from_args()
    dev = PP.dev_bin(bins)
    f = []
    with PP.Pipeline(["E81", "E82", "E83", "E84", "E85"], {"E83": ["E81", "E82"], "E85": ["E84"]}, bins=bins) as p:
        # the three-entry case: --only E83 runs E83 and its two dependencies
        out = p.tmp / "three"
        r = p.run("run-all", "--only", "E83", "--dev-bin", dev, "--out", str(out))
        st = {e["id"]: e["status"] for e in (r.doc or {}).get("entries", [])}
        if r.returncode != 0 or r.doc.get("outcome") != "complete" or st != {"E81": "ran", "E82": "ran", "E83": "ran"}:
            f.append(f"three-entry run: exit {r.returncode} {st} {r.stderr}")
        else:
            lines = log_order(out)
            starts = [ln for ln in lines if ln.startswith(("start", "end"))]
            if starts.index("start E83") < max(i for i, ln in enumerate(starts) if ln.startswith(("end E81", "end E82"))):
                f.append(f"E83 started before its dependencies ended: {starts}")
            if any(not e.get("songs") or "index_sha256" not in e["songs"] for e in r.doc["entries"]):
                f.append("summary entries lack the songs block")
            for e in r.doc["entries"]:
                if not (out / e["folder"] / "manifest.json").is_file():
                    f.append(f"{e['id']}: runner files missing in {e['folder']}")
                calls = [json.loads(x) for x in (out / e["folder"] / "attempts.jsonl").read_text(
                    encoding="utf-8").splitlines() if x.strip()]
                if not any(c["kind"] == "call" and c["program"] == "midigenesis_studio_core" for c in calls):
                    f.append(f"{e['id']}: no studio CLI call in its attempt log")
            home_free(f, out / "plan.json", out / "summary.json")
        # the full five-entry run: a failure blocks only its dependant
        out = p.tmp / "five"
        r = p.run("run-all", "--dev-bin", dev, "--out", str(out), "--jobs", "2")
        st = {e["id"]: e["status"] for e in (r.doc or {}).get("entries", [])}
        want = {"E81": "ran", "E82": "ran", "E83": "ran", "E84": "failed", "E85": "blocked_by"}
        if r.returncode != 0 or (r.doc or {}).get("outcome") != "run_failed" or st != want:
            f.append(f"five-entry run: exit {r.returncode} {st} {r.stderr}")
        elif [e["id"] for e in r.doc["entries"]] != sorted(want):
            f.append("summary entries not in plan order")
        e84 = next((e for e in (r.doc or {}).get("entries", []) if e["id"] == "E84"), {})
        if e84.get("runner_exit") != 7 or "analysis_error" not in str(e84.get("reason")):
            f.append(f"failed entry keeps its runner exit and reason: {e84}")
        # tool failures
        r = p.run("run-all", "--dev-bin", dev, "--jobs", "5", "--out", str(p.tmp / "j5"))
        if r.returncode != 2:
            f.append(f"--jobs 5: exit {r.returncode}, expected 2")
        r = p.run("run-all", "--out", str(p.tmp / "nobins"))
        if r.returncode != 2:
            f.append(f"run without binaries: exit {r.returncode}, expected 2")
        r = p.run("run-all", "--dev-bin", dev, "--out", str(out))
        if r.returncode != 3:
            f.append(f"non-empty --out: exit {r.returncode}, expected 3")
        r = p.run("run-all", "--dev-bin", dev, "--only", "E77")
        if r.returncode != 2:
            f.append(f"--only unknown entry: exit {r.returncode}, expected 2")
    return PP.report(NAME, f, "dependency order, blocked_by, --only, exit classes")


if __name__ == "__main__":
    sys.exit(main())
