"""research.r7_equiv_e02 (MG-930): the E02 step list plus `mg_evidence entry analyze --entry E02` against the old
analysis (the oracle export of scripts/experiments/e02 at the pre-migration revision, MG_R7_ORACLE).

S: three development songs (tests/fixtures/mgl/genres) planted as main-01..03 with planted sidecars and development
seeds 11 and 12, run through the repository's runner in dry mode on two planted roots (old: the oracle text; new: the
step list), compared with `mg_evidence equiv compare --class S` (excluded: the code-identity fields analysis_sha256 and
scripts_r6_sha256), every run file byte for byte, and the call log (old calls plus the declared `mgl ablate`, `analyze
form-score` and `lab perturb` calls). I: the ablated plan text of the 24 R6-004 songs equals the oracle's rewrites and
`analyze form-score` equals the oracle's segmentation on their realisations (no statistic). P: planted recorded runs
for the failure paths, the five MG-909 refusals, condition 10 (a missing required key fails, exit 5), condition 5 (the
old raise and the new failure give the same class), describe and the source check. Never registered, never the holdout.
"""
import importlib.util
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "runner"))
import entry_plant as EP  # noqa: E402
import freeze  # noqa: E402
import run_experiment as RX  # noqa: E402
import smf  # noqa: E402

E02 = "scripts/experiments/e02/analysis.py"
DEV = {"main-01": ("pop", "C major"), "main-02": ("rock", "A minor"), "main-03": ("trap", "F# minor")}
SEEDS = "11,12"
KINDS = {"full": "full", "flat": "flat", "theme": "no-theme", "register": "no-register", "looped": "looped"}


def load_oracle(path):
    sys.path.insert(0, str(EP.REPO / "scripts" / "experiments"))
    spec = importlib.util.spec_from_file_location("e02_oracle", path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def tool(dev_bin, *args):
    r = subprocess.run([str(Path(dev_bin) / ("mg_evidence.exe" if os.name == "nt" else "mg_evidence")), *map(str, args), "--json"], capture_output=True,
                       timeout=600)
    return r.returncode, (json.loads(r.stdout) if r.stdout.strip() else None)


def studio(dev_bin, *args):
    r = subprocess.run([str(Path(dev_bin) / ("midigenesis_ws.exe" if os.name == "nt" else "midigenesis_ws")), "studio", *map(str, args), "--json"],
                       capture_output=True, timeout=300, env=RX.qt_path_env(Path(dev_bin)))
    return r.returncode, (json.loads(r.stdout) if r.stdout.strip() else None)


def sidecar(key):
    names = ["Intro", "Verse 1", "Chorus 1", "Verse 2", "Chorus 2"]
    return json.dumps({"schema": "midigenesis.r6.brief_targets.v1", "tempo_bpm": {"value": 120, "stated_in_text": True},
                       "metre": {"value": "4/4", "stated_in_text": True}, "key": {"value": key, "stated_in_text": True},
                       "sections": {"value": [{"name": n, "bars": 8} for n in names], "stated_in_text": False}})


def planted_files(analysis_text=None, songs=DEV):
    frozen = {"schema": freeze.SCHEMA, "runner_version": freeze.RUNNER_VERSION,
              "entries": {"E02": json.loads((EP.REPO / "scripts/experiments/frozen.json").read_text(
                  encoding="utf-8"))["entries"]["E02"]}, "claim_table_rules": {"path": freeze.RULES, "sha256": None}}
    files = {"scripts/experiments/validated_methods.json": None, "scripts/experiments/frozen.json": json.dumps(frozen),
             "scripts/experiments/prompt_attributes.json": None, "scripts/experiments/corpus_sources.json": None}
    for song, (genre, key) in songs.items():
        files[f"tests/fixtures/r6/main/songs/{song}.mgl"] = (EP.REPO / f"tests/fixtures/mgl/genres/{genre}.mgl").read_bytes()
        files[f"tests/fixtures/r6/main/sidecars/{song}.targets.json"] = sidecar(key)
    if analysis_text is not None:
        files[E02] = analysis_text
    return files


def source_problems(text):
    """T009: the step list is 50-120 lines and holds no statistics, segmentation, MGL rewriting or SMF writing."""
    lines = text.count("\n")
    banned = ("statements", "clauses", "sections", "flat", "looped", "no_theme", "no_register", "bar_vectors", "segment",
              "cosine", "form_score", "swap_notes", "paired", "one_sided", "shift", "tost_row", "offtarget",
              "red_team_loop", "red_team_swap", "summarise", "raw_table", "mde_at", "sidecar_attrs")
    out = [] if 50 <= lines <= 120 else [f"{lines} lines"]
    out += [f"def {b}" for b in banned if f"def {b}(" in text]
    out += [f"import {m}" for m in ("stats", "smf", "subprocess") if re.search(rf"^import .*\b{m}\b", text, re.M)]
    return out


RUN_FILES = ("realisations.json", "raw.json", "pairs.json", "offtarget.json", "redteam.json")


def declared_calls(old_listing, songs):
    """The old call log plus the declared calls: per unit five `mgl ablate` before the cards call, `analyze form-score`
    before each S3 adherence of a realisation, `lab perturb --kind swap` before each swap adherence."""
    want = []
    for x in old_listing:
        a = x["argv"]
        if a[2:4] == ["metrics", "card"]:
            for unit in songs:
                for arm, kind in KINDS.items():
                    want.append({"argv": ["midigenesis_ws", "studio", "mgl", "ablate", "--input",
                                          f"tests/fixtures/r6/main/songs/{unit}.mgl", "--kind", kind, "--out",
                                          f"out/r6-dry/E-02/plans/S3/{unit}.{arm}.mgl", "--overwrite"]})
        if a[2] == "adherence" and "--brief" in a:
            want.append({"argv": ["midigenesis_ws", "studio", "analyze", "form-score", "--input",
                                  a[a.index("--score") + 1], "--target", "0,1,2,1,2"]})
        if a[2] == "adherence" and "--brief" not in a:
            unit = a[a.index("--score") + 1][len("swap-"):-len(".mid")]
            full = next(y["argv"] for y in old_listing if y["argv"][2] == "snapshot" and
                        y["argv"][y["argv"].index("--out") + 1].startswith(f"S3-{unit}-full-"))
            want.append({"argv": ["midigenesis_ws", "studio", "lab", "perturb", "--input", full[full.index("--out") + 1],
                                  "--kind", "swap", "--plan", a[a.index("--plan") + 1], "--out",
                                  a[a.index("--score") + 1], "--overwrite"]})
        want.append(x)
    return [{"program": "midigenesis_ws", "config": "release", "argv": w["argv"]} for w in want]


def s_equivalence(c, dev_bin, oracle_text, work):
    runs = {}
    for side, files in (("old", planted_files(oracle_text)), ("new", planted_files())):
        with EP.EntryRoot("E02", files) as p:
            r, res = p.run("--seeds", SEEDS, dev_bin=dev_bin, timeout=1500)
            c.expect(res is not None, f"S {side}: result written {r.stdout[-300:]} {r.stderr[-800:]}")
            dest = work / side
            shutil.copytree(p.out, dest)
            songs = p.root / "out" / "experiments"
            if songs.is_dir():
                shutil.copytree(songs, work / f"{side}-songs")
            runs[side] = (res or {}, dest)
    (ro, old_dir), (rn, new_dir) = runs["old"], runs["new"]
    c.expect(ro.get("outcome") == rn.get("outcome"), "S: same outcome category (values withheld, condition 4)")
    code, env = tool(dev_bin, "equiv", "compare", old_dir, new_dir, "--class", "S", "--exclude", "analysis_sha256",
                     "--exclude", "scripts_r6_sha256", "--out", work / "comparison.json")
    res = (env or {}).get("result") or {}
    c.expect(code == 0 and res.get("verdict") == "identical" and res["counts"]["different"] == 0,
             f"S: equiv compare identical, 0 different fields: exit {code} {json.dumps(res)[:1500]}")
    for name in RUN_FILES:
        c.expect((old_dir / name).read_bytes() == (new_dir / name).read_bytes(), f"S: {name} byte-identical")
    abl = [json.loads((d / "ablations.json").read_text(encoding="utf-8")) for d in (old_dir, new_dir)]
    c.expect(abl[0]["plans"] == abl[1]["plans"] and len(abl[0]["plans"]) == 15, "S: ablations.json plans identical (15)")
    plans = sorted(p.relative_to(old_dir).as_posix() for p in (old_dir / "plans").rglob("*.mgl"))
    c.expect(plans and all((old_dir / p).read_bytes() == (new_dir / p).read_bytes() for p in plans) and
             plans == sorted(p.relative_to(new_dir).as_posix() for p in (new_dir / "plans").rglob("*.mgl")),
             f"S: every ablated plan byte-identical ({len(plans)})")
    diff = RX.call_log_difference(declared_calls(RX.read_listing(old_dir / RX.RECORDED_INDEX), list(DEV)),
                                  RX.read_listing(new_dir / RX.RECORDED_INDEX))
    c.expect(diff is None, f"S: call log = old calls plus the declared calls: {diff}")
    att = [[a for a in (json.loads(ln) for ln in (d / "attempts.jsonl").read_text(encoding="utf-8").splitlines())
            if a.get("kind") in ("stats", "exclusion")] for d in (old_dir, new_dir)]
    c.expect([(a["kind"], a.get("method"), a.get("unit")) for a in att[0]] ==
             [(a["kind"], a.get("method"), a.get("unit")) for a in att[1]] and any(a["kind"] == "stats" for a in att[0]),
             f"S: the stats and exclusion attempt lines equal (MG-706): {len(att[0])} {len(att[1])}")
    idx = [sorted(ln for ln in (work / f"{s}-songs").rglob("index.csv").__next__().read_text(
        encoding="utf-8").splitlines()[1:]) for s in ("old", "new")]
    c.expect(idx[0] == idx[1] and idx[0], f"S: songs/index.csv identical lines ({len(idx[0])})")
    return new_dir


def i_intermediates(c, dev_bin, oracle, work):
    """Class I: on the 24 R6-004 songs the `mgl ablate` text equals the oracle's rewrites, and `analyze form-score`
    equals the oracle's segmentation of their seed-20261203 realisation (no statistic)."""
    same = total = segs = segs_same = 0
    songs = sorted((EP.REPO / oracle.SONGS).glob("main-*.mgl"))
    for song in songs:
        stmts = oracle.statements(song.read_text(encoding="utf-8"))
        for arm, kind in KINDS.items():
            total += 1
            out = work / "i" / f"{song.stem}.{arm}.mgl"
            out.parent.mkdir(parents=True, exist_ok=True)
            code, e = studio(dev_bin, "mgl", "ablate", "--input", song, "--kind", kind, "--out", out, "--overwrite")
            new = oracle.REWRITES[arm](stmts)
            if arm != "full" and new == stmts:
                same += code == 0 and e["result"]["status"] == "not_applicable"
            else:
                same += code == 0 and out.read_bytes() == ("\n".join(new) + "\n").encode("utf-8")
        mid = work / "i" / f"{song.stem}.mid"
        code, _ = studio(dev_bin, "snapshot", "--input", song, "--seed", 20261203, "--out", mid, "--overwrite")
        if code == 0:
            segs += 1
            starts, labels = oracle.segment(oracle.bar_vectors(smf.read(mid.read_bytes())))
            code, e = studio(dev_bin, "analyze", "form-score", "--input", mid, "--target", "-")
            segs_same += code == 0 and e["result"]["boundaries"] == starts and e["result"]["labels"] == labels
    c.expect(same == total == 120, f"I: {same} of {total} ablated plans equal the oracle's rewrites (120)")
    c.expect(segs_same == segs == 24, f"I: {segs_same} of {segs} form-score segmentations equal the oracle's (24)")


# ------------------------------------------------------------------------------------------------- planted runs (P)
def env(result):
    return json.dumps({"ok": True, "result": result}).encode("utf-8")


ADH = {"score_vs_plan": {"tempo": {"pass": True}, "metre": {"pass": True}, "sections": {"pass": False}},
       "realised_key": {"key": "C major"}}


def planted_run(work, name, mutate=None, key_text="C major", run_id="r1"):
    """One S3 unit (main-01, seed 11): full and flat ablated (theme, register, looped not applicable); calls: 5 ablate,
    cards, per arm compile, snapshot, form-score, adherence, metrics, then perturb and the swap adherence."""
    d = work / name
    (d / "recorded").mkdir(parents=True)
    calls = []
    for arm in KINDS:
        st = "ablated" if arm in ("full", "flat") else "not_applicable"
        calls.append((["mgl", "ablate"], 0, env({"status": st, "sections_after": 1 if arm == "flat" else 3,
                                                  "sha256": "ab" * 32 if st == "ablated" else None})))
    calls.append((["metrics", "card"], 0, env({"cards": [{"id": "harmony.x", "family": "baseline.harmony",
                                                          "definition": {"units": "ratio 0..1"}}]})))
    arms = []
    for arm, lab in (("full", [0, 1, 2]), ("flat", [0])):
        base = len(calls) + 1
        calls += [(["reproduce"], 0, env({})), (["snapshot"], 0, env({})),
                  (["analyze", "form-score"], 0, env({"boundaries": [0, 2, 4][:len(lab)], "labels": lab,
                                                      "count_ok": len(lab) == 3, "order_ok": len(lab) == 3,
                                                      "score": 1.0 if len(lab) == 3 else 0.0})),
                  (["adherence"], 0, env(ADH)), (["metrics"], 0, env({"values": {"harmony.x": 0.5}}))]
        arms.append({"arm": arm, "file": f"plans/S3/main-01.{arm}.mgl", "ablate": len(arms) + 1, "compile": base,
                     "seeds": [{"seed": 11, "snapshot": base + 1, "file_ok": True, "form": base + 2,
                                "adherence": base + 3}], "metrics": base + 4})
    for k, arm in enumerate(("theme", "register", "looped")):
        arms.append({"arm": arm, "file": f"plans/S3/main-01.{arm}.mgl", "ablate": 3 + k, "compile": None, "seeds": [],
                     "metrics": None})
    calls += [(["lab", "perturb"], 0, env({"status": "perturbed"})), (["adherence"], 0, env(ADH))]
    unit = {"stratum": "S3", "unit": "main-01", "group": "main-01", "target": [0, 1, 2], "seeds": [11],
            "key_text": key_text, "arms": arms, "swap": {"perturb": len(calls) - 1, "adherence": len(calls)}}
    if mutate:
        mutate(calls, unit)
    lines = []
    for n, (argv, code, data) in enumerate(calls, 1):
        rel = f"recorded/call-{n:04d}.json"
        (d / rel).write_bytes(data)
        lines.append({"run_id": run_id, "call": n, "seq": n, "path": rel, "sha256": RX.sha256(data),
                      "program": "midigenesis_ws", "config": "release", "argv": ["midigenesis_ws", "studio", *argv],
                      "exit": code})
    (d / RX.RECORDED_INDEX).write_text("".join(json.dumps(x) + "\n" for x in lines), encoding="utf-8")
    steps = {"schema": "mg.entry.steps/1", "run_id": "r1", "entry": "E02", "cards_call": 6, "analysis_sha256": "0" * 64,
             "excluded": [], "absent": [{"source_path": "x", "present": False}],
             "context": {"seeds": [11], "fallback_active": False, "dry_run": True}, "units": [unit]}
    (d / "steps.json").write_text(json.dumps(steps), encoding="utf-8")
    return d


def analyze(dev_bin, d):
    return tool(dev_bin, "entry", "analyze", "--entry", "E02", "--run", d, "--mode", "dry")


def p_cases(c, dev_bin, work):
    code, e = analyze(dev_bin, planted_run(work, "ok"))
    r = (e or {}).get("result", {})
    c.expect(code == 0 and r["result"]["outcome"] in ("null", "support") and set(r["written"]) ==
             {"ablations.json", "realisations.json", "raw.json", "pairs.json", "offtarget.json", "redteam.json"} and
             r["result"]["secondary"]["redteam"]["RT-C17-1"]["swapped"] == 1 and
             [x["method"] for x in r["stats_calls"]][-2:] == ["wilcoxon_signed_rank_exact", "hodges_lehmann"],
             f"P: planted run analysed: {code} {str(e)[:900]}")

    def set_call(n, code, data):
        return lambda calls, unit: calls.__setitem__(n - 1, (calls[n - 1][0], code, data))
    for name, mut, check in (
            ("snap_timeout", set_call(8, "timeout", b""), lambda r: r["exclusions"] == [{"unit": "main-01/full/11",
                                                                                        "reason": "timeout"}]),
            ("snap_crash", set_call(8, 3, b""), lambda r: r["exclusions"] == [{"unit": "main-01/full/11",
                                                                              "reason": "crash exit 3"}]),
            ("compile_refused", set_call(12, 4, env({})),
             lambda r: r["result"]["secondary"]["uncompilable"] == ["S3.main-01.flat"] and
             r["result"]["outcome"] == "not_estimable"),
            ("swap_na", set_call(17, 0, env({"status": "not_applicable"})),
             lambda r: r["result"]["secondary"]["redteam"]["RT-C17-1"]["not_swappable"] == ["main-01"])):
        code, e = analyze(dev_bin, planted_run(work, name, mut))
        r = (e or {}).get("result", {})
        c.expect(code == 0 and check(r), f"P: {name}: {str(e)[:900]}")
    for name, data, key in (("no_svp", env({"realised_key": {"key": "C major"}}), "result.score_vs_plan"),
                            ("no_values", env({}), "result.values"),
                            ("no_labels", env({"boundaries": [0]}), "result.labels")):
        n = {"no_svp": 10, "no_values": 11, "no_labels": 9}[name]
        code, e = analyze(dev_bin, planted_run(work, name, set_call(n, 0, data)))
        c.expect(code == 5 and e["error"]["code"] == "entry.validation.missing_key" and key in e["error"]["message"]
                 and f"recorded/call-{n:04d}.json" in e["error"]["message"],
                 f"P/condition 10: missing {key} fails (exit 5, key and file named): {code} {e}")
    for reason, mutate in (("recorded.hash_mismatch", lambda d: (d / "recorded/call-0008.json").write_bytes(b"{}")),
                           ("recorded.missing", lambda d: (d / "recorded/call-0008.json").unlink()),
                           ("recorded.unlisted", lambda d: drop_line(d, 8))):
        d = planted_run(work, reason)
        mutate(d)
        code, e = analyze(dev_bin, d)
        tf = ((e or {}).get("result") or {}).get("technical_failures") or []
        c.expect(code == 0 and tf and tf[0]["reason"] == reason and tf[0]["source"] == "recorded_input",
                 f"P: {reason} -> technical failure: {str(e)[:500]}")
    d = planted_run(work, "no_manifest")
    (d / RX.RECORDED_INDEX).unlink()
    code, e = analyze(dev_bin, d)
    c.expect(code == 7 and e["error"]["code"].startswith("entry.refused.recorded"), f"P: no_manifest refused: {e}")
    d = planted_run(work, "other_run")
    (d / "steps.json").write_text((d / "steps.json").read_text(encoding="utf-8").replace('"r1"', '"r2"'), encoding="utf-8")
    code, e = analyze(dev_bin, d)
    c.expect(code == 7 and e["error"]["code"] == "entry.refused.recorded.other_run", f"P: recorded.other_run refused {e}")
    base = [{"program": "p", "config": "release", "argv": [a]} for a in "abc"]
    c.expect(RX.call_log_difference(base, base + [base[0]])["kind"] == "extra" and
             RX.call_log_difference(base, [base[1], base[0], base[2]])["kind"] == "reordered",
             "P: planted extra and reordered calls give their record")


def drop_line(d, call):
    p = d / RX.RECORDED_INDEX
    p.write_text("".join(ln + "\n" for ln in p.read_text(encoding="utf-8").splitlines()
                         if json.loads(ln)["call"] != call), encoding="utf-8")


def same_class(c, dev_bin, oracle_text, work):
    """Condition 5: a sidecar key whose mode is outside the nine modes made the old key_met raise (KeyError); the new
    analysis fails there too (exit 5), so both runs end not_run. A planted crash excludes the same unit old and new
    (the S runs and p_cases)."""
    one = {"main-01": ("pop", "C blues")}
    out = {}
    for side, files in (("old", planted_files(oracle_text, one)), ("new", planted_files(songs=one))):
        with EP.EntryRoot("E02", files) as p:
            r, res = p.run("--seeds", "11", dev_bin=dev_bin, timeout=900)
            out[side] = res or {}
    c.expect(out["old"].get("outcome") == out["new"].get("outcome") == "not_run",
             f"condition 5: old raise and new exit 5 both not_run: {out['old'].get('reason')} {out['new'].get('reason')}")
    code, e = analyze(dev_bin, planted_run(work, "c5", key_text="C blues"))
    c.expect(code == 5 and e["error"]["code"] == "entry.validation.key_mode", f"condition 5: planted mode -> exit 5 {e}")


def describe_cases(c, dev_bin, oracle, work):
    code, e = tool(dev_bin, "entry", "describe", "--entry", "E02")
    k = {n: v["value"] for n, v in e["result"]["constants"].items()}
    for name in ("SONGS", "SIDECARS", "N_SEEDS", "MAX_UNITS", "ABLATIONS", "MARGIN", "CONTROLS", "REPETITION", "CHECKS",
                 "HALF_KERNEL", "THRESHOLD_SD", "MIN_BARS", "SAME_LABEL", "STRATA", "MDE_BOUND"):
        v = json.loads(json.dumps(getattr(oracle, name)))
        c.expect(k[name] == v, f"describe: {name} equals the old constant")
    c.expect(e["result"]["deviations"] == oracle.DEVIATIONS, "describe: deviations equal the old text and order")
    over = {n for n, v in e["result"]["constants"].items() if v["overridable"]}
    c.expect(over == {"MAX_UNITS"}, f"describe: only MAX_UNITS overridable {over}")
    (work / "bad.json").write_text('{"MARGIN": 1}', encoding="utf-8")
    code, e = tool(dev_bin, "entry", "describe", "--entry", "E02", "--test-overrides", work / "bad.json")
    c.expect(code == 5 and e["error"]["code"] == "entry.validation.override_fixed", "overrides: a fixed constant refused")
    (work / "ok.json").write_text('{"MAX_UNITS": 1}', encoding="utf-8")
    code, e = tool(dev_bin, "entry", "analyze", "--entry", "E02", "--run", work, "--mode", "registered",
                   "--test-overrides", work / "ok.json")
    c.expect(code == 7 and e["error"]["code"] == "entry.refused.overrides_registered", "overrides: registered mode refused")
    (work / "res.json").write_text(json.dumps({"outcome": "null", "mode": "registered", "overrides": {}}),
                                   encoding="utf-8")
    code, e = tool(dev_bin, "entry", "check-result", work / "res.json")
    c.expect(code == 5 and e["error"]["code"] == "entry.validation.overrides_registered",
             "result check: a registered result with overrides rejected")


def real_keys(c, dev_bin, work):
    """Condition 9: every key the analysis reads, present in real studio output on a development song."""
    real_dir = EP.REPO / "tests" / "evidence" / "entries" / "e02" / "real"
    manifest = json.loads((real_dir / "manifest.json").read_text(encoding="utf-8"))
    c.expect(all(RX.sha256((real_dir / f"{n}.json").read_bytes()) == h for n, h in manifest["files"].items()),
             "real: manifest")
    keys = {"ablate": [("status",), ("sections_after",), ("sha256",)],
            "form_score": [("boundaries",), ("labels",), ("count_ok",), ("order_ok",), ("score",)],
            "adherence": [("realised_key", "key"), ("score_vs_plan", "tempo", "pass"),
                               ("score_vs_plan", "metre", "pass"), ("score_vs_plan", "sections", "pass")],
            "metrics": [("values",)], "perturb": [("status",)], "metrics_card": [("cards",)]}
    for name, paths in keys.items():
        doc = json.loads((real_dir / f"{name}.json").read_bytes())["result"]
        for path in paths:
            v = doc
            for k in path:
                v = v[k] if isinstance(v, dict) and k in v else KeyError
            c.expect(v is not KeyError, f"condition 9: {'.'.join(path)} in the real {name} capture")
    card = json.loads((real_dir / "metrics_card.json").read_bytes())["result"]["cards"][0]
    c.expect({"id", "family"} <= set(card) and "units" in card["definition"], "condition 9: cards[].id|family|definition.units")


def main(argv=None) -> int:
    a = EP.args(argv)
    c = EP.Checks("r7_equiv_e02")
    oracle_path = Path(os.environ["MG_R7_ORACLE"]) / E02
    oracle_text = oracle_path.read_text(encoding="utf-8")
    oracle = load_oracle(oracle_path)
    step_list = (EP.REPO / E02).read_text(encoding="utf-8")
    c.expect(source_problems(step_list) == [], f"source: step list checks {source_problems(step_list)}")
    c.expect("def segment" in source_problems(step_list + "\ndef segment(v):\n    return 0\n"),
             "source: a planted segment function is found")
    with tempfile.TemporaryDirectory(prefix="r7-e02-") as tmp:
        work = Path(tmp)
        real_keys(c, a.dev_bin, work)
        if not a.dev_bin:
            print("no binaries: source and capture checks only")
            return c.done()
        (work / "d").mkdir()
        describe_cases(c, a.dev_bin, oracle, work / "d")
        p_cases(c, a.dev_bin, work / "p")
        same_class(c, a.dev_bin, oracle_text, work / "c5")
        s_equivalence(c, a.dev_bin, oracle_text, work / "s")
        i_intermediates(c, a.dev_bin, oracle, work)
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
