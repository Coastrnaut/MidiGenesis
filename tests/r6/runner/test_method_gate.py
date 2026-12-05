"""MG-666 governance.r6_runner_method_gate: a confirmatory entry naming a method absent from validated_methods.json is
refused as `not_run: method_not_validated` naming the method and no analysis runs; a method marked failed or a missing
list is refused the same way; --use-fallback runs the pre-named validated fallback as a logged deviation; an
unvalidated fallback is still refused; a census entry skips the gate."""
import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import plant as P  # noqa: E402

NAME = "r6_runner_method_gate"


def main():
    bins = P.bins_from_args()
    dev = str(Path(bins["midigenesis_studio_core"]).resolve().parent)
    f = []
    with P.Planted() as pl:
        d = pl.dry_dir("E92")
        r = pl.run("E92", "--dry-run")
        res = pl.read(d, "result.json")
        if r.returncode != 7 or res.get("reason") != "method_not_validated: unvalidated_test" or "primary" in res:
            f.append(f"absent method: exit {r.returncode} {res}")
        if "fallback analysis used" in pl.read(d, "deviations.md"):
            f.append("analysis ran despite the refusal")
        r = pl.run("E92", "--dry-run", "--use-fallback")
        res = pl.read(d, "result.json")
        man = pl.read(d, "manifest.json")
        dev_md = pl.read(d, "deviations.md")
        if r.returncode != 0 or res.get("outcome") != "support" or man.get("fallback_used") != "sign_test":
            f.append(f"fallback run: exit {r.returncode} {res.get('outcome')} {man.get('fallback_used')}")
        if "unvalidated_test refused" not in dev_md or "fallback sign_test used" not in dev_md:
            f.append(f"fallback deviation not logged: {dev_md}")
        if man.get("methods_refused") != ["unvalidated_test"] or man.get("method_gate") != "checked":
            f.append(f"manifest method gate: {man.get('method_gate')} {man.get('methods_refused')}")
        vm = pl.root / "scripts/experiments/validated_methods.json"
        doc = json.loads(vm.read_text(encoding="utf-8"))
        doc["methods"]["sign_test"]["status"] = "failed"
        vm.write_text(json.dumps(doc), encoding="utf-8")
        r = pl.run("E92", "--dry-run", "--use-fallback")
        if r.returncode != 7 or "method_not_validated" not in r.stdout:
            f.append(f"unvalidated fallback accepted: exit {r.returncode} {r.stdout}")
        doc["methods"]["wilcoxon_signed_rank_exact"]["status"] = "failed"
        vm.write_text(json.dumps(doc), encoding="utf-8")
        r = pl.run("E94", "--dry-run")
        res = pl.read(pl.dry_dir("E94"), "result.json")
        if r.returncode != 7 or res.get("reason") != "method_not_validated: wilcoxon_signed_rank_exact":
            f.append(f"failed method: exit {r.returncode} {res}")
        vm.unlink()
        r = pl.run("E94", "--dry-run")
        res = pl.read(pl.dry_dir("E94"), "result.json")
        if r.returncode != 7 or "wilcoxon_signed_rank_exact" not in res.get("reason", ""):
            f.append(f"missing validated list: exit {r.returncode} {res}")
        r = pl.run("E93", "--dev-bin", dev)
        man = pl.read(pl.dry_dir("E93"), "manifest.json")
        if r.returncode != 0 or man.get("method_gate") != "skipped":
            f.append(f"census did not skip the gate: exit {r.returncode} {man.get('method_gate')}")
    return P.report(NAME, f, "absent, failed, missing list, fallback, census skip")


if __name__ == "__main__":
    sys.exit(main())
