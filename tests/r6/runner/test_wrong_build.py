"""MG-666 governance.r6_runner_wrong_build: a registered run is refused as `not_run: wrong_build` when the binaries
report another source commit than the R6-230 evidence-build record, when the record is missing, when a CLI the record
lists is missing, or when the configuration the entry declares is missing from the record or from --bin-root."""
import json
import shutil
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import plant as P  # noqa: E402

NAME = "r6_runner_wrong_build"


def refused(pl, f, label, needle):
    r = pl.run("E93", "--bin-root", str(pl.bin_root))
    d = pl.result_dir("E93")
    res = pl.read(d, "result.json") if (d / "result.json").is_file() else {}
    if r.returncode != 7 or not res.get("reason", "").startswith("wrong_build") or needle not in res.get("reason", ""):
        f.append(f"{label}: exit {r.returncode} {res.get('reason')} {r.stderr[-300:]}")
    elif "primary" in res or any(x.get("kind") == "call" for x in
                                 map(json.loads, filter(None, pl.read(d, "attempts.jsonl").splitlines()))):
        f.append(f"{label}: the analysis ran on a wrong build")


def main():
    bins = P.bins_from_args()
    f = []
    with P.Planted(bins=bins, evidence=True, git=True, record_overrides={"source_commit": "0" * 40}) as pl:
        refused(pl, f, "other source commit", "source_commit")
    with P.Planted(bins=bins, evidence=False, git=True) as pl:
        refused(pl, f, "missing record", "evidence-build.json missing")
    with P.Planted(bins=bins, evidence=True, git=True,
                   record_overrides={"release.clis": ["midigenesis", "midigenesis_studio_core", "midigenesis_ws"]}) as pl:
        refused(pl, f, "missing CLI", "midigenesis_ws missing")
    with P.Planted(bins=bins, evidence=True, git=True) as pl:
        shutil.rmtree(pl.bin_root / "release")
        (pl.bin_root / "core-release").mkdir()
        refused(pl, f, "missing configuration folder", "configuration folder release missing")
    with P.Planted(bins=bins, evidence=True, git=False) as pl:
        rec = pl.root / "docs/lab/engineering/rounds/round6/evidence-build.json"
        doc = json.loads(rec.read_text(encoding="utf-8"))
        doc["configurations"] = {"core-release": doc["configurations"]["release"]}
        rec.write_text(json.dumps(doc), encoding="utf-8")
        pl.commit()
        refused(pl, f, "configuration not in the record", "configuration release not in the evidence-build record")
    return P.report(NAME, f, "other commit, missing record, missing CLI, missing configuration")


if __name__ == "__main__":
    sys.exit(main())
