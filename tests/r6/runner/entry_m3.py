"""Shared helpers of the Round 7 M3 entry harnesses (MG-938 E03/E64, MG-939 E01/E07/E44): tests/r6/<entry>/
test_<entry>_entry.py run an entry's step list plus `mg_evidence entry analyze` against the old analysis (the oracle
export of scripts/experiments/eNN at the pre-migration revision, MG_R7_ORACLE).

Here: the source check, condition 9 (every key the C++ reads appears in a real capture, tests/evidence/entries/m3/real,
sha256 manifest), planted recorded runs, the shared P cases (MG-909 refusals, other_run, overrides in registered mode,
the result check), the old and new side through the repository's runner in dry mode on planted roots, compared with
`mg_evidence equiv compare --class S` (excluded: `overrides` and `scripts_r6_sha256`), the run files byte for byte, the
kept songs and the call log, and the studio round-trip helpers of the E07/E01 reader parity. Inputs: development songs
(tests/fixtures/mgl/genres) and synthetic plans from non-registered seeds. Never registered, never the holdout.
"""
import importlib.util
import json
import os
import random
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import entry_plant as EP  # noqa: E402
import freeze  # noqa: E402
import run_experiment as RX  # noqa: E402

REAL = EP.REPO / "tests" / "evidence" / "entries" / "m3" / "real"
KEYS = {  # condition 9: studio keys the entry readers take, per real capture
    "help": [("result", "commands", 0, "id")],
    "plan_set": [("result", "probe_track"), ("result", "sha256")],
    "plan_set_cross": [("result", "probe_track")],
    "smf_dump": [("result", "ppq"), ("result", "tracks", 0, "name"), ("result", "notes"), ("result", "input", "sha256")],
    "export_mid": [("result", "files", 0, "name")],
    "export_mgproj": [("result", "files", 0, "name")],
    "analyze_all": [("result", "report", "metrics", 0, "id"), ("result", "report", "metrics", 0, "value"),
                    ("result", "report", "metrics", 0, "unknown")],
    "metrics_card": [("result", "cards", 0, "id"), ("result", "cards", 0, "definition", "formula"),
                     ("result", "cards", 0, "definition", "scope"), ("result", "cards", 0, "definition", "unknown_when")],
    "lab_perturb": [("result", "status"), ("result", "moved")],
    "smf_write": [("result", "sha256")],
    "snapshot": [("result", "output", "sha256")],
    "reproduce": [("result", "build", "compiler"), ("result", "build", "fpMode"), ("result", "build", "buildType"),
                  ("result", "build", "engineVersion")],
    "smf_diff_events": [("result", "identical"), ("result", "first_difference", "track_name")],
    "smf_diff_events_same": [("result", "first_difference")],
    "metrics": [("result", "values")],
    "smf_diff_notes": [("result", k) for k in ("notes_a", "notes_b", "exact", "lost", "added", "diffs", "f1",
                                               "tempo_identical", "metre_identical", "reported", "unreported",
                                               "drop_items")],
    "validity_matrix": [("result", "columns"), ("result", "pieces", 0, "piece_sha256"), ("result", "pieces", 0, "values"),
                        ("result", "skipped"), ("result", "manifest", "metric_registry_size")],
}
for _f in ("declared", "primary", "alternate", "contrast"):  # chore C19 captures (tests/r6/e44/fixtures)
    KEYS[f"validity_matrix_{_f}"] = KEYS["validity_matrix"] + [
        ("result", "engine_family", k) for k in ("engine_cells", "substituted", "kept_declared", "fallback",
                                                 "authored_cells", "own_engine", "fallbacks", "notes_sha256")]


def load_oracle(path):
    spec = importlib.util.spec_from_file_location("m3_oracle", path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def tool(dev_bin, *args):
    r = subprocess.run([str(Path(dev_bin) / ("mg_evidence.exe" if os.name == "nt" else "mg_evidence")), *map(str, args), "--json"], capture_output=True,
                       timeout=900)
    return r.returncode, (json.loads(r.stdout) if r.stdout.strip() else None)


def source_problems(text, banned):
    lines = text.count("\n")
    out = [] if 50 <= lines <= 120 else [f"{lines} lines"]
    out += [f"def {b}" for b in banned if f"def {b}(" in text]
    out += [f"import {m}" for m in ("stats", "smf", "subprocess", "hashlib", "re") if f"\nimport {m}\n" in text]
    return out


def synthetic_plan(seed):
    """A synthetic plan from the pop template (S): tempo, key and section energies drawn with a non-registered seed."""
    rng = random.Random(seed)
    text = (EP.REPO / "tests/fixtures/mgl/genres/pop.mgl").read_text(encoding="utf-8")
    out = []
    for ln in text.splitlines():
        if ln.startswith("TEMPO "):
            ln = f"TEMPO {rng.randint(84, 140)}"
        elif ln.startswith("KEY "):
            ln = "KEY " + rng.choice(["C_MAJOR", "G_MAJOR", "A_MINOR", "D_MINOR"])
        elif ln.startswith("SECTION") and "ENERGY " in ln:
            head, rest = ln.split("ENERGY ", 1)
            ln = head + f"ENERGY {rng.randint(2, 9) / 10:g}" + rest[rest.index(";"):]
        out.append(ln)
    return "\n".join(out) + "\n"


def planted_files(eid, songs, analysis_text=None, overrides=None):
    frozen = {"schema": freeze.SCHEMA, "runner_version": freeze.RUNNER_VERSION,
              "entries": {eid: json.loads((EP.REPO / "scripts/experiments/frozen.json").read_text(
                  encoding="utf-8"))["entries"][eid]}, "claim_table_rules": {"path": freeze.RULES, "sha256": None}}
    nn = eid[1:].zfill(2)
    files = {"scripts/experiments/validated_methods.json": None, "scripts/experiments/frozen.json": json.dumps(frozen)}
    for song, text in songs.items():
        files[f"tests/fixtures/r6/main/songs/{song}.mgl"] = text
    if analysis_text is not None:
        files[f"scripts/experiments/e{nn}/analysis.py"] = analysis_text
    if overrides is not None:
        files[f"scripts/experiments/e{nn}/test-overrides.json"] = json.dumps(overrides)
    return files


def bound(c, text, pairs, label):
    for old, new in pairs:
        c.expect(text.count(old) == 1, f"{label}: the oracle has the line to bound: {old[:60]}")
        text = text.replace(old, new)
    return text


def run_sides(c, dev_bin, eid, songs, old_text, overrides, work, extra_files=None, run_args=()):
    runs = {}
    for side, files in (("old", planted_files(eid, songs, old_text)), ("new", planted_files(eid, songs, None, overrides))):
        files.update(extra_files or {})
        with EP.EntryRoot(eid, files) as p:
            r, res = p.run(*run_args, dev_bin=dev_bin, timeout=1500)
            c.expect(res is not None, f"{side}: result written {r.stdout[-300:]} {r.stderr[-1500:]}")
            shutil.copytree(p.out, work / side)
            if (p.root / "out" / "experiments").is_dir():  # E44 keeps no songs
                shutil.copytree(p.root / "out" / "experiments", work / f"{side}-songs")
            runs[side] = res or {}
    return runs


def compare(c, dev_bin, eid, runs, work, run_files, new_calls, songs=True):
    ro, rn = runs["old"], runs["new"]
    old_dir, new_dir = work / "old", work / "new"
    c.expect(ro.get("outcome") == rn.get("outcome"), f"{eid}: same outcome category (values withheld, condition 4)")
    code, env = tool(dev_bin, "equiv", "compare", old_dir, new_dir, "--class", "S", "--exclude", "overrides",
                     "--exclude", "scripts_r6_sha256", "--out", work / "comparison.json")
    res = (env or {}).get("result") or {}
    c.expect(code == 0 and res.get("verdict") == "identical" and res.get("counts", {}).get("different") == 0,
             f"{eid}: equiv compare identical, 0 different fields: exit {code} {json.dumps(res)[:2500]}")
    for name in run_files:
        c.expect((old_dir / name).is_file() and (old_dir / name).read_bytes() == (new_dir / name).read_bytes(),
                 f"{eid}: {name} byte-identical")
    if songs:
        idx = [sorted((next((work / f"{s}-songs").rglob("index.csv"))).read_text(encoding="utf-8").splitlines()[1:])
               for s in ("old", "new")]
        c.expect(idx[0] == idx[1] and idx[0], f"{eid}: songs/index.csv identical ({len(idx[0])} kept files with sha256: "
                                              f"plans and written SMFs) {sorted(set(idx[0]) ^ set(idx[1]))[:4]}")
    old_calls, new_listing = RX.read_listing(old_dir / RX.RECORDED_INDEX), RX.read_listing(new_dir / RX.RECORDED_INDEX)
    kept = [x for x in new_listing if x["argv"][2:4] not in new_calls]
    diff = RX.call_log_difference(old_calls, kept)
    c.expect(diff is None, f"{eid}: call log = old calls (argv, order, count) plus the declared calls: {diff}")
    man = json.loads((new_dir / "manifest.json").read_text(encoding="utf-8"))
    c.expect(rn.get("overrides") is not None and man.get("overrides") == rn.get("overrides") and "overrides" not in ro,
             f"{eid}: overrides in the new result.json and manifest.json only")
    return old_dir, new_dir, new_listing


# ------------------------------------------------------------------------------------------------- planted runs (P)
def planted_run(work, name, eid, calls, steps, run_id="r1"):
    d = work / name
    (d / "recorded").mkdir(parents=True)
    lines = []
    for n, (argv, code, data) in enumerate(calls, 1):
        rel = f"recorded/call-{n:04d}.json"
        (d / rel).write_bytes(data)
        lines.append({"run_id": run_id, "call": n, "seq": n, "path": rel, "sha256": RX.sha256(data),
                      "program": "midigenesis_ws", "config": "release", "argv": ["midigenesis_ws", "studio", *argv],
                      "exit": code})
    (d / RX.RECORDED_INDEX).write_text("".join(json.dumps(x) + "\n" for x in lines), encoding="utf-8")
    doc = dict({"schema": "mg.entry.steps/1", "run_id": "r1", "entry": eid, "context": {}}, **steps)
    (d / "steps.json").write_text(json.dumps(doc), encoding="utf-8")
    return d


def real(name):
    return (REAL / f"{name}.json").read_bytes()


def env(result):
    return json.dumps({"ok": True, "result": result}).encode("utf-8")


def drop_key(data, *path):
    doc = json.loads(data)
    v = doc
    for k in path[:-1]:
        v = v[k]
    del v[path[-1]]
    return json.dumps(doc).encode("utf-8")


def set_call(d, call, code, data):
    (d / f"recorded/call-{call:04d}.json").write_bytes(data)
    p = d / RX.RECORDED_INDEX
    rows = [json.loads(ln) for ln in p.read_text(encoding="utf-8").splitlines()]
    for x in rows:
        if x["call"] == call:
            x["exit"], x["sha256"] = code, RX.sha256(data)
    p.write_text("".join(json.dumps(x) + "\n" for x in rows), encoding="utf-8")


def unlist(d, call):
    """The call's file stays, its listing row goes (MG-909 recorded.unlisted)."""
    p = d / RX.RECORDED_INDEX
    rows = [ln for ln in p.read_text(encoding="utf-8").splitlines() if json.loads(ln)["call"] != call]
    p.write_text("".join(ln + "\n" for ln in rows), encoding="utf-8")


def analyze_run(dev_bin, d, eid, overrides=None, mode="dry"):
    args = ["entry", "analyze", "--entry", eid, "--run", d, "--mode", mode]
    if overrides is not None:
        (d / "ovr.json").write_text(json.dumps(overrides), encoding="utf-8")
        args += ["--test-overrides", d / "ovr.json"]
    return tool(dev_bin, *args)


def common_p(c, dev_bin, eid, work, make, overrides, call=3):
    """Refusals (MG-909) of a unit's call, other_run, overrides in registered mode and the result check, shared by all
    entries (a refused catalog or build-label read refuses the whole analysis instead)."""
    rel = f"recorded/call-{call:04d}.json"
    for reason, mutate in (("recorded.hash_mismatch", lambda d: (d / rel).write_bytes(b"{}")),
                           ("recorded.missing", lambda d: (d / rel).unlink()),
                           ("recorded.unlisted", lambda d: unlist(d, call))):
        d = make(work, reason)
        mutate(d)
        code, e = analyze_run(dev_bin, d, eid, overrides)
        tf = ((e or {}).get("result") or {}).get("technical_failures") or []
        c.expect(code == 0 and tf and tf[0]["reason"] == reason and tf[0]["source"] == "recorded_input",
                 f"P {eid}: {reason} -> technical failure record: {code} {str(e)[:500]}")
    d = make(work, "no_manifest")
    (d / RX.RECORDED_INDEX).unlink()
    code, e = analyze_run(dev_bin, d, eid, overrides)
    c.expect(code == 7 and e["error"]["code"] == "entry.refused.recorded.no_manifest", f"P {eid}: no_manifest refused {e}")
    d = make(work, "other_run")
    (d / "steps.json").write_text((d / "steps.json").read_text(encoding="utf-8").replace('"r1"', '"r2"'), encoding="utf-8")
    code, e = analyze_run(dev_bin, d, eid, overrides)
    c.expect(code == 7 and e["error"]["code"] == "entry.refused.recorded.other_run", f"P {eid}: other_run refused {e}")
    code, e = analyze_run(dev_bin, make(work, "registered"), eid, overrides, mode="registered")
    c.expect(code == 7 and e["error"]["code"] == "entry.refused.overrides_registered", f"P {eid}: overrides refused "
                                                                                      f"in registered mode {e}")
    (work / "res.json").write_text(json.dumps({"outcome": "null", "mode": "registered", "overrides": {}}), encoding="utf-8")
    code, e = tool(dev_bin, "entry", "check-result", work / "res.json")
    c.expect(code == 5 and e["error"]["code"] == "entry.validation.overrides_registered", f"P {eid}: result check rejects "
                                                                                         "a registered result with overrides")
    base = [{"program": "p", "config": "release", "argv": [a]} for a in "abc"]
    c.expect(RX.call_log_difference(base, base + [base[0]])["kind"] == "extra" and
             RX.call_log_difference(base, [base[1], base[0], base[2]])["kind"] == "reordered",
             f"P {eid}: planted extra and reordered calls give their record")




# ------------------------------------------------------------- studio round trip (E07 reader parity, E01/E07 raises)
def studio_ws(dev_bin, *args):
    env = dict(os.environ, QT_QPA_PLATFORM="offscreen")
    r = subprocess.run([str(Path(dev_bin) / ("midigenesis_ws.exe" if os.name == "nt" else "midigenesis_ws")), "studio", *map(str, args), "--json"],
                       capture_output=True, timeout=300, env=env)
    return r.returncode, (json.loads(r.stdout) if r.stdout.strip() else None)


def tracks_of(data):
    """(offset, length) of every MTrk chunk of an SMF."""
    out, i = [], 8 + int.from_bytes(data[4:8], "big")
    while i + 8 <= len(data):
        size = int.from_bytes(data[i + 4:i + 8], "big")
        out.append((i, size))
        i += 8 + size
    return out


def insert_events(data, track, raw):
    off, size = tracks_of(data)[track]
    return data[:off + 4] + (size + len(raw)).to_bytes(4, "big") + raw + data[off + 8:]


MALFORMED = {  # planted malformed re-imports (T030)
    "truncated track": lambda b: b[:-7],
    "wrong chunk length": lambda b: b[:tracks_of(b)[0][0] + 4] + (tracks_of(b)[0][1] + 16).to_bytes(4, "big") +
                                    b[tracks_of(b)[0][0] + 8:],
    "bad running status": lambda b: insert_events(b, -1, b"\x00\x40\x40"),
    "unmatched note-off": lambda b: insert_events(b, -1, b"\x00\x80\x3c\x40"),
}


def roundtrip_files(dev_bin, work, name, text):
    d = work / name
    (d / "pkg").mkdir(parents=True)
    (d / "plan.mgl").write_text(text, encoding="utf-8")
    studio_ws(dev_bin, "export", "--input", d / "plan.mgl", "--seed", 20261203, "--format", "package", "--out", d / "pkg")
    a, report = d / "pkg" / "song" / "full_composition.mid", d / "pkg" / "song" / "export_report.json"
    studio_ws(dev_bin, "snapshot", "--input", a, "--out", d / "reimport.mid", "--overwrite")
    return a, d / "reimport.mid", report


def run(eid, banned, body):
    """The harness main: source and capture checks, then body(c, dev_bin, oracle, oracle_text, work) with binaries."""
    b = EP.args(sys.argv[1:])
    nn = eid[1:]
    c = EP.Checks(f"r7_equiv_e{nn}")
    rel = f"scripts/experiments/e{nn}/analysis.py"
    oracle_text = (Path(os.environ["MG_R7_ORACLE"]) / rel).read_text(encoding="utf-8")
    oracle = load_oracle(Path(os.environ["MG_R7_ORACLE"]) / rel)
    step_list = (EP.REPO / rel).read_text(encoding="utf-8")
    c.expect(source_problems(step_list, banned) == [], f"source: step list checks {source_problems(step_list, banned)}")
    c.expect(source_problems(step_list + f"\ndef {banned[0]}(x):\n    return 0\n", banned) == [f"def {banned[0]}"],
             "source: a planted analysis function is found")
    manifest = json.loads((REAL / "manifest.json").read_text(encoding="utf-8"))
    c.expect(all(RX.sha256((REAL / n).read_bytes()) == h for n, h in manifest["files"].items()), "real: capture manifest")
    for name, paths in KEYS.items():
        doc = json.loads(real(name))
        for path in paths:
            v = doc
            for k in path:
                v = v[k] if isinstance(v, (dict, list)) and (isinstance(k, int) and len(v) > k or k in v) else KeyError
            c.expect(v is not KeyError, f"condition 9: {'.'.join(map(str, path))} in the real {name} capture")
    if not b.dev_bin:
        print("no binaries: source and capture checks only")
        return c.done()
    with tempfile.TemporaryDirectory(prefix=f"r7-e{nn}-") as tmp:
        body(c, b.dev_bin, oracle, oracle_text, Path(tmp))
    return c.done()
