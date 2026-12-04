"""MG-666 governance.r6_claim_table_rules_frozen: the claim-table rules file states every required rule, its sha256
equals the runner's frozen record, and a registered run is refused as `not_run: rules_not_frozen` while the rules file
is missing or changed (dry runs record the state only)."""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import plant as P  # noqa: E402
from runner import RULES  # noqa: E402
from runner import freeze  # noqa: E402

NAME = "r6_claim_table_rules_frozen"
REQUIRED = (
    "Support predicate",
    "Holm-adjusted p",
    "`newly backed` needs at least one contrast entry with that family whose rule holds on the Holm-adjusted p and no "
    "contrast entry of that family whose outcome is contrary",
    "Any contrary outcome gives `measured: contrary`",
    "Only null outcomes give `measured: null`",
    "Census, check, by_construction and reanalysis entries never change a status",
    "Holm's m is the preregistered number of members: a member that ended not_run or not_estimable counts with p = 1 and\n  is named",
    "at least six reasons newly backed",
    "Holm across all registered primaries (m = the number of registered primaries with a claim\n  family)",
    "the per-reason families stay as they are",
    "never computes Holm",
)


def main():
    f = []
    text = " ".join((P.REPO / RULES).read_text(encoding="utf-8").split())
    f += [f"rules file lacks: {s!r}" for s in REQUIRED if " ".join(s.split()) not in text]
    frozen = freeze.read_frozen(P.REPO) or {}
    if (frozen.get("claim_table_rules") or {}).get("sha256") != freeze.rules_sha256(P.REPO):
        f.append("rules sha256 differs from the frozen record")
    bins = P.bins_from_args()
    with P.Planted(bins=bins, evidence=True, git=True) as pl:
        (pl.root / RULES).unlink()
        pl.commit()
        r = pl.run("E93", "--bin-root", str(pl.bin_root))
        res = pl.read(pl.result_dir("E93"), "result.json")
        if r.returncode != 7 or not res.get("reason", "").startswith("rules_not_frozen"):
            f.append(f"missing rules: exit {r.returncode} {res.get('reason')}")
    with P.Planted(bins=bins, evidence=True, git=True) as pl:
        p = pl.root / RULES
        p.write_text(p.read_text(encoding="utf-8") + "\nOne more rule.\n", encoding="utf-8")
        pl.commit()
        r = pl.run("E93", "--bin-root", str(pl.bin_root))
        res = pl.read(pl.result_dir("E93"), "result.json")
        if r.returncode != 7 or not res.get("reason", "").startswith("rules_not_frozen"):
            f.append(f"changed rules: exit {r.returncode} {res.get('reason')}")
    with P.Planted(rules=False) as pl:
        r = pl.run("E94", "--dry-run")
        man = pl.read(pl.dry_dir("E94"), "manifest.json")
        if r.returncode != 0 or man.get("claim_table_rules_frozen") is not False:
            f.append(f"dry run without rules: exit {r.returncode} {man.get('claim_table_rules_frozen')}")
    return P.report(NAME, f, f"{len(REQUIRED)} rule statements, frozen hash, missing and changed rules refused")


if __name__ == "__main__":
    sys.exit(main())
