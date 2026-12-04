"""MG-666 governance.r6_runner_null_report: a planted no-effect contrast gives outcome null with estimate, interval,
raw p and the MDE stated; a planted no-data entry gives not_estimable with its reason and coverage table and never the
null wording; an analysis result without the MDE is rejected (exit 5, not_run: invalid_result naming mde)."""
import json
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import plant as P  # noqa: E402

NAME = "r6_runner_null_report"
NULL_WORDING = re.compile(r"\bnull\b|not distinguished", re.I)


def main():
    f = []
    with P.Planted() as pl:
        r = pl.run("E90", "--dry-run")
        res = pl.read(pl.dry_dir("E90"), "result.json")
        md = pl.read(pl.dry_dir("E90"), "result.md")
        p = res.get("primary", {})
        if r.returncode != 0 or res.get("outcome") != "null":
            f.append(f"E90: exit {r.returncode} outcome {res.get('outcome')}")
        for k in ("estimate", "interval", "p_raw", "mde", "n"):
            if p.get(k) is None:
                f.append(f"E90 primary.{k} missing")
        if not (isinstance(p.get("p_raw"), float) and p["p_raw"] >= 0.05):
            f.append(f"E90 raw p {p.get('p_raw')}")
        if "MDE at the achieved n: 0.83" not in md:
            f.append("E90 result.md does not state the MDE")
        if "if no effect at the stated MDE" not in (res.get("paper_consequence") or ""):
            f.append("E90 paper consequence not quoted from the entry")

        r = pl.run("E91", "--dry-run")
        res = pl.read(pl.dry_dir("E91"), "result.json")
        md = pl.read(pl.dry_dir("E91"), "result.md")
        if r.returncode != 0 or res.get("outcome") != "not_estimable":
            f.append(f"E91: exit {r.returncode} outcome {res.get('outcome')}")
        if "arm B" not in (res.get("reason") or "") or len(res.get("coverage") or []) != 2:
            f.append(f"E91 reason/coverage: {res.get('reason')} {res.get('coverage')}")
        if NULL_WORDING.search(md):
            f.append("E91 result.md uses the null wording")
        if res.get("paper_consequence") is not None:
            f.append("E91 quotes a paper consequence")
        ex = [json.loads(x) for x in pl.read(pl.dry_dir("E91"), "attempts.jsonl").splitlines() if '"exclusion"' in x]
        if len(ex) != 1 or "pre-declared" not in ex[0].get("reason", "") or res.get("exclusions") != 1:
            f.append(f"E91 exclusion not logged: {ex} {res.get('exclusions')}")
        if pl.read(pl.dry_dir("E91"), "manifest.json").get("exclusions") != 1:
            f.append("E91 manifest exclusion count")
        if "| arm | recorded | required |" not in md or "Not estimable" not in md.replace("not estimable", "Not estimable"):
            f.append("E91 coverage table not rendered")

        r = pl.run("E97", "--dry-run")
        res = pl.read(pl.dry_dir("E97"), "result.json")
        md = pl.read(pl.dry_dir("E97"), "result.md")
        if r.returncode != 5 or res.get("outcome") != "not_run" or "invalid_result" not in res.get("reason", ""):
            f.append(f"E97 missing MDE accepted: exit {r.returncode} {res}")
        if "mde" not in res.get("reason", ""):
            f.append("E97 refusal does not name the MDE")
        if NULL_WORDING.search(md):
            f.append("E97 result.md uses the null wording for a not_run")
    return P.report(NAME, f, "null with MDE, not_estimable wording, missing MDE rejected")


if __name__ == "__main__":
    sys.exit(main())
