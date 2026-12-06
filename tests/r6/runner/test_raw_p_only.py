"""MG-666 governance.r6_runner_raw_p_only: the result of a planted inferential entry holds its raw p and no
Holm-adjusted or adjusted value; an analysis returning a Holm-adjusted primary p is rejected (exit 5) naming the key;
the runner code never calls Holm (freeze.py imports the statistics package only for the MG-705 power gate)."""
import json
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import plant as P  # noqa: E402

NAME = "r6_runner_raw_p_only"
ADJ = re.compile(r"holm|adjust", re.I)


def keys(o):
    if isinstance(o, dict):
        for k, v in o.items():
            yield k
            yield from keys(v)
    elif isinstance(o, list):
        for v in o:
            yield from keys(v)


def main():
    f = []
    with P.Planted() as pl:
        r = pl.run("E94", "--dry-run")
        res = pl.read(pl.dry_dir("E94"), "result.json")
        p = res.get("primary", {})
        if r.returncode != 0 or res.get("outcome") != "support":
            f.append(f"E94: exit {r.returncode} {res.get('outcome')}")
        if not (isinstance(p.get("p_raw"), float) and p["p_raw"] < 0.05) or p.get("support_predicate_raw") is not True:
            f.append(f"E94 raw p / raw predicate: {p.get('p_raw')} {p.get('support_predicate_raw')}")
        bad = [k for k in keys(res) if ADJ.search(str(k))]
        if bad:
            f.append(f"adjusted keys in the result: {bad}")
        r = pl.run("E95", "--dry-run")
        res = pl.read(pl.dry_dir("E95"), "result.json")
        if r.returncode != 5 or res.get("outcome") != "not_run" or "primary.holm_p" not in res.get("reason", ""):
            f.append(f"E95 Holm p accepted: exit {r.returncode} {res}")
        if any(ADJ.search(str(k)) for k in keys(res)):
            f.append("E95 rejected result still carries an adjusted key")
    for src in (P.REPO / "scripts/experiments/run_experiment.py", P.REPO / "scripts/experiments/freeze.py"):
        code = "\n".join(ln.split("#", 1)[0] for ln in src.read_text(encoding="utf-8").splitlines())
        if src.name == "freeze.py":
            # MG-705: freeze.py imports the package for the power gate only; it may use nothing else from it.
            used = set(re.findall(r"\bstats\.(\w+)", code))
            if re.search(r"\bholm\s*\(", code) or re.search(r"from\s+stats", code) or \
                    not used <= {"size_entry", "freeze_problem"}:
                f.append(f"freeze.py calls Holm or uses the statistics package beyond the power gate: {sorted(used)}")
        elif re.search(r"\bholm\s*\(", code) or re.search(r"import\s+stats|from\s+stats", code):
            f.append(f"{src.name} calls Holm or imports the statistics package")
    return P.report(NAME, f, "raw p recorded, Holm-adjusted primary rejected, no Holm call in the runner")


if __name__ == "__main__":
    sys.exit(main())
