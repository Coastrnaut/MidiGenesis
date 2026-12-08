"""research.r7_equiv_e07 (MG-939, Round 7 M3): the E07 step list plus `mg_evidence entry analyze --entry E07`
against the old analysis (oracle export, MG_R7_ORACLE): describe census, planted P cases, old and new side compared
(tests/r6/runner/entry_m3.py), then the T030 reader parity on planted malformed SMFs and the T031 raise parity. The
planted fixture repository gets a copy of the source list; the recorded sources are never read. Never registered,
never the holdout.
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "runner"))
from entry_m3 import *  # noqa: E402,F401,F403  (shared M3 harness helpers)

BANNED = ("compare", "named_notes", "covered", "rt_c08_2", "path_counts", "decompile_path", "crashed")


def e07_census(c, dev_bin, oracle):
    code, e = tool(dev_bin, "entry", "describe", "--entry", "E07")
    k = {n: v["value"] for n, v in e["result"]["constants"].items()}
    for name in ("ENGINE_DIRS", "SONGS", "SONG_IDS", "SEED", "COMMANDS", "X8", "DEVIATIONS", "RT_C19_2_REASON"):
        c.expect(k[name] == json.loads(json.dumps(getattr(oracle, name))), f"describe E07: {name} equals the old constant")
    c.expect(e["result"]["deviations"] == oracle.DEVIATIONS, "describe E07: deviations equal the old text and order")
    over = {n for n, v in e["result"]["constants"].items() if v["overridable"]}
    c.expect(over == {"ENGINE_DIRS", "SONG_IDS"}, f"describe E07: overridable {over}")


E07_OVR = {"ENGINE_DIRS": [], "SONG_IDS": ["main-01"]}


def e07_minimal(work, name, diff=None, export_code=0, export_data=None, release=True, diff_code=0):
    calls = [(["--help"], 0, real("help")), (["export"], export_code, real("export_mid") if export_data is None else export_data),
             (["snapshot"], 0, real("snapshot")), (["smf", "diff"], diff_code, diff or real("smf_diff_notes"))]
    unit = {"unit": "main-01", "kind": "r6_song", "seed": 20261203, "label": None, "a_file": True, "b_file": True,
            "calls": {"export": 2, "reimport": 3, "diff": 4}}
    return planted_run(work, name, "E07", calls, {"release": release, "catalog_call": 1, "units": [unit],
                                                  "recorded": {"status": "not_estimable", "missing_sources": ["x"],
                                                               "reason": "planted"}, "recorded_units": []})


def e07_p(c, dev_bin, work):
    code, e = analyze_run(dev_bin, e07_minimal(work, "ok"), "E07", E07_OVR)
    r = (e or {}).get("result") or {}
    res = r.get("result") or {}
    c.expect(code == 0 and res.get("outcome") == "support" and res["primary"]["estimate"] == 1.0 and
             set(r["written"]) == {"units.json", "roundtrip-paths.json"}, f"P E07: planted run -> support {str(e)[:600]}")
    lost = json.loads(real("smf_diff_notes"))
    lost["result"].update(lost=1, exact=lost["result"]["exact"] - 1, diffs=[{"kind": "notes", "track": "Lead", "count": 1}],
                          unreported=[{"kind": "notes", "track": "Lead", "count": 1}])
    code, e = analyze_run(dev_bin, e07_minimal(work, "lost", diff=json.dumps(lost).encode()), "E07", E07_OVR)
    res = (((e or {}).get("result") or {}).get("result")) or {}
    c.expect(code == 0 and res.get("outcome") == "contrary" and res["reason"] == "1 unreported difference(s): main-01 "
             "notes:Lead (1)", f"P E07: a lost note not covered -> contrary {str(res)[:500]}")
    lost["result"].update(reported=lost["result"]["unreported"], unreported=[])
    code, e = analyze_run(dev_bin, e07_minimal(work, "covered", diff=json.dumps(lost).encode()), "E07", E07_OVR)
    res = (((e or {}).get("result") or {}).get("result")) or {}
    c.expect(code == 0 and res.get("outcome") == "support" and res["secondary"]["drop_report"]["reported"] == 1,
             f"P E07: a covered lost note -> reported, support {str(res)[:400]}")
    code, e = analyze_run(dev_bin, e07_minimal(work, "crash", export_code=3, export_data=b""), "E07", E07_OVR)
    r = (e or {}).get("result") or {}
    c.expect(code == 0 and r["result"]["outcome"] == "not_estimable" and r["result"]["coverage"][0]["status"] ==
             "excluded:exit 3" and r["exclusions"] == [{"unit": "r6_song|main-01|20261203|export", "reason": "crash exit 3"}],
             f"P E07: crashed export -> excluded {str(e)[:500]}")
    code, e = analyze_run(dev_bin, e07_minimal(work, "nokey", diff=drop_key(real("smf_diff_notes"), "result", "f1")), "E07",
                          E07_OVR)
    c.expect(code == 5 and "result.f1" in e["error"]["message"], f"P E07: missing f1 -> exit 5 {e}")
    d = planted_run(work, "nocmd", "E07", [(["--help"], 0, env({"commands": [{"id": "export", "summary": "x"}]}))],
                    {"release": True, "catalog_call": 1, "units": [], "recorded": None, "recorded_units": []})
    code, e = analyze_run(dev_bin, d, "E07", E07_OVR)
    res = (((e or {}).get("result") or {}).get("result")) or {}
    c.expect(code == 0 and res.get("reason") == "midigenesis_ws (release) has no studio snapshot", f"P E07: catalog gap {res}")
    common_p(c, dev_bin, "E07", work / "common", e07_minimal, E07_OVR)


def e07_equivalence(c, dev_bin, oracle_text, work):
    songs = {"main-01": (EP.REPO / "tests/fixtures/mgl/genres/rock.mgl").read_text(encoding="utf-8"),
             "main-02": synthetic_plan(7)}
    old = bound(c, oracle_text, [
        ('ENGINE_DIRS = ("tests/fixtures/mgl/corpus/songs", "tests/fixtures/mgl/corpus/exercises", '
         '"tests/fixtures/mgl/genres")', 'ENGINE_DIRS = ("tests/fixtures/mgl/genres",)'),
        ('SONG_IDS = [f"main-{n:02d}" for n in range(1, 25)]', f"SONG_IDS = {list(songs)}")], "E07")
    ovr = {"ENGINE_DIRS": ["tests/fixtures/mgl/genres"], "SONG_IDS": list(songs)}
    extra = {"tests/fixtures/mgl/genres/pop.mgl": None, "scripts/experiments/corpus_sources.json": None,
             "scripts/experiments/corpus.py": None, "scripts/experiments/smf.py": None}
    runs = run_sides(c, dev_bin, "E07", songs, old, ovr, work, extra)
    compare(c, dev_bin, "E07", runs, work, ["units.json", "roundtrip-paths.json"], (["smf", "diff"],))
    c.expect(runs["new"].get("primary", {}).get("n_units") == 3, f"E07: 3 units {runs['new'].get('primary')}")


COPIED = ("notes_a", "notes_b", "exact", "lost", "added", "diffs", "f1", "tempo_identical", "metre_identical",
          "reported", "unreported", "drop_items")


def roundtrip_files(dev_bin, work, name, text):
    d = work / name
    (d / "pkg").mkdir(parents=True)
    (d / "plan.mgl").write_text(text, encoding="utf-8")
    studio_ws(dev_bin, "export", "--input", d / "plan.mgl", "--seed", 20261203, "--format", "package", "--out", d / "pkg")
    a, report = d / "pkg" / "song" / "full_composition.mid", d / "pkg" / "song" / "export_report.json"
    studio_ws(dev_bin, "snapshot", "--input", a, "--out", d / "reimport.mid", "--overwrite")
    return a, d / "reimport.mid", report


def parity_row(dev_bin, oracle, case, a, b, report):
    items = json.loads(report.read_text(encoding="utf-8")).get("items", []) if report.is_file() else []
    try:
        old, old_err = oracle.compare(a.read_bytes(), b.read_bytes(), items), None
    except Exception as e:  # the old record: the analysis raised (runner not_run)
        old, old_err = None, type(e).__name__
    code, e = studio_ws(dev_bin, "smf", "diff", "--a", a, "--b", b, "--what", "notes",
                        *(["--drop-report", report] if report.is_file() else []))
    new = (e or {}).get("result") if code == 0 else None
    line = (f"| {case} | {'yes' if old is not None else 'no (' + old_err + ')'} | "
            f"{old['lost'] if old is not None else '-'} | {code} | {new['lost'] if new is not None else '-'} |")
    return old, new, line


def e07_reader_parity(c, dev_bin, work):
    oracle = load_oracle(Path(os.environ["MG_R7_ORACLE"]) / "scripts/experiments/e07/analysis.py")
    doc = (EP.REPO / "docs/lab/engineering/rounds/round7/equivalence/e07.md").read_text(encoding="utf-8")
    lines = []
    for name, text in (("rock", (EP.REPO / "tests/fixtures/mgl/genres/rock.mgl").read_text(encoding="utf-8")),
                       ("synthetic-7", synthetic_plan(7))):
        a, b, report = roundtrip_files(dev_bin, work, name, text)
        old, new, line = parity_row(dev_bin, oracle, f"{name} (studio export)", a, b, report)
        c.expect(old is not None and new is not None and all(old[k] == new[k] for k in COPIED),
                 f"T030 {name}: old smf.py compare and `studio smf diff --what notes` give the same fields")
        lines.append(line)
        for case, plant in MALFORMED.items():
            bad = b.parent / f"{case.replace(' ', '_')}.mid"
            bad.write_bytes(plant(b.read_bytes()))
            old, new, line = parity_row(dev_bin, oracle, f"{name}: {case}", a, bad, report)
            same = (old is None) == (new is None) and (old is None or old["lost"] == new["lost"])
            c.expect(same or line in doc, f"T030 {name}: {case}: equal counts, or the difference is listed in "
                                          f"equivalence/e07.md: {line}")
            lines.append(line)
    print("T030 reader parity table:\n" + "\n".join(lines))
    c.expect(all(ln in doc for ln in lines), "T030: equivalence/e07.md holds the reader parity table as measured")
    # T031 raise parity: a malformed drop report (old json.loads raised) and a failing `smf diff` (old smf.read raised)
    a, b, report = roundtrip_files(dev_bin, work, "badreport", synthetic_plan(11))
    report.write_text("{not json", encoding="utf-8")
    try:
        oracle.compare(a.read_bytes(), b.read_bytes(), json.loads(report.read_text(encoding="utf-8")).get("items", []))
        old_raised = None
    except ValueError as e:
        old_raised = type(e).__name__
    code, _ = studio_ws(dev_bin, "smf", "diff", "--a", a, "--b", b, "--what", "notes", "--drop-report", report)
    c.expect(old_raised == "JSONDecodeError" and code != 0, f"T031 E07: malformed drop report: old raised "
                                                            f"{old_raised}, new smf diff exit {code}")
    err = json.dumps({"ok": False, "error": {"code": "studio.io.smf", "message": "planted"}}).encode()
    d = e07_minimal(work / "t031", "diff_fails", diff=err, diff_code=4)
    code, e = analyze_run(dev_bin, d, "E07", E07_OVR)
    c.expect(code == 5 and e["error"]["code"] == "entry.validation.smf_diff", f"T031 E07: a failing smf diff -> exit 5 "
                                                                               f"(old: the analysis raised) {e}")


def body(c, dev_bin, oracle, oracle_text, work):
    e07_census(c, dev_bin, oracle)
    e07_p(c, dev_bin, work / "p")
    e07_equivalence(c, dev_bin, oracle_text, work / "s")
    e07_reader_parity(c, dev_bin, work / "r")


if __name__ == "__main__":
    sys.exit(run("E07", BANNED, body))
