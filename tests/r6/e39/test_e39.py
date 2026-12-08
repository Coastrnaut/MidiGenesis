"""research.r6_e39 (MG-822, R6-128): the E39 specification curve over the confirmatory primaries, pre-built on planted
tables (the run of record waits for MG-769 and every listed primary).

analyze() runs in-process on a planted root (a registry with one claim-reason family and an exploratory one, planted
source results and raw tables): the controls are labelled robust and fragile and zero handling moves the fragile one
most (SC-001, US2/AC1); a mislabelled control voids the run (FR-007); a missing raw table, a hash mismatch, a frozen
not_estimable source and an unlisted raw table make that primary not_run with its reason while the others are analysed
(US1/AC3); a dimension the source skips is listed (US2/AC2); every registry primary appears in `per` or `not_run`
(SC-002); the result has no p-value and no adjusted value, family null, moves [] (FR-006); source files are unchanged
(SC-003). Then the registered entry runs through the repository's runner on a planted root (dry run, no binary, never of
record). Offline only."""
import ast
import hashlib
import importlib.util
import json
import os
import shutil
import sys
import tempfile
import types
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "runner"))
import entry_plant as EP  # noqa: E402
import oracle_runner  # noqa: E402  (MG-963: moved runner names from the evidence.r7_oracle_runner export)
import freeze  # noqa: E402  (scripts/experiments, put on the path by entry_plant)

ANALYSIS = Path(os.environ["MG_R7_ORACLE"]) / "scripts" / "experiments" / "e39" / "analysis.py"  # MG-942: oracle export
CONTROLS = EP.REPO / "tests" / "r6" / "e39" / "controls"


def load():
    spec = importlib.util.spec_from_file_location("e39_analysis", ANALYSIS)
    mod = importlib.util.module_from_spec(spec)
    sys.path.insert(0, str(ANALYSIS.parent))
    spec.loader.exec_module(mod)
    return mod


def write(path, obj):
    path.parent.mkdir(parents=True, exist_ok=True)
    data = (json.dumps(obj, indent=1) + "\n").encode("utf-8")
    path.write_bytes(data)
    return hashlib.sha256(data).hexdigest()


def plant_source(root, entry, raw=None, estimate=2.0, outcome="support", listed=True, sha=None, declared=None):
    folder = root / "docs/lab/engineering/rounds/round6/results" / f"E-{entry[1:]}"
    write(folder / "result.json", {"entry": entry, "outcome": outcome, "primary": {"estimate": estimate, "p_raw": 0.01}})
    man = {"entry": entry, "outcome": outcome}
    if declared:  # C13: the source runner declares its primary not representable
        man["raw_tables"] = {"not_representable": declared}
    if raw is not None:
        got = write(folder / "raw.json", raw)
        if listed:
            man["raw_tables"] = {"raw.json": sha or got}
    write(folder / "manifest.json", man)


def planted_root(tmp, swap=False):
    root = tmp / "root"
    for name in ("robust", "fragile"):
        dest = root / "tests/r6/e39/controls" / f"{name}.json"
        dest.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(CONTROLS / f"{({'robust': 'fragile', 'fragile': 'robust'}[name] if swap else name)}.json", dest)
        if swap:  # the files keep their expected labels: the content is the other control's
            c = json.loads(dest.read_text(encoding="utf-8"))
            c["expected_label"] = name
            dest.write_text(json.dumps(c), encoding="utf-8")
    (root / "scripts/experiments").mkdir(parents=True, exist_ok=True)
    shutil.copyfile(EP.REPO / "scripts/experiments/validated_methods.json",
                    root / "scripts/experiments/validated_methods.json")
    write(root / "scripts/experiments/multiplicity_registry.json", {"families": {
        "C01-R1": {"kind": "confirmatory", "members": ["E02.primary", "E03.primary", "E04.primary"]},
        "C02-R2": {"kind": "confirmatory", "members": ["E05.primary", "E06.primary", "E08.primary", "E10.primary"]},
        "C03-R1": {"kind": "confirmatory", "members": ["E32.primary", "E50.primary", "E59.primary", "E63.primary"]},
        "E02:exploratory": {"kind": "exploratory", "members": ["E02.secondary_x"]}}})
    robust = json.loads((CONTROLS / "robust.json").read_text(encoding="utf-8"))["raw"]
    unpaired = dict(robust, skipped=["zeros"])
    plant_source(root, "E02", robust)                              # labelled robust
    plant_source(root, "E03")                                      # no raw table
    plant_source(root, "E04", robust, sha="0" * 64)                # hash mismatch with the manifest
    plant_source(root, "E05", unpaired)                            # zero handling skipped
    plant_source(root, "E06", robust, outcome="not_estimable")     # frozen not_estimable: no sign
    plant_source(root, "E08", robust, listed=False)                # raw table not listed in the manifest
    plant_source(root, "E10", robust, estimate=0.0)                # frozen estimate exactly zero
    # C13: substitute test level with one zero unit; a declared not-representable primary; E32 has no runner (pending
    # reason); a frozen estimate within 1e-12 of zero has sign zero
    zero_rows = [dict(r, values={"default": 0.0}) if r["unit"] == "u00" else r for r in robust["rows"]]
    plant_source(root, "E50", dict(robust, rows=zero_rows, preregistered=dict(robust["preregistered"], test="permutation")))
    plant_source(root, "E59", declared="two-sample AUC (planted)")
    plant_source(root, "E63", robust, estimate=5e-13)
    write(root / "docs/lab/engineering/rounds/round6/evidence-release/family-table.json", {"families": [
        {"family": "C01-R1", "members": [{"id": "E02", "adjusted_p": 0.03}]}]})
    return root


def robust_raw():
    return json.loads((CONTROLS / "robust.json").read_text(encoding="utf-8"))["raw"]


def tree(folder):
    return {p.relative_to(folder).as_posix(): hashlib.sha256(p.read_bytes()).hexdigest()
            for p in sorted(folder.rglob("*")) if p.is_file()}


def main(argv=None) -> int:
    EP.args(argv)
    c = EP.Checks("r6_e39")
    mod = load()
    c.expect(mod.RESAMPLES == 1999 and mod.LEVELS == {
        "aggregation": ["seed_mean", "seed_median", "first_seed"], "zeros": ["drop", "pratt"],
        "exclusions": ["as_registered", "failures_as_failures"], "unknown": ["exclude", "pessimistic", "incomparable"],
        "test": ["wilcoxon", "sign", "permutation"], "interval": ["percentile", "cluster_percentile"]},
        "E39's six frozen dimensions and levels (216 specifications), 1,999 resamples")
    mod.RESAMPLES = 99  # in-process cases only; the runner dry run below keeps 1,999
    with tempfile.TemporaryDirectory() as td:
        tmp = Path(td)
        root = planted_root(tmp)
        sources = tree(root / "docs/lab/engineering/rounds/round6/results")
        out = tmp / "out"
        res = mod.analyze(types.SimpleNamespace(root=root, out_dir=out))
        ctl = res["controls"]
        c.expect(ctl["robust"]["label"] == "robust" and ctl["fragile"]["label"] == "fragile",
                 f"SC-001 controls labelled robust and fragile: {ctl}")
        c.expect(ctl["fragile"]["most_influential_dimension"] == "zeros",
                 f"US2/AC1 zero handling moves the fragile control most: {ctl['fragile']}")
        per = {r["entry"]: r for r in res["primary"]["per"]}
        nr = {r["entry"]: r["reason"] for r in res["not_run"]}
        c.expect(res["outcome"] == "support" and per["E02"]["label"] == "robust" and per["E02"]["share"] == 1.0
                 and per["E02"]["n"] == 216 and not per["E02"]["sampled"], f"E02 labelled robust over 216: {per}")
        c.expect(nr.get("E03") == "no raw table" and "differs from the source manifest" in nr.get("E04", "")
                 and "not_estimable" in nr.get("E06", "") and "not listed" in nr.get("E08", ""),
                 f"US1/AC3 per-primary not_run with reasons: {nr}")
        c.expect(per["E10"]["label"] == "not_estimable" and per["E10"]["share"] is None,
                 "a frozen estimate of exactly zero has no sign: share not_estimable")
        c.expect(res["secondary"]["E05"]["skipped_dimensions"] == ["zeros"] and per["E05"]["n"] == 108,
                 f"US2/AC2 a skipped dimension is listed (108 specifications): {res['secondary'].get('E05')}")
        keys = {r["key"] for r in res["primary"]["per"]} | {r["key"] for r in res["not_run"]}
        c.expect(keys == {"E02.primary", "E03.primary", "E04.primary", "E05.primary", "E06.primary", "E08.primary",
                          "E10.primary", "E32.primary", "E50.primary", "E59.primary", "E63.primary"},
                 f"SC-002 every claim-reason member appears once, exploratory ones not: {keys}")
        cov = {r["entry"]: r for r in res["not_covered"]}
        c.expect(nr.get("E59", "").startswith("not representable: two-sample AUC (planted)") and "M-2" in nr["E59"]
                 and nr.get("E32", "").startswith("not representable: no runner on main yet") and set(cov) ==
                 {"E32", "E59"} and all(r["m2"] == "mixed" for r in cov.values()),
                 f"C13 condition 4: not-representable primaries named with their reason, mixed under M-2: {cov}")
        c.expect(per["E63"]["label"] == "not_estimable" and per["E63"]["share"] is None,
                 "C13 condition 3: a frozen estimate within 1e-12 of zero has sign zero, never rounded to a sign")
        z63 = res["secondary"]["E63"].get("zero_differences")
        c.expect(isinstance(z63, int) and not isinstance(z63, bool),
                 f"chore C20: the sign-zero case (E63, 5e-13) still carries an integer zero_differences: {z63!r}")
        c.expect("substitute test level" in res["secondary"]["E50"].get("substitute_test_level", "") and
                 res["secondary"]["E50"]["zero_differences"] == 1 and res["secondary"]["E02"]["zero_differences"] == 0
                 and "MG-714 uses one zeros choice" in res["zeros_note"],
                 f"C13 conditions 1-2: zero differences counted, zeros disclosed, E50 substitute level labelled: "
                 f"{res['secondary'].get('E50')}")
        # chore C29 item 3: a seed-median primary with 3 zero pairs (seeds 0, 0, 3: median 0, mean 1) and one unit whose
        # mean is zero but median is not (-2, 1, 1); the old seed-mean count gave 1, the preregistered median gives 3
        seeds = (20261203, 20261204, 20261205)
        med = [{"unit": u, "cluster": "k0", "seed": s, "status": "ok", "values": {"default": v}}
               for u, vals in (("z1", (0.0, 0.0, 3.0)), ("z2", (0.0, 3.0, 0.0)), ("z3", (2.0, 0.0, 0.0)),
                               ("m1", (-2.0, 1.0, 1.0)), ("p1", (1.0, 2.0, 3.0)), ("p2", (2.0, 2.5, 3.0)))
               for s, v in zip(seeds, vals)]
        med_raw = dict(robust_raw(), rows=med, preregistered=dict(robust_raw()["preregistered"], aggregation="seed_median"))
        med_decl, _ = mod.declaration("E50", "E50.primary", med_raw, "0" * 64, None)
        z_med = mod.zero_differences(med_decl, med)
        c.expect(z_med == 3, f"chore C29: 3 zero pairs under the preregistered seed median are counted as 3: {z_med}")
        s = res["secondary"]["E02"]
        c.expect(all(k in s for k in ("significant_share", "median_effect", "effect_range", "most_influential_dimension",
                                      "label_changes", "classes")), f"FR-005 secondaries reported: {sorted(s)}")
        p = freeze.result_p_problems(res, types.SimpleNamespace(id="E39"),
                                     json.loads((EP.REPO / "scripts/experiments/multiplicity_registry.json")
                                                .read_text(encoding="utf-8")))
        c.expect(not p and "p_raw" not in res["primary"] and res["family"] is None and res["moves"] == [],
                 f"FR-006 no p-value, no adjusted value, family null, moves []: {p}")
        c.expect(tree(root / "docs/lab/engineering/rounds/round6/results") == sources,
                 "SC-003 source results, manifests and raw tables unchanged")
        beside = json.loads((out / "frozen-beside.json").read_text(encoding="utf-8"))
        c.expect({r["entry"]: r["holm_adjusted_p"] for r in beside["rows"]}.get("E02") == 0.03,
                 "the Holm-adjusted p is shown beside the label, read-only (frozen-beside.json)")
        e02 = next(r for r in beside["rows"] if r["entry"] == "E02")
        c.expect(e02["frozen_p_raw"] == 0.01 and e02["frozen_estimate"] == 2.0,
                 f"C13 condition 1: the frozen estimate and raw p come from the source's result.json: {e02}")
        c.expect((out / "curves" / "E02.json").is_file() and (out / "curves" / "E02.svg").is_file(),
                 "curves/ENN.json and .svg written")
        res = mod.analyze(types.SimpleNamespace(root=planted_root(tmp / "swap", swap=True), out_dir=tmp / "out2"))
        c.expect(res["outcome"] == "not_estimable" and res["reason"].startswith("void: control mislabelled"),
                 f"FR-007 a mislabelled control voids the run: {res.get('reason')}")
        empty = planted_root(tmp / "empty")
        write(empty / "scripts/experiments/multiplicity_registry.json", {"families": {
            "C01-R1": {"kind": "confirmatory", "members": ["E03.primary"]}}})
        res = mod.analyze(types.SimpleNamespace(root=empty, out_dir=tmp / "out3"))
        c.expect(res["outcome"] == "not_estimable" and "no primary could be analysed" in res["reason"]
                 and res["coverage"], f"FR-010 nothing analysable -> not_estimable: {res.get('reason')}")

        # Chore C35: E32's runner declares its not-representable raw table. The manifest raw_tables comes from the real
        # E32 analysis module through the runner's own method; E39 then lists E32 as not covered (mixed) with that
        # reason. A planted E32 manifest without the reason (a recorded run, no raw table) is not_run, not covered.
        e32_spec = importlib.util.spec_from_file_location("e32_c35", Path(os.environ["MG_R7_ORACLE_E32"]) / "scripts/experiments/e32/analysis.py")
        e32 = importlib.util.module_from_spec(e32_spec)
        e32_spec.loader.exec_module(e32)
        why = e32.RAW_TABLE_NOT_REPRESENTABLE
        decl = oracle_runner.load().Run.raw_tables(types.SimpleNamespace(out_dir=tmp / "no-raw", raw_not_representable=why))
        c.expect(isinstance(why, str) and len(why) > 20 and decl == {"not_representable": why},
                 f"C35 E32 manifest raw_tables declares the reason: {decl}")
        for declared, name in ((why, "declared"), (None, "undeclared")):
            r35 = planted_root(tmp / f"c35-{name}")
            plant_source(r35, "E32", outcome="null", declared=declared)
            res = mod.analyze(types.SimpleNamespace(root=r35, out_dir=tmp / f"out-c35-{name}"))
            nr = {r["entry"]: r["reason"] for r in res["not_run"]}
            cov = {r["entry"]: r for r in res["not_covered"]}
            if declared:
                c.expect(nr.get("E32") == f"not representable: {why} ({mod.M2_NOTE})" and cov.get("E32", {}).get("m2")
                         == "mixed", f"C35 E39 lists E32 with the declared reason, mixed: {nr.get('E32')} {cov.get('E32')}")
            else:
                c.expect(nr.get("E32") == "no raw table" and "E32" not in cov,
                         f"C35 a planted E32 manifest without the reason is not_run (no raw table): {nr.get('E32')}")

    # C13: the manifest's raw_tables (listing, or the runner's declared reason, else no key)
    with tempfile.TemporaryDirectory() as td:
        ns = types.SimpleNamespace(out_dir=Path(td), raw_not_representable="binomial rate (planted)")
        declared = oracle_runner.load().Run.raw_tables(ns)
        ns.raw_not_representable = None
        none = oracle_runner.load().Run.raw_tables(ns)
        (Path(td) / "raw.json").write_bytes(b"{}")
        listed = oracle_runner.load().Run.raw_tables(ns)
    c.expect(declared == {"not_representable": "binomial rate (planted)"} and none is None and
             listed == {"raw.json": hashlib.sha256(b"{}").hexdigest()},
             f"C13 manifest raw_tables: declared {declared}, none {none}, listed {listed}")

    names = set()
    for n in ast.walk(ast.parse(ANALYSIS.read_text(encoding="utf-8"))):
        if isinstance(n, ast.Import):
            names |= {a.name.split(".")[0] for a in n.names}
        elif isinstance(n, ast.ImportFrom):
            names.add((n.module or "").split(".")[0])
    c.expect(not names & {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl"},
             f"FR-009 no network or process module imported: {sorted(names)}")

    # The registered entry through the repository's runner on a planted root: dry run, no binary, never of record. The
    # planted registry holds only E39 (no claim-reason family), so the controls run and the outcome is not_estimable.
    files = {"tests/r6/e39/controls/robust.json": None, "tests/r6/e39/controls/fragile.json": None,
             "scripts/experiments/validated_methods.json": None,
             "scripts/experiments/e39/analysis.py": ANALYSIS.read_bytes()}  # MG-942: the oracle in the planted root
    with EP.EntryRoot("E39", files) as p:
        r, res = p.run()
        c.expect(r.returncode == 0 and res is not None and res.get("outcome") == "not_estimable"
                 and "no primary could be analysed" in res.get("reason", "")
                 and res["controls"]["robust"]["label"] == "robust" and res["controls"]["fragile"]["label"] == "fragile",
                 f"runner dry run: controls labelled, no primary: {res and res.get('reason')} {r.stdout[-300:]} "
                 f"{r.stderr[-600:]}")
        dev = (p.out / "deviations.md").read_text(encoding="utf-8") if (p.out / "deviations.md").is_file() else ""
        c.expect(all(f"E39 D{k}" in dev for k in range(1, 6)), "deviations D1-D5 written to deviations.md")
        c.expect((p.out / "curves" / "control-fragile.svg").is_file() and not any(
            x.get("kind") == "call" for x in p.attempts()), "control curves written; no studio call")
        print(f"dry run (not of record): outcome {res and res.get('outcome')}: {res and res.get('reason')}")
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
