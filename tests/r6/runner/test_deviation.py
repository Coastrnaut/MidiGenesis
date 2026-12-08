"""MG-706 (R6-126) deviation report tests.

  python -I tests/r6/runner/test_deviation.py planted [--evidence FILE]   governance.r6_deviation_planted
  python -I tests/r6/runner/test_deviation.py report                      governance.r6_deviation_report

planted: every planted run in planted_deviations/ (one per Round 5 class D1-D10, the plan items X1-X6 in extras.json,
and clean.json) gives exactly its expected classes and severities; clean gives none.
report: on a planted runner root (tests/r6/runner/plant.py) a dry run writes the generated section (none, internal
registry, outcome and exit unchanged, `stats` lines logged); a planted declaration gives D1 without changing the
outcome; `deviations --write` keeps hand notes and restores a deleted finding, appends to a file without markers;
`deviation-summary` writes the table and the registry statement; exit codes 0/2/3; the stats call log records only
outermost calls; the runner imports no network module."""
import json
import re
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[2]
sys.path.insert(0, str(REPO / "scripts" / "experiments"))
sys.path.insert(0, str(HERE))
import plant as P  # noqa: E402
import oracle_runner  # noqa: E402  (MG-963: the deviation report names from the evidence.r7_oracle_runner export)

PLANTED = HERE / "planted_deviations"


def planted(argv):
    f, rows = [], []
    for path in sorted(PLANTED.glob("*.json")):
        fx = json.loads(path.read_text(encoding="utf-8"))
        rep = oracle_runner.load().deviation_report(fx)
        got = [[x["class"], x["severity"]] for x in rep["findings"]]
        want = [list(x) for x in fx["expect"]]
        ok = got == want
        rows.append({"fixture": path.name, "expected": want, "found": got, "pass": ok})
        if not ok:
            f.append(f"{path.name}: expected {want}, found {got} ({[x['detail'] for x in rep['findings']]})")
        if rep["counts"] != {s: sum(w[1] == s for w in want) for s in ("major", "minor")}:
            f.append(f"{path.name}: counts {rep['counts']}")
        if "no third-party registry" not in rep["registry"]:
            f.append(f"{path.name}: registry statement missing")
    classes = {c for r in rows for c, _ in r["expected"]}
    need = {f"D{i}" for i in range(1, 11)} | {f"X{i}" for i in range(1, 7)}
    if classes != need:
        f.append(f"planted classes {sorted(classes)} != {sorted(need)}")
    if "--evidence" in argv:
        out = Path(argv[argv.index("--evidence") + 1])
        out.parent.mkdir(parents=True, exist_ok=True)
        out.write_bytes((json.dumps({"schema": "midigenesis.r6.deviation_selftest.v1", "fixtures": rows,
                                     "pass": not f}, indent=2, sort_keys=True) + "\n").encode("utf-8"))
    return P.report("r6_deviation_planted", f, f"{len(rows)} planted runs, classes D1-D10 and X1-X6, clean none")


def between(text):
    b, e = text.index(oracle_runner.load().SECTION_BEGIN), text.index(oracle_runner.load().SECTION_END) + len(oracle_runner.load().SECTION_END)
    return text[:b], text[b:e], text[e:]


def report():
    f = []
    # the statistics call log keeps outermost calls only and leaves results unchanged
    import stats as S
    S.CALLS.clear()
    rho = S.spearman([1, 2, 3, 4, 5], [2, 1, 4, 3, 5])
    S.spearman_bootstrap_ci([1, 2, 3, 4, 5, 6], [2, 1, 4, 3, 6, 5], resamples=200)
    S.median([1, 2, 3])
    if [c["method"] for c in S.CALLS] != ["spearman", "percentile_bootstrap_ci"] or abs(rho - 0.8) > 1e-12:
        f.append(f"stats call log: {S.CALLS} rho {rho}")
    with P.Planted() as pl:
        d = pl.dry_dir("E94")
        r = pl.run("E94", "--dry-run")
        text = pl.read(d, "deviations.md")
        lines = [json.loads(x) for x in pl.read(d, "attempts.jsonl").splitlines() if x.strip()]
        if r.returncode != 0 or pl.read(d, "result.json").get("outcome") != "support":
            f.append(f"clean run: exit {r.returncode} {r.stderr[-300:]}")
        if oracle_runner.load().SECTION_BEGIN not in text or "\nnone\n" not in between(text)[1] or \
                "Registry: internal. Entry E94" not in text or "no third-party registry" not in text:
            f.append(f"clean section: {text}")
        stats_lines = [x["method"] for x in lines if x["kind"] == "stats"]
        if stats_lines != ["wilcoxon_signed_rank_exact", "percentile_bootstrap_ci"]:
            f.append(f"stats lines: {stats_lines}")
        if [x["seq"] for x in lines] != list(range(1, len(lines) + 1)):
            f.append("attempt sequence not contiguous")
        r = pl.run("E90", "--dry-run")  # a second entry, clean, for the summary
        clean_copy = pl.dry_dir("E90")
        if r.returncode != 0:
            f.append(f"E90 run: exit {r.returncode}")
        # a planted declaration: arm B declared, the analysis reports no achieved arms -> D1, outcome unchanged
        P.write(pl.root / "scripts/experiments/e94/declared.json",
                {"schema": "midigenesis.r6.declared.v1", "arms": {"B": 12}})
        r = pl.run("E94", "--dry-run")
        text = pl.read(d, "deviations.md")
        if r.returncode != 0 or pl.read(d, "result.json").get("outcome") != "support":
            f.append(f"D1 run changed the outcome: exit {r.returncode}")
        if "- D1 (major) comparison_not_run: arm B declared n 12, achieved 0" not in text:
            f.append(f"D1 not reported: {text}")
        # hand notes kept, a deleted finding restored
        head, section, _ = between(text)
        edited = head + section.replace("- D1 (major) comparison_not_run: arm B declared n 12, achieved 0\n", "") + \
            "\n\n## Notes by the analyst\n\nArm B was dropped; see the lab note.\r\n"
        (d / "deviations.md").write_bytes(edited.encode("utf-8"))
        r = pl.run("deviations", str(d), "--write")
        after = (d / "deviations.md").read_bytes().decode("utf-8")
        h2, s2, t2 = between(after)
        if r.returncode != 0 or h2 != head or t2 != between(edited)[2] or s2 != section:
            f.append(f"regenerate: exit {r.returncode}\n{after}")
        rep = json.loads(r.stdout)
        if rep.get("schema") != "midigenesis.r6.deviations.v1" or rep["counts"] != {"major": 1, "minor": 0}:
            f.append(f"report json: {rep}")
        # a file without markers gets the section appended
        (d / "deviations.md").write_bytes(b"# Deviations E94\n\nwritten before MG-706\n")
        r = pl.run("deviations", str(d), "--write")
        after = (d / "deviations.md").read_bytes().decode("utf-8")
        if not after.startswith("# Deviations E94\n\nwritten before MG-706\n\n" + oracle_runner.load().SECTION_BEGIN) or \
                not after.endswith(oracle_runner.load().SECTION_END + "\n"):
            f.append(f"append without markers: {after}")
        # a missing run file is named, never turned into a finding
        gone = pl.tmp / "no-result"
        gone.mkdir()
        (gone / "manifest.json").write_bytes((d / "manifest.json").read_bytes())
        r = pl.run("deviations", str(gone))
        rep = json.loads(r.stdout) if r.returncode == 0 else {}
        if rep.get("not_checked", [])[:2] != ["result.json (missing or unreadable)",
                                               "attempts.jsonl (missing or unreadable)"]:
            f.append(f"missing files not named: {rep}")
        # round summary
        out = pl.tmp / "summary.md"
        r = pl.run("deviation-summary", str(clean_copy), str(d), "--out", str(out))
        summary = out.read_text(encoding="utf-8") if out.is_file() else ""
        if r.returncode != 0 or not re.search(r"^\| E90 \| \w+ \| 0 \| 0 \| none \|$", summary, re.M) or \
                "| E94 | support | 1 | 0 | D1 |" not in summary or "no third-party registry" not in summary:
            f.append(f"summary: exit {r.returncode}\n{summary}")
        # exit codes
        for args, want in ((("deviations",), 2), (("deviation-summary",), 2),
                           (("deviations", str(pl.tmp / "missing")), 3)):
            r = pl.run(*args)
            if r.returncode != want:
                f.append(f"{args[0]} exit {r.returncode}, want {want}")
    code = "\n".join(ln.split("#", 1)[0] for ln in
                     (REPO / "scripts/experiments/run_experiment.py").read_text(encoding="utf-8").splitlines())
    # the E15 endpoint poller imports socket for its address-family constants only; no connection is ever made
    if re.search(r"^\s*(import|from)\s+(http|urllib|requests|ssl)\b|\bsocket\.(socket|create_connection)\(|"
                 r"\.connect\(|urlopen\(", code, re.M):
        f.append("the runner imports a network client or opens a connection")
    return P.report("r6_deviation_report", f, "section, D1 beside an unchanged outcome, hand notes kept, summary")


if __name__ == "__main__":
    mode = sys.argv[1] if len(sys.argv) > 1 else ""
    if mode == "planted":
        sys.exit(planted(sys.argv[2:]))
    if mode == "report":
        sys.exit(report())
    print("usage: test_deviation.py planted [--evidence FILE] | report", file=sys.stderr)
    sys.exit(2)
