"""MG-721 governance.r6_runner_refuses_unvalidated_method: with the generated scripts/experiments/validated_methods.json
in a planted root, (1) its method ids equal stats.VALIDATED_METHODS exactly; (2) a confirmatory entry naming an id
outside the list (the sensitivity-only `bca_ci`) is refused before the analysis as
`not_run: method_not_validated: bca_ci`; (3) an entry whose analysis runs a cluster bootstrap over fewer clusters
than the validated minimum is refused after the analysis as `method_not_validated: cluster_bootstrap_ci below <k>
clusters`; (4) the same analysis at the minimum passes the gate. Offline; nothing is written to the repository.

  python -I tests/r6/runner/test_unvalidated_method.py [--evidence FILE]
"""
import json
import shutil
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import plant as P  # noqa: E402
import stats as S  # noqa: E402  (plant.py put scripts/experiments on sys.path)
from tmpclean import cleanup_temp, remove_tree  # noqa: E402  (chore C11: temp folders removed, read-only files too)

NAME = "r6_runner_refuses_unvalidated_method"
CLUSTER_ANALYSIS = '''import _common
import stats as S

K = {k}


def analyze(ctx):
    clusters = [[0.4 + 0.01 * i, 0.6 - 0.01 * i] for i in range(K)]
    S.cluster_bootstrap_ci(clusters, resamples=200)
    return _common.contrast([0.4, 0.6, 0.3, 0.8, 0.5, 0.7, 0.2, 0.9, 0.45, 0.55, 0.35, 0.65], mde=0.83)
'''


def fixtures(tmp: Path) -> Path:
    """A copy of the runner fixtures whose E92 names bca_ci and whose E94 names cluster_bootstrap_ci."""
    fix = tmp / "fixtures"
    shutil.copytree(P.FIX, fix)
    text = (fix / "entries.md").read_text(encoding="utf-8")
    text = text.replace("wilcoxon_signed_rank_exact, unvalidated_test", "wilcoxon_signed_rank_exact, bca_ci")
    e94 = text.index("## E94")
    text = text[:e94] + text[e94:].replace("wilcoxon_signed_rank_exact, percentile_bootstrap_ci",
                                          "wilcoxon_signed_rank_exact, cluster_bootstrap_ci", 1)
    (fix / "entries.md").write_bytes(text.encode("utf-8"))
    return fix


def main(argv):
    evidence = Path(argv[argv.index("--evidence") + 1]) if "--evidence" in argv else None
    f, log = [], {}
    real = json.loads((P.REPO / "scripts/experiments/validated_methods.json").read_text(encoding="utf-8"))
    ids = set(real.get("methods", {}))
    if ids != set(S.VALIDATED_METHODS):
        f.append(f"validated_methods.json ids differ: missing {sorted(set(S.VALIDATED_METHODS) - ids)}, "
                 f"extra {sorted(ids - set(S.VALIDATED_METHODS))}")
    k = real["methods"].get("cluster_bootstrap_ci", {}).get("min_clusters")
    log["min_clusters"] = k
    # a two-stage resample inside another method is recorded too (FR-012 "directly or inside another method")
    cl = [[0.1 * i, 0.2 * i] for i in range(1, 6)]
    for name, call in (("hodges_lehmann", lambda: S.hodges_lehmann([], clusters=cl, resamples=50)),
                       ("bca_ci", lambda: S.bca_ci(None, clusters=cl, resamples=50)),
                       ("rank_biserial_row", lambda: S.rank_biserial_row([], clusters=cl, resamples=50))):
        S.CLUSTER_BOOTSTRAPS.clear()
        call()
        log[f"inside_{name}"] = list(S.CLUSTER_BOOTSTRAPS)
        if S.CLUSTER_BOOTSTRAPS != [5]:
            f.append(f"cluster resample inside {name} not recorded once with 5 clusters: {S.CLUSTER_BOOTSTRAPS}")
    tmp = Path(tempfile.mkdtemp(prefix="mg721-"))
    try:
        P.FIX = fixtures(tmp)
        with P.Planted() as pl:
            P.write(pl.root / "scripts/experiments/validated_methods.json", real)
            r = pl.run("E92", "--dry-run")
            res = pl.read(pl.dry_dir("E92"), "result.json")
            log["unlisted"] = {"exit": r.returncode, "reason": res.get("reason")}
            if r.returncode != 7 or res.get("reason") != "method_not_validated: bca_ci" or "primary" in res:
                f.append(f"unlisted id not refused before the analysis: exit {r.returncode} {res}")
            if k is None:
                f.append("cluster_bootstrap_ci has no validated cluster count; the gate cannot be exercised")
            else:
                analysis = pl.root / "scripts/experiments/e94/analysis.py"
                for clusters, want in ((k - 1, "refused"), (k, "passed")):
                    # same size and same second as the previous write: drop the cached bytecode so it is not reused
                    remove_tree(analysis.parent / "__pycache__")
                    analysis.write_bytes(CLUSTER_ANALYSIS.format(k=clusters).encode("utf-8"))
                    r = pl.run("E94", "--dry-run")
                    d = pl.dry_dir("E94")
                    res = pl.read(d, "result.json")
                    log[f"clusters_{clusters}"] = {"exit": r.returncode, "outcome": res.get("outcome"),
                                                   "reason": res.get("reason")}
                    if want == "refused":
                        if (r.returncode != 7 or res.get("reason") !=
                                f"method_not_validated: cluster_bootstrap_ci below {k} clusters"):
                            f.append(f"{clusters} clusters not refused: exit {r.returncode} {res}")
                        if "cluster_bootstrap_ci below" not in pl.read(d, "deviations.md"):
                            f.append("the withheld result is not logged in deviations.md")
                    elif r.returncode != 0 or res.get("outcome") != "support":
                        f.append(f"{clusters} clusters (the minimum) refused: exit {r.returncode} {res}")
    finally:
        cleanup_temp(tmp)
    if evidence:
        evidence.parent.mkdir(parents=True, exist_ok=True)
        evidence.write_bytes((json.dumps({"test": NAME, "failures": f, "runs": log}, indent=2, sort_keys=True)
                              + "\n").encode("utf-8"))
    return P.report(NAME, f, "id set, unlisted id, below and at the validated cluster count")


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
