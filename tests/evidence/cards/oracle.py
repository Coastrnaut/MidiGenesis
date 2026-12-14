"""MG-912 oracle: `mg_evidence cards fold|check` against evidence.py validity write|check|summary-check (MG-807).

    python -I oracle.py EXE STUDIO WORK
Copies the experiments file and the metric cards into two temporary roots, then for each step changes both roots the
same way (validity_plant), runs evidence.py validity_main on one and mg_evidence on the other with the same studio,
and compares exit code, stdout and every written file. Prints FAIL lines, then a count.
"""
import contextlib
import io
import json
import shutil
import subprocess
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(REPO / "scripts" / "experiments"))
sys.path.insert(0, str(REPO / "tests" / "r6" / "runner"))
import oracle_evidence  # noqa: E402  (MG-964: the pre-MG-964 evidence.py; the repository's forwards to mg_evidence)
EV = oracle_evidence.load()
import freeze  # noqa: E402

EXE, STUDIO, WORK = sys.argv[1], sys.argv[2], Path(sys.argv[3])
PY, CPP = WORK / "py", WORK / "cpp"
VERBS = {"fold": ("write", ["cards", "fold"]), "check": ("check", ["cards", "check"]),
         "summary": ("summary-check", ["cards", "check", "--summary-only"])}
fails, steps = [], 0
# MG-1112 moved the metric cards out of docs/; the old evidence.py still renders them at its own path. Each root holds them
# where its program reads them, and the compared file names use CARDS for either folder.
_CARDS = Path(EV.METRIC_CARDS)  # the oracle loader may already point the old constant at the new folder (4e0de9fc1)
NEW_CARDS = (_CARDS.as_posix() if _CARDS.is_relative_to("tests/resources/generated")
             else "tests/resources/generated/" + _CARDS.relative_to("docs/lab").as_posix())  # MG-1112 move rule
STANDING = "exploratory RC1 result (owner 2026-12-09; not confirmatory evidence)"  # MG-3587, mg_evidence only


def cards(root):
    return EV.METRIC_CARDS if root == PY else NEW_CARDS


def files(root):
    out = {}
    for base in (EV.VALIDITY_DIR, cards(root)):
        for p in sorted((root / base).rglob("*")):
            if p.is_file():
                data = p.read_bytes().replace(b"\r\n", b"\n")
                if p.name == "index.json" and root == CPP:  # MG-3587 adds the RC1 standing; the rest must match
                    data = data.replace(b',\n   "standing": "' + STANDING.encode() + b'"', b"")
                out[p.relative_to(root).as_posix().replace(cards(root), "CARDS")] = data
    s = root / EV.VALIDITY_SUMMARY
    out["summary"] = s.read_bytes().replace((", " + STANDING).encode(), b"") if s.is_file() and root == CPP else (
        s.read_bytes() if s.is_file() else None)
    out["tmp"] = sorted(p.name for p in (root / "out").glob("validity-check-*")) if (root / "out").is_dir() else []
    return out


def step(name, verb, change=None, expect=None, studio=True, code_only=False):
    global steps
    steps += 1
    for root in (PY, CPP):
        if change:
            change(root)
    action, words = VERBS[verb]
    extra = ["--studio", STUDIO if studio is True else studio] if studio else []
    out, err = io.StringIO(), io.StringIO()
    with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
        prc = EV.validity_main([action, "--root", str(PY), *extra])
    pout = out.getvalue()
    pout = pout[:pout.rfind("}\n") + 2] if prc == 0 else ""
    r = subprocess.run([EXE, *words, "--root", str(CPP), *extra], capture_output=True, timeout=900)
    cout, cerr = r.stdout.decode("utf-8"), r.stderr.decode("utf-8")
    pout = pout.replace(EV.METRIC_CARDS, "CARDS")  # only the cards folder differs (MG-1112); every other byte is compared
    cout, cerr = cout.replace(NEW_CARDS, "CARDS"), cerr.replace(NEW_CARDS, "CARDS")
    err = io.StringIO(err.getvalue().replace(EV.METRIC_CARDS, "CARDS"))
    same_err = code_only or prc == 0 or err.getvalue() == cerr
    if prc != r.returncode or pout != cout or not same_err:
        fails.append(f"{name}: exit {r.returncode} vs {prc}\n--- python\n{pout}{err.getvalue()}--- mg_evidence\n{cout}{cerr}")
    elif files(PY) != files(CPP):
        a, b = files(PY), files(CPP)
        fails.append(f"{name}: files differ: {sorted(k for k in set(a) | set(b) if a.get(k) != b.get(k))}")
    elif expect and expect not in pout + cerr:
        fails.append(f"{name}: '{expect}' not in {pout}{cerr}")


def plant(eid, outcome, side, **kw):
    return lambda root: EV.validity_plant(root, eid, outcome, side, **kw)


def edit(rel, old, new):
    def change(root):
        p = root / rel.replace("{cards}", cards(root))
        p.write_bytes(p.read_bytes().replace(old, new, 1))
    return change


shutil.rmtree(WORK, ignore_errors=True)
for root in (PY, CPP):
    (root / freeze.EXPERIMENTS).parent.mkdir(parents=True)
    shutil.copyfile(REPO / freeze.EXPERIMENTS, root / freeze.EXPERIMENTS)
    shutil.copytree(REPO / NEW_CARDS, root / cards(root))
ids = [c["id"] for c in EV.card_render(PY, Path(STUDIO))["cards"]]
a, b, c3, d4, e5 = ids[:5]
step("needs studio", "fold", studio=None, expect="needs --studio")
step("studio missing", "fold", studio=str(WORK / "no-such-studio.exe"), expect="missing")
step("check without index", "check", expect="index.json missing")
step("summary missing", "summary", studio=None, expect="missing")
step("no results", "fold", expect='"not_run"')
step("summary no results", "summary", studio=None, expect='"ok"')
step("check no results", "check", expect='"outcome": "ok"')
step("planted fold", "fold", lambda r: [
    plant("E41", "contrary", [{"metric": a, "relation": "transpose", "state": "held"},
                              {"metric": a, "relation": "tempo_scale", "state": "violated"},
                              {"metric": b, "relation": "transpose", "state": "unchecked"},
                              {"metric": b, "relation": "track_reorder", "state": "violated"}], reason="planted | contrary")(r),
    plant("E43", "support", [
        {"metric": c3, "stratum": "H", "verdict": "holds", "median_song_rho": 0.41, "median_interval": [0.2, 0.6],
         "auc": {"estimate": 0.7, "interval": [0.55, 0.81]}},
        {"metric": c3, "stratum": "H", "verdict": "fails", "auc": {"estimate": 0.4, "interval": [0.3, 0.5]}},
        {"metric": d4, "stratum": "H", "verdict": "other", "auc": {"interval": [0.45, 0.6]}},
        {"metric": e5, "stratum": "L", "verdict": "holds"}, {"metric": a, "stratum": "H", "control": True}])(r),
    plant("E44", "support", {"metrics": [a, d4, e5, b], "n": 24, "rho": [
        [1, 0.95, 0.1, None], [0.95, 1, 0.2, 0.1], [0.1, 0.2, 1, 0.8123456789], [None, 0.1, 0.8123456789, 1]]},
        primary={"estimate": 2.4, "interval": [2.1, 2.7]})(r)], '"folded"')
step("check planted", "check", expect='"outcome": "ok"')
step("summary planted", "summary", studio=None, expect='"ok"')
step("edited result", "check", edit(f"{EV.RESULTS}/E-41/result.json", b"planted | contrary", b"edited by hand"), '"broken"')
step("restored result", "check", edit(f"{EV.RESULTS}/E-41/result.json", b"edited by hand", b"planted | contrary"), '"ok"')
step("edited page", "check", edit("{cards}/" + f"{a}.md", b"| holds |", b"| fails |"), '"stale"')
step("restored page", "check", edit("{cards}/" + f"{a}.md", b"| fails |", b"| holds |"), '"ok"')
step("extra page", "check", lambda r: (r / cards(r) / "zz-extra.md").write_text("x\n"), "not a rendered page")
step("extra page removed", "check", lambda r: (r / cards(r) / "zz-extra.md").unlink(), '"ok"')
step("changed side", "check", edit(f"{EV.RESULTS}/E-44/matrix.json", b"24", b"25"), "changed since the fold")
step("edited card-results", "check", edit(f"{EV.VALIDITY_DIR}/E-41.json", b"holds", b"fails"), "differs from the index")
step("stale summary", "summary", edit(EV.VALIDITY_SUMMARY, b"Counts: failing ", b"Counts: failing 9"), '"stale"', studio=None)
step("refold", "fold", plant("E43", "not_estimable", None, reason="planted", secondary={"construct_map": {"x": [[c3, 1], [e5, 2]]}}))
step("null E41", "fold", plant("E41", "null", [{"metric": a, "relation": "transpose", "state": "held"}], reason="planted null"))
step("malformed matrix", "fold", plant("E44", "support", {"metrics": [a, d4], "rho": "not a matrix"},
                                       primary={"estimate": 2.4, "interval": [2.1, 2.7]}), "matrix.json malformed")
step("missing rho", "fold", plant("E44", "support", {"metrics": [a, d4]}), "KeyError")
step("bad cell", "fold", plant("E44", "support", {"metrics": [a, d4], "rho": [[1, "x"], ["x", 1]]}), "TypeError")
step("bad E41 row", "fold", plant("E41", "support", ["x"]), "AttributeError")
step("unknown metric", "fold", plant("E41", "support", [{"metric": "no.such_metric", "relation": "transpose", "state": "held"}]),
     "no.such_metric")
step("check refused state", "check", expect='"ok"')

# Gate-prep fix 2026-12-14 (research ruling 255): mg_evidence only (the old evidence.py folds both cases the earlier way), on a third
# root so the compared roots stay equal. A recorded not_run folds as "not run"; an estimated result without its side file
# is refused, never folded with no cells.
ONLY = WORK / "cpp-only"
(ONLY / freeze.EXPERIMENTS).parent.mkdir(parents=True)
shutil.copyfile(REPO / freeze.EXPERIMENTS, ONLY / freeze.EXPERIMENTS)
shutil.copytree(REPO / NEW_CARDS, ONLY / NEW_CARDS)


def cpp_only(name, change, expect, absent=None):
    global steps
    steps += 1
    change(ONLY)
    r = subprocess.run([EXE, "cards", "fold", "--root", str(ONLY), "--studio", STUDIO], capture_output=True, timeout=900)
    out = r.stdout.decode("utf-8") + r.stderr.decode("utf-8")
    index = ONLY / EV.VALIDITY_DIR / "index.json"
    entries = {x["entry"]: x for x in json.loads(index.read_text(encoding="utf-8"))["entries"]} if index.is_file() else {}
    if r.returncode != 0 or not expect(entries) or (absent and absent in out):
        fails.append(f"{name}: exit {r.returncode}, entries {entries}\n{out}")


def recorded(eid, outcome, after=None, **kw):
    """Plant a result, record it with `mg_evidence results write` (the committed registry), then apply `after`."""
    def change(root):
        plant(eid, outcome, None, **kw)(root)
        subprocess.run([EXE, "results", "write", "--root", str(root)], capture_output=True, timeout=900, check=True)
        if after:
            after(root)
    return change


cpp_only("recorded not_run folds as not run",
         recorded("E44", "not_run", reason="analysis_error: RuntimeError"),
         lambda en: en.get("E44") == {"entry": "E44", "state": "not run"}, absent="analysis_error")
cpp_only("not_run differing from the committed registry is refused",
         recorded("E44", "not_run", edit(f"{EV.RESULTS}/E-44/result.json", b"RuntimeError", b"EditedError"),
                  reason="analysis_error: RuntimeError"),
         lambda en: en.get("E44", {}).get("state") == "refused"
         and "differs from the committed registry" in en["E44"].get("reason", ""))
cpp_only("not_run absent from a committed registry is refused",
         lambda root: [plant("E44", "not_run", None, reason="x")(root), (root / EV.RESULTS / "registry.json").unlink()],
         lambda en: en.get("E44", {}).get("state") == "refused"
         and "differs from the committed registry" in en["E44"].get("reason", ""))
cpp_only("null outcome without a side file is refused, not folded with no cells",
         lambda root: [plant("E44", "x", None)(root), edit(f"{EV.RESULTS}/E-44/result.json", b'"outcome": "x"', b'"outcome": null')(root),
                       edit(f"{EV.RESULTS}/E-44/manifest.json", b'"outcome": "x"', b'"outcome": null')(root)],
         lambda en: en.get("E44", {}).get("state") == "refused" and "is not a string" in en["E44"].get("reason", ""))
cpp_only("unknown outcome is refused, not folded as not run",
         recorded("E44", "maybe", reason="x"),
         lambda en: en.get("E44", {}).get("state") == "refused" and "unknown outcome" in en["E44"].get("reason", ""))
cpp_only("failed analysis of a run entry is refused, not folded",
         plant("E44", "support", {"metrics": [a, d4]}, primary={"estimate": 2.4, "interval": [2.1, 2.7]}),
         lambda en: en.get("E44", {}).get("state") == "refused" and "KeyError" in en["E44"].get("reason", ""))
cpp_only("estimated E41 without pairs.json is refused",
         plant("E41", "contrary", None, reason="planted"),
         lambda en: en.get("E41", {}).get("state") == "refused" and "pairs.json missing" in en["E41"].get("reason", ""))
E41_SIDE = [{"metric": a, "relation": "transpose", "state": "held"},
            {"metric": a, "relation": "tempo_scale", "state": "violated"}]
RC1 = "3190b5597e03c27e7654af6060f7b9c455e4675c"
RC1_RECORD = Path(EV.RESULTS).parent / "evidence-build.json"  # beside the results folder


def rc1_record(root):
    (root / RC1_RECORD).write_text(
        json.dumps({"feature": "MG-769", "source_commit": RC1}), encoding="utf-8")


def manifest_commit(commit):
    def change(root):
        p = root / EV.RESULTS / "E-41" / "manifest.json"
        m = json.loads(p.read_text(encoding="utf-8"))
        m["evidence_source_commit"] = commit
        p.write_text(json.dumps(m), encoding="utf-8")
    return change


cpp_only("estimated E41 with pairs.json folds its cells; no RC1 manifest, no standing",
         lambda r: [rc1_record(r), plant("E41", "contrary", E41_SIDE, reason="planted")(r)],
         lambda en: en.get("E41", {}).get("state") == "folded" and en["E41"].get("metrics") == 1
         and "standing" not in en["E41"] and STANDING not in (ONLY / EV.VALIDITY_SUMMARY).read_text(encoding="utf-8"))
cpp_only("non-RC1 build commit gets no standing",
         lambda r: [plant("E41", "contrary", E41_SIDE, reason="planted")(r), manifest_commit("0" * 40)(r)],
         lambda en: en.get("E41", {}).get("state") == "folded" and "standing" not in en["E41"])
LATER = "1" * 40
cpp_only("MG-769 record named in a newer record's supersedes keeps the label",
         lambda r: [plant("E41", "contrary", E41_SIDE, reason="planted")(r), manifest_commit(RC1)(r),
                    (r / RC1_RECORD).write_text(json.dumps(
                        {"feature": "MG-3585", "source_commit": LATER,
                         "supersedes": {"feature": "MG-769", "source_commit": RC1}}), encoding="utf-8")],
         lambda en: en.get("E41", {}).get("standing") == STANDING)
cpp_only("a result of the superseding build gets no standing",
         lambda r: [plant("E41", "contrary", E41_SIDE, reason="planted")(r), manifest_commit(LATER)(r)],
         lambda en: en.get("E41", {}).get("state") == "folded" and "standing" not in en["E41"])
cpp_only("RC1 result is labelled exploratory RC1 result",
         lambda r: [plant("E41", "contrary", E41_SIDE, reason="planted")(r), manifest_commit(RC1)(r)],
         lambda en: en.get("E41", {}).get("standing") == STANDING and "confirmatory evidence)" in
         (ONLY / EV.VALIDITY_SUMMARY).read_text(encoding="utf-8"))
for f in fails:
    print(f"FAIL {f}")
print(f"r7_cards steps {steps}, failures {len(fails)}")
sys.exit(1 if fails else 0)
