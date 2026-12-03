"""MG-121 follow-up (paper/code mismatch item 13): `midigenesis analyze --all` reports every catalogue metric.

Usage: analyze_all_check.py CLI_EXE FILE REGISTRY_JSON
Runs the real CLI twice on FILE. The default output keeps the 39 baseline metrics; `--all` reports one entry per
metric of the registry export (docs/metrics/metric-registry.json, kept in sync by core.metric_baseline), with the same
entry shape, ids equal to the registry ids, `metricCount` equal to the registry count, and the same keys in the same
order on a second run. `analyze --all FILE` (flag first) gives the same result. Prints "analyze_all_check: OK
metrics=N" on success; exits 1 with "FAIL ..." lines otherwise. Standard library only; offline.
"""
import json
import subprocess
import sys

FAILS = []


def check(cond, what):
    if not cond:
        FAILS.append(what)
        print("FAIL " + what)


def analyze(args):
    p = subprocess.run(args, capture_output=True, timeout=300)
    out = p.stdout.decode("utf-8", "replace")
    if p.returncode != 0:
        check(False, "exit %d for %s: %s" % (p.returncode, " ".join(args[1:]), p.stderr.decode("utf-8", "replace").strip()))
        return {}, out
    return json.loads(out), out


def main(argv):
    if len(argv) != 4:
        print(__doc__)
        return 2
    exe, path, registry_path = argv[1], argv[2], argv[3]
    with open(registry_path, encoding="utf-8") as f:
        registry = json.load(f)
    ids = [m["id"] for m in registry["metrics"]]
    count = registry["count"]
    check(len(ids) == count, "registry export lists %d ids but count is %d" % (len(ids), count))

    default, _ = analyze([exe, "analyze", path])
    check(len(default.get("metrics", {})) == registry["baseline_count"],
          "default analyze reports %d metrics, expected the %d baseline metrics" % (len(default.get("metrics", {})), registry["baseline_count"]))
    check("metricCount" not in default, "default analyze output gained metricCount (must stay unchanged)")

    full, raw1 = analyze([exe, "analyze", path, "--all"])
    metrics = full.get("metrics", {})
    check(len(metrics) == count, "analyze --all reports %d metrics, the catalogue has %d" % (len(metrics), count))
    check(full.get("metricCount") == count, "metricCount %r != catalogue size %d" % (full.get("metricCount"), count))
    check(sorted(metrics) == sorted(ids), "analyze --all ids differ from the registry ids: missing %s extra %s" %
          (sorted(set(ids) - set(metrics))[:5], sorted(set(metrics) - set(ids))[:5]))
    for mid, e in metrics.items():
        if sorted(e) != ["confidence", "explanation", "unknown", "value"]:
            check(False, "metric %s has keys %s, expected the default entry shape" % (mid, sorted(e)))
            break
    for mid, e in default.get("metrics", {}).items():
        if metrics.get(mid) != e:
            check(False, "baseline metric %s differs between default and --all" % mid)
            break
    for key in ("melodySource", "songMetrics", "composite", "hardGatePassed", "note"):
        check(key in full, "analyze --all lost the %s block" % key)

    again, raw2 = analyze([exe, "analyze", "--all", path])
    check(list(again.get("metrics", {})) == list(metrics), "metric order differs between two --all runs")
    check(raw1 == raw2, "analyze --all output is not identical across runs and flag positions")

    if FAILS:
        return 1
    print("analyze_all_check: OK metrics=%d" % len(metrics))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
