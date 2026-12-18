"""research.r7_equiv_e31 (MG-937): the E31 step list plus `mg_evidence entry analyze --entry E31` against the old
analysis (the oracle export of scripts/experiments/e31 at the pre-migration revision, MG_R7_ORACLE).

P: every simulated-studio case of the old test (research.r6_e31: A above, equal to and below B, no `auto album`, no
`album links`, a crash in `add-track` and in `auto album`) plus the fallback (sign test) runs the oracle analysis and
the step list on two runner contexts with the old test's simulated studio (tests/r6/runner/entry_sim.py: the MG-909
recording of every call; workspace import recorded as a setup attempt as the runner does) and must give the same
result, run files, exclusions, checks and call log. The album songs are synthetic stand-ins (the genre fixtures under
the main-set path of a planted root), never the registered main songs. Planted recorded failure paths, describe census,
override refusals, result check and the source check. S/D: one album brief and one seed through the repository's
runner with the slot's binaries, old (oracle text with the old line edit) vs new (test overrides), compared with
`mg_evidence equiv compare` and the call log. Condition 9: the keys the analysis reads, on real captures
(tests/evidence/entries/e31/real). Never registered, never the holdout.
"""
import importlib.util
import json
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / "runner"))
sys.path.insert(0, str(HERE))
import entry_plant as EP  # noqa: E402
import entry_sim as ES  # noqa: E402
import run_experiment as RX  # noqa: E402
import test_e31 as OLD  # noqa: E402  (the old test's simulated studio)

E31 = "scripts/experiments/e31/analysis.py"
SONGS = "tests/fixtures/r6/main/songs"
GENRES = sorted((EP.REPO / "tests" / "fixtures" / "mgl" / "genres").glob("*.mgl"))
SEEDS = [11, 12, 13, 14, 15]


def load(path, name):
    spec = importlib.util.spec_from_file_location(name, path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def tool(dev_bin, *args):
    r = subprocess.run([str(Path(dev_bin) / ("mg_evidence.exe" if os.name == "nt" else "mg_evidence")), *map(str, args), "--json"], capture_output=True,
                       timeout=600)
    return r.returncode, (json.loads(r.stdout) if r.stdout.strip() else None)


def song_files():
    """main-01..24 as synthetic stand-ins: the genre fixtures in turn (never the registered main songs)."""
    return {f"{SONGS}/main-{n:02d}.mgl": GENRES[(n - 1) % len(GENRES)].read_text(encoding="utf-8") for n in range(1, 25)}


def source_problems(text):
    """The step list is 50-120 lines and holds no analysis function."""
    lines = text.count("\n")
    banned = ("arm_a", "arm_bc", "failed", "links", "share", "means", "paired", "finish", "raw_table", "mde",
              "without_bible", "secondary")
    out = [] if 50 <= lines <= 120 else [f"{lines} lines"]
    out += [f"def {b}" for b in banned if f"def {b}(" in text]
    out += ["subprocess"] if "import subprocess" in text else []
    out += ["stats"] if "import stats" in text else []
    return out


class Ctx(ES.SimCtx):
    """SimCtx whose workspace import goes to the simulated studio and is recorded as the runner's setup attempt."""

    def __init__(self, *a, sim=None, **k):
        super().__init__(*a, **k)
        self.sim = sim

    def workspace_import(self, config, source, into, seed):
        code, env = self.sim.workspace_import(config, source, into, seed)
        out = json.dumps(env).encode("utf-8") if env is not None else b""
        self._append({"kind": "setup", "program": "midigenesis_ws", "config": config,
                      "args": ["import", self.short(str(source)), "--into", self.short(str(into)), "--format", "mgl",
                               "--seed", str(int(seed))], "exit": code, "ok": (env or {}).get("ok"),
                      "error_code": None, "envelope_sha256": RX.sha256(out) if out else None})
        return code, env


class Sides:
    """Two roots (old, new) holding the stand-in songs, reused by every simulated case (one out folder per case)."""

    def __init__(self, work):
        self.work = work
        for side in ("old", "new"):
            for rel, text in song_files().items():
                (work / side / rel).parent.mkdir(parents=True, exist_ok=True)
                (work / side / rel).write_text(text, encoding="utf-8")

    def run(self, oracle, new, dev_bin, name, mode, crash=None, fallback=False):
        ctxs, results = [], []
        for side in ("old", "new"):
            root = self.work / side
            sim = OLD.Sim(Path(tempfile.mkdtemp(dir=self.work)), SEEDS, mode=mode, crash=crash)
            ctx = Ctx(root, "E31", sim.studio, dev_bin, seeds=SEEDS, out=root / f"out-{name}", sim=sim)
            ctx.fallback_active = fallback
            results.append((oracle if side == "old" else new).analyze(ctx))
            ctxs.append(ctx)
        return ctxs, results


def p_cases(c, oracle, new, dev_bin, work):
    sides, last = Sides(work), None
    for name, mode, kw in (("A_better", "A_better", {}), ("tie", "tie", {}), ("A_worse", "A_worse", {}),
                           ("no_auto", "no_auto", {}), ("no_links", "no_links", {}),
                           ("crash_add", "A_better", {"crash": "album-05|12|B"}),
                           ("crash_auto", "A_better", {"crash": "album-03|11|A"}),
                           ("fallback", "A_better", {"fallback": True})):
        (co, cn), (ro, rn) = sides.run(oracle, new, dev_bin, name, mode, **kw)
        diffs = ES.compare(co, cn, ro, rn)
        c.expect(not diffs, f"P {name}: old and new equal (outcome {ro.get('outcome')}): {diffs[:3]}")
        if name == "A_better":
            last = cn.out_dir
    return last


def analyze_copy(dev_bin, src, work, name, mutate):
    d = work / name
    shutil.copytree(src, d)
    mutate(d)
    return tool(dev_bin, "entry", "analyze", "--entry", "E31", "--run", d, "--mode", "dry")


def listing_rows(d):
    return RX.read_listing(d / RX.RECORDED_INDEX)


def write_listing(d, rows):
    (d / RX.RECORDED_INDEX).write_text("".join(json.dumps(x) + "\n" for x in rows), encoding="utf-8")


def auto_call(d):
    return next(x for x in listing_rows(d) if x["argv"][2:4] == ["auto", "album"])


def failure_paths(c, dev_bin, run, work):
    first = auto_call(run)
    for reason, mutate in (("recorded.hash_mismatch", lambda d: (d / auto_call(d)["path"]).write_bytes(b"{}")),
                           ("recorded.missing", lambda d: (d / auto_call(d)["path"]).unlink()),
                           ("recorded.unlisted", lambda d: write_listing(d, [x for x in listing_rows(d)
                                                                            if x["call"] != first["call"]]))):
        code, e = analyze_copy(dev_bin, run, work, reason, mutate)
        r = (e or {}).get("result") or {}
        c.expect(code == 0 and [t["reason"] for t in r.get("technical_failures", [])][:1] == [reason] and
                 {"unit": "album-01|11|A", "reason": f"recorded input {reason}"} in r.get("exclusions", []),
                 f"P: {reason} -> technical failure and an excluded unit: {code} {str(e)[:400]}")
    code, e = analyze_copy(dev_bin, run, work, "no_manifest", lambda d: (d / RX.RECORDED_INDEX).unlink())
    c.expect(code == 7 and e["error"]["code"] == "entry.refused.recorded.no_manifest", f"P: no_manifest refused: {e}")
    code, e = analyze_copy(dev_bin, run, work, "other_run", lambda d: (d / "steps.json").write_text(
        (d / "steps.json").read_text(encoding="utf-8").replace('"run_id": "r1"', '"run_id": "r2"'), encoding="utf-8"))
    c.expect(code == 7 and e["error"]["code"] == "entry.refused.recorded.other_run", f"P: other_run refused: {e}")

    def drop_checks(d):
        x = auto_call(d)
        env = json.loads((d / x["path"]).read_bytes())
        del env["result"]["checks"]
        data = json.dumps(env).encode("utf-8")
        (d / x["path"]).write_bytes(data)
        write_listing(d, [dict(r, sha256=RX.sha256(data)) if r["call"] == x["call"] else r for r in listing_rows(d)])
    code, e = analyze_copy(dev_bin, run, work, "missing_key", drop_checks)
    c.expect(code == 5 and e["error"]["code"] == "entry.validation.missing_key" and "result.checks" in
             e["error"]["message"] and "recorded/call-" in e["error"]["message"],
             f"P: a missing required key fails the analysis (exit 5, key and file named): {code} {e}")
    base = [{"program": "p", "config": "release", "argv": [a]} for a in "abc"]
    c.expect(RX.call_log_difference(base, base + [base[0]])["kind"] == "extra" and
             RX.call_log_difference(base, [base[1], base[0], base[2]])["kind"] == "reordered",
             "P: planted extra and reordered calls give their record")


def describe_cases(c, dev_bin, oracle, work):
    code, e = tool(dev_bin, "entry", "describe", "--entry", "E31")
    k = {n: v["value"] for n, v in e["result"]["constants"].items()}
    for name in ("SONGS", "SONG_IDS", "ALBUMS", "TRACKS", "SEEDS_USED", "ARMS", "DIVERSITY_MARGIN", "BLOCKER",
                 "LIMITATION", "RELATED_SOURCE"):
        c.expect(k[name] == json.loads(json.dumps(getattr(oracle, name))), f"describe: {name} equals the old constant")
    c.expect(k["RELATED"] == [list(p) for p in oracle.RELATED], "describe: RELATED equals the old pairs")
    over = {n for n, v in e["result"]["constants"].items() if v["overridable"]}
    c.expect(over == {"ALBUMS", "SEEDS_USED"}, f"describe: overridable {over}")
    c.expect(e["result"]["deviations"] == list(oracle.DEVIATIONS), "describe: the four old deviations")
    (work / "bad.json").write_text('{"TRACKS": 3}', encoding="utf-8")
    code, e = tool(dev_bin, "entry", "describe", "--entry", "E31", "--test-overrides", work / "bad.json")
    c.expect(code == 5 and e["error"]["code"] == "entry.validation.override_fixed", "overrides: a fixed constant refused")
    (work / "ok.json").write_text('{"ALBUMS": 1}', encoding="utf-8")
    code, e = tool(dev_bin, "entry", "analyze", "--entry", "E31", "--run", work, "--mode", "registered",
                   "--test-overrides", work / "ok.json")
    c.expect(code == 7 and e["error"]["code"] == "entry.refused.overrides_registered", "overrides: registered refused")
    (work / "res.json").write_text(json.dumps({"outcome": "null", "mode": "registered", "overrides": {}}), encoding="utf-8")
    code, e = tool(dev_bin, "entry", "check-result", work / "res.json")
    c.expect(code == 5 and e["error"]["code"] == "entry.validation.overrides_registered", "result check rejects overrides")


REAL_KEYS = {  # capture: (argv head, the key paths the analysis reads)
    "auto_album.json": ["result.outcome", "result.evaluations", "result.checks", "result.log_run", "result.track_branches"],
    "auto_log.json": ["error.code"],  # this build refuses `auto log --run N` (orch.auto.run_unknown): records cited
    "album_arc.json": ["result.arc.percentile"],
    "album_relations.json": ["result.pairs"],
    "album_duplicates.json": ["result.report.pairs"],
    "album_links.json": ["error.code"],
}


def path_of(doc, dotted):
    for part in dotted.split("."):
        if not isinstance(doc, dict) or part not in doc:
            return False, None
        doc = doc[part]
    return True, doc


def real_keys(c):
    d = EP.REPO / "tests" / "evidence" / "entries" / "e31" / "real"
    man = json.loads((d / "manifest.json").read_text(encoding="utf-8"))
    c.expect(all(RX.sha256((d / n).read_bytes()) == h for n, h in man["files"].items()), "real: capture manifest")
    for name, keys in REAL_KEYS.items():
        doc = json.loads((d / name).read_bytes())
        c.expect(all(path_of(doc, k)[0] for k in keys), f"condition 9: {name} holds {keys}")
    pairs = path_of(json.loads((d / "album_relations.json").read_bytes()), "result.pairs")[1]
    c.expect(all(isinstance(p.get(f), dict) and "outcome" in p[f] for p in pairs for f in ("key", "tempo")),
             "condition 9: relations pairs[].key/tempo.outcome")
    links = json.loads((d / "album_links.json").read_bytes())
    c.expect(links["error"]["code"] == "studio.usage.unknown_command", "condition 9: no `album links` in this build")
    log = json.loads((d / "auto_log.json").read_bytes())
    c.expect(log["error"]["code"] == "orch.auto.run_unknown", "condition 9: `auto log` refused (old and new alike)")


# MG-1136 (research rulings section 46): the new analysis writes null and a secondary.no_source entry for a summary
# mean over an arm with no values, where the old one wrote 0.0. The S comparison applies the same rule to the old text
# (an old line edit like the ALBUMS bound), so every other byte is still compared old against new.
MG1136_EDITS = (
    ('stats.mean([v for v in album_means(cells, a, lambda t: t.get("relations_pass"),',
     '_m1136([v for v in album_means(cells, a, lambda t: t.get("relations_pass"),'),
    ('lambda c: True).values()] or [0.0]),', 'lambda c: True).values()]),'),
    ('"duplicate_flags_per_album": stats.mean(list(album_means(', '"duplicate_flags_per_album": _m1136(list(album_means('),
    ('lambda c: True).values()) or [0.0])}', 'lambda c: True).values()))}'),
    ('pct = {a: stats.mean([o["percentile"] for o in orders if o["arm"] == a and o["percentile"] is not None] or [0.0])',
     'pct = {a: _m1136([o["percentile"] for o in orders if o["arm"] == a and o["percentile"] is not None])'),
    ('"evaluations_used": {"A": stats.mean([float(', '"evaluations_used": {"A": _m1136([float('),
    ('if c["arms"]["A"]["status"] == "ok"] or [0.0])},', 'if c["arms"]["A"]["status"] == "ok"])},'),
    ('def finish(ctx, briefs, cells):\n',
     'def _m1136(values):\n    return stats.mean(values) if values else None\n\n\ndef finish(ctx, briefs, cells):\n'),
    ('    # diversity A vs C (per-track',
     '    _ns = [(f"conformance.{a}.{k}", conformance[a][k]) for a in ARMS\n'
     '           for k in ("relations_pass", "duplicate_flags_per_album")]\n'
     '    _ns += [("order_percentile.B_classic_v1", pct["B"]), ("order_percentile.C_classic_v1", pct["C"]),\n'
     '            ("order_percentile.A_chosen", pct["A"]), ("evaluations_used.A", secondary["evaluations_used"]["A"])]\n'
     '    if any(v is None for _, v in _ns):\n'
     '        secondary["no_source"] = [{"field": f, "n": 0, "reason": "no values for this arm"} for f, v in _ns if v is None]\n'
     '    # diversity A vs C (per-track'),
)


# E31-216 (research ruling, option A, 069d0a73e): the sensitivity analysis with the related albums is the keyed
# secondaries row E31.secondary.sensitivity_with_related, where the old one wrote secondary.sensitivity_with_related
# (refused by the result-key check as a p-value without a registry key). The P and S comparisons apply the same rule
# to the old text, so every other byte is still compared old against new.
SENS_EDITS = (
    ('    secondary["sensitivity_with_related"] = paired(ctx, cells, "A", "B", link_value)\n',
     '    _sens = paired(ctx, cells, "A", "B", link_value)\n'),
    ('        secondaries.append({"id": sid, **(r or {"p_raw": None, "n_units": 0})})\n',
     '        secondaries.append({"id": sid, **(r or {"p_raw": None, "n_units": 0})})\n'
     '    secondaries.append({**(_sens or {"p_raw": None, "n_units": 0}), "id": "E31.secondary.sensitivity_with_related"})\n'),
)


def sens_edit(c, text):
    for old, new in SENS_EDITS:
        c.expect(text.count(old) == 1, f"E31-216 old line edit applies once: {old[:60]}")
        text = text.replace(old, new)
    return text


def mg1136_edit(c, text):
    for old, new in MG1136_EDITS:
        c.expect(text.count(old) == 1, f"S: MG-1136 old line edit applies once: {old[:60]}")
        text = text.replace(old, new)
    return text


def s_equivalence(c, dev_bin, oracle_text, work):
    old, new = "ALBUMS, TRACKS, SEEDS_USED = 24, 6, 3", "ALBUMS, TRACKS, SEEDS_USED = 1, 6, 1"
    c.expect(oracle_text.count(old) == 1, f"S: the oracle has the line to bound: {old}")
    oracle_stats = (Path(os.environ["MG_R7_ORACLE"]) / "scripts" / "experiments" / "stats.py").read_text(encoding="utf-8")
    runs = {}
    for side, extra in (("old", {E31: sens_edit(c, mg1136_edit(c, oracle_text.replace(old, new))),
                                 "scripts/experiments/stats.py": oracle_stats}),
                        ("new", {"scripts/experiments/e31/test-overrides.json": json.dumps({"ALBUMS": 1, "SEEDS_USED": 1})})):
        files = dict(song_files(), **extra)
        files["scripts/experiments/validated_methods.json"] = None
        with EP.EntryRoot("E31", files, recorded=True) as p:
            r, res = p.run("--seeds", "20261203", dev_bin=dev_bin)
            c.expect(res is not None and res.get("outcome") in ("support", "null", "contrary", "not_estimable"),
                     f"S {side}: a result {res and res.get('outcome')} {r.stderr[-600:]}")
            shutil.copytree(p.out, work / side)
            runs[side] = res or {}
    old_dir, new_dir = work / "old", work / "new"
    c.expect(runs["old"].get("outcome") == runs["new"].get("outcome"), "S: same outcome category")
    code, env = tool(dev_bin, "equiv", "compare", old_dir, new_dir, "--class", "S", "--exclude", "overrides",
                     "--exclude", "scripts_r6_sha256", "--out", work / "comparison.json")
    res = (env or {}).get("result") or {}
    c.expect(code == 0 and res.get("verdict") == "identical", f"S: equiv compare identical: {code} {json.dumps(res)[:1200]}")
    diff = RX.call_log_difference(RX.read_listing(old_dir / RX.RECORDED_INDEX), RX.read_listing(new_dir / RX.RECORDED_INDEX))
    c.expect(diff is None, f"S: identical call log (row O10): {diff}")


def main(argv=None) -> int:
    if EP.oracle_python_not_run("r7_equiv_e31"):  # chore C48-2 rule: the stats.py oracle is pinned to 3.12
        return 0
    a = EP.args(argv)
    c = EP.Checks("r7_equiv_e31")
    oracle_path = Path(os.environ["MG_R7_ORACLE"]) / E31
    oracle_text = oracle_path.read_text(encoding="utf-8")
    sys.path.insert(0, str(oracle_path.parents[1]))  # the oracle's own stats.py
    with tempfile.TemporaryDirectory(prefix="r7-e31-oracle-") as od:  # removed on exit; a failed removal is reported
        edited = Path(od) / "analysis.py"  # the oracle with the E31-216 line edit
        edited.write_text(sens_edit(c, oracle_text), encoding="utf-8")
        oracle = load(edited, "e31_oracle")
    step_list = (EP.REPO / E31).read_text(encoding="utf-8")
    c.expect(source_problems(step_list) == [], f"source: step list checks {source_problems(step_list)}")
    c.expect("def paired" in source_problems(step_list + "\ndef paired(p):\n    return 0\n"), "source: a planted paired is found")
    real_keys(c)
    if not (a.dev_bin and (Path(a.dev_bin) / ("mg_evidence.exe" if os.name == "nt" else "mg_evidence")).is_file()):
        print("no binaries: source and capture checks only")
        return c.done()
    new = load(EP.REPO / E31, "e31_step_list")
    with tempfile.TemporaryDirectory(prefix="r7-e31-") as tmp:
        work = Path(tmp)
        for sub in ("d", "p", "f", "s"):
            (work / sub).mkdir()
        describe_cases(c, a.dev_bin, oracle, work / "d")
        run = p_cases(c, oracle, new, a.dev_bin, work / "p")
        failure_paths(c, a.dev_bin, run, work / "f")
        if (Path(a.dev_bin) / ("midigenesis_ws.exe" if os.name == "nt" else "midigenesis_ws")).is_file():
            s_equivalence(c, a.dev_bin, oracle_text, work / "s")
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
