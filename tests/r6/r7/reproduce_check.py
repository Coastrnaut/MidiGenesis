"""MG-954 evidence.r7_reproduce: `mg_evidence reproduce` against evidence.py reproduce (the oracle).

On a planted pipeline root (MG-823's: entries E81 and E82, the slot binaries recorded as a synthetic evidence build,
one clean run committed as results of record, a planted inventory and table spec, the rendered claim table and tables)
both tools reproduce the same cases into separate output folders: reproduced, a planted committed-value difference, a
planted table-line difference, timing and volatile edits, a wrong build, no record, a missing build folder and no
--build-dir. Exit codes, the error line and reproduce-report.json (and stdout) must be byte-identical after the output
folder name (`run`, declared volatile) is blanked. The run-of-record guard refuses three --out folders (the results of
record, the evidence release, a run folder holding summary.json) with exit 2 and writes nothing; the committed files'
hashes are the same before and after. One planted failing verdict (a changed report byte) must be reported. Planted
roots only (never the repository checkout, never out/r6-holdout). Prints `r7_reproduce: OK` only when everything held.

MG-954 Part 2 (`--tracks`, evidence.r7_reproduce_tracks): `mg_evidence reproduce --track A|B|C [--causes FILE]` on the
same planted root against docs/lab/paper/v2/reproduction-rules.md (no evidence.py counterpart): the six planted cases
(a float within its class tolerance under B: reproduced_within_tolerance with float_order; outside it: failed
unexplained; the same small change under A and C: failed; a changed category: failed; a changed manifest input hash:
failed input_drift; a library_unspecified cause file entry: not_reproduced, exit 5), reproduce-report.json and stdout
byte-equal with and without --track, the usage and cause-file refusals, and one planted failing verdict. Prints
`r7_reproduce_tracks: OK` only when everything held.
"""
import argparse
import hashlib
import json
import re
import sys
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[2]
sys.path.insert(0, str(REPO / "tests" / "r6" / "pipeline" / "reproduce"))
import test_reproduce as T  # noqa: E402
PP = T.PP

FAIL, COUNT, NAME = [], [0], ["r7_reproduce"]
RUN = re.compile(rb'"run": "[^"]*"')


def expect(cond, what):
    COUNT[0] += 1
    if not cond:
        FAIL.append(what)
        print("FAIL", what)
    return cond


class Ck:  # the Checks interface committed_root expects
    def expect(self, cond, what):
        expect(cond, what)


def norm(data: bytes) -> bytes:
    """Blank `run` (the output folder name) and drop the timing list (MAC-TEST-037). Each tool re-runs the entries at its
    own wall-clock time, and a timing value is listed only when it differs from the committed one: a re-run that starts
    or ends in the same UTC second as the committed run lists nothing for that key, one a second later lists it. Which
    keys are listed therefore depends on machine load, not on the code; timing values are listed, never compared
    (evidence.py TIMING_KEYS). The planted timing edits are checked by timing_listed() instead."""
    data = RUN.sub(b'"run": "RUN"', data.replace(b"\r\n", b"\n"))
    try:
        doc = json.loads(data)
    except ValueError:
        return data
    doc.pop("timing", None)
    return json.dumps(doc, indent=2, sort_keys=True).encode()


def timing_listed(res, where, path, committed):
    """Both tools list the planted timing value: the committed side as planted (the re-run side is
    the re-run value, null for a key the re-run does not write)."""
    for tool, (_, rep) in res.items():
        doc = json.loads(rep or b"{}")
        hit = [t for t in doc.get("timing", []) if t.get("where") == where and t.get("path") == path]
        expect(len(hit) == 1 and hit[0].get("committed") == committed and "rebuilt" in hit[0]
               and hit[0].get("class") == "timing", f"timing ({tool}): {where} {path} not listed as planted: {hit}")


def both(p, name, ev, *args, out=True, want=None):
    """Both tools on the same planted root and arguments; returns {tool: (proc, report bytes)}."""
    res = {}
    for tool in ("python", "evidence"):
        PP.TOOL["name"], PP.TOOL["exe"] = tool, ev
        extra = ["--out", str(p.tmp / f"{name}-{tool}")] if out else []
        r = T.run_reproduce(p, *args, *extra)
        rep = p.tmp / f"{name}-{tool}" / "reproduce-report.json"
        res[tool] = (r, rep.read_bytes() if rep.is_file() else b"")
    (ro, do), (rn, dn) = res["python"], res["evidence"]
    dn = declared(dn, p.tmp / f"{name}-evidence")
    expect(ro.returncode == rn.returncode, f"{name}: exit old {ro.returncode} new {rn.returncode}: {rn.stderr[-300:]}")
    if want is not None:
        expect(rn.returncode == want, f"{name}: exit {rn.returncode}, want {want}: {rn.stderr[-300:]}")
    expect(norm(do) == norm(dn), f"{name}: reports differ: {first_diff(norm(do), norm(dn))}")
    tl = {t: sorted(f"{x.get('where')} {x.get('path')}" for x in (json.loads(d or b"{}").get("timing") or []))
          for t, d in (("python", do), ("evidence", dn))}
    if tl["python"] != tl["evidence"]:  # informational: the wall-clock part norm() leaves out
        print(f"{name}: timing lists differ (load-dependent, not compared): python {tl['python']} evidence {tl['evidence']}")
    expect(norm(ro.stdout.encode("utf-8")) == norm(declared(rn.stdout.encode("utf-8"), p.tmp / f"{name}-evidence")),
           f"{name}: stdout differs")
    if ro.returncode not in (0, 2, 5):
        expect(ro.stderr.strip().splitlines()[-1:] == rn.stderr.strip().splitlines()[-1:],
               f"{name}: error line old {ro.stderr.strip()[-200:]!r} new {rn.stderr.strip()[-200:]!r}")
    return res


def declared(data: bytes, out: Path) -> bytes:
    """mg_evidence's report with its declared difference from the oracle taken out (MG-769 amendment 001): the re-run
    manifests carry run_environment, which the pre-MG-964 oracle never wrote. mg_evidence excludes it from the
    comparison (never counted) and reports it apart: `classes.excluded_keys` and the informational top-level
    `run_environment` block. Both leave the report before the byte comparison; every other key is compared as before.
    `out` is kept for the callers (the run folder of this tool)."""
    try:
        doc = json.loads(data)
    except ValueError:
        return data
    if not isinstance(doc, dict):
        return data
    (doc.get("classes") or {}).pop("excluded_keys", None)
    doc.pop("run_environment", None)
    return json.dumps(doc, indent=2).encode()


def first_diff(a: bytes, b: bytes) -> str:
    la, lb = a.decode("utf-8", "replace").splitlines(), b.decode("utf-8", "replace").splitlines()
    for i in range(max(len(la), len(lb))):
        x, y = (la[i] if i < len(la) else "<none>"), (lb[i] if i < len(lb) else "<none>")
        if x != y:
            return f"line {i + 1}: old {x[:200]!r} new {y[:200]!r}"
    return "same lines"


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("--evidence", required=True)
    ap.add_argument("--midigenesis", required=True)
    ap.add_argument("--studio-core", required=True)
    ap.add_argument("--tracks", action="store_true")
    a = ap.parse_args(argv)
    if a.tracks:
        NAME[0] = "r7_reproduce_tracks"
        return tracks_main(a)
    ev = a.evidence
    bins = {"midigenesis": a.midigenesis, "midigenesis_studio_core": a.studio_core}
    t0 = time.monotonic()
    with PP.Pipeline(["E81", "E82"], bins=bins, evidence=True) as p:
        if not expect(p.root.resolve() != REPO.resolve(), "the planted root is the repository checkout"):
            return report()
        PP.TOOL["name"] = "python"
        clean = T.committed_root(p, Ck())
        before = T.tree_hashes(p.root)
        res = both(p, "reproduced", ev, "--build-dir", str(p.pl.bin_root), want=0)
        doc = json.loads(res["evidence"][1] or b"{}")
        expect(doc.get("outcome") == "reproduced" and (doc.get("compared") or {}).get("entries") == 2,
               f"reproduced: {doc.get('outcome')} {doc.get('compared')}")
        # the run-of-record guard: three refused output folders, nothing written
        for label, out in (("results of record", p.root / T.RESULTS / "E-81" / "x"),
                           ("evidence release", p.root / T.RELEASE / "tables"),
                           ("run folder", clean / "E-81")):
            PP.TOOL["name"], PP.TOOL["exe"] = "evidence", ev
            r = T.run_reproduce(p, "--build-dir", str(p.pl.bin_root), "--out", str(out))
            expect(r.returncode == 2 and "run of record" in r.stderr, f"guard {label}: exit {r.returncode} {r.stderr[-200:]}")
            expect(not (out / "reproduce-report.json").exists() and not (out / "pipeline").exists(),
                   f"guard {label}: something was written")
        expect(T.tree_hashes(p.root) == before, "a committed file changed")
        # timing and volatile edits only: reproduced, the planted timing values listed by both tools
        T.edit_json(p.root / T.RESULTS / "E-81" / "manifest.json",
                    lambda d: d.update(started_utc="2020-01-01T00:00:00Z", wall_ms=12345))
        T.edit_json(p.root / T.RESULTS / "E-82" / "manifest.json", lambda d: d.update(host="planted-host"))
        p.pl.commit()
        res = both(p, "timing", ev, "--build-dir", str(p.pl.bin_root), want=0)
        timing_listed(res, "E-81/manifest.json", "started_utc", "2020-01-01T00:00:00Z")
        timing_listed(res, "E-81/manifest.json", "wall_ms", 12345)
        # run_environment is excluded and reported (MG-769 amendment 001): a committed record with another toolchain
        # field and another Python version still reproduces (exit 0), and both fields are listed with both values
        man81 = p.root / T.RESULTS / "E-81" / "manifest.json"
        saved81 = man81.read_bytes()
        T.edit_json(man81, lambda d: d.update(run_environment={"compiler": "MSVC 19.40 (planted)",
                                                                "python_version": "3.11.0"}))
        p.pl.commit()
        PP.TOOL["name"], PP.TOOL["exe"] = "evidence", ev
        r = T.run_reproduce(p, "--build-dir", str(p.pl.bin_root), "--out", str(p.tmp / "environment-evidence"))
        rep = p.tmp / "environment-evidence" / "reproduce-report.json"
        env = json.loads(rep.read_bytes()).get("run_environment", {}) if rep.is_file() else {}
        e81 = next((e for e in env.get("entries", []) if e.get("where") == "E-81/manifest.json"), {})
        got = {d.get("field"): (d.get("original"), d.get("rerun")) for d in e81.get("differs", [])}
        rerun_py = (e81.get("rerun") or {}).get("python_version")
        expect(r.returncode == 0 and env.get("class") == "excluded"
               and got.get("compiler") == ("MSVC 19.40 (planted)", "<absent>")
               and got.get("python_version") == ("3.11.0", rerun_py) and rerun_py not in (None, "3.11.0")
               and (e81.get("original") or {}).get("compiler") == "MSVC 19.40 (planted)",
               f"environment: exit {r.returncode} {env.get('class')} {got} {r.stderr[-200:]}")
        man81.write_bytes(saved81)
        p.pl.commit()
        # a planted committed value and a planted table line
        res_file = p.root / T.RESULTS / "E-81" / "result.json"
        T.edit_json(res_file, lambda d: d["primary"].update(estimate=d["primary"]["estimate"] + 2.0))
        p.pl.commit()
        res = both(p, "value", ev, "--build-dir", str(p.pl.bin_root), want=5)
        T.edit_json(res_file, lambda d: d["primary"].update(estimate=d["primary"]["estimate"] - 2.0))
        table = p.root / T.RELEASE / "tables" / "results-summary.md"
        table.write_text(table.read_text(encoding="utf-8").replace("| 1.000 |", "| 1.001 |", 1), encoding="utf-8")
        p.pl.commit()
        both(p, "table line", ev, "--build-dir", str(p.pl.bin_root), want=5)
        # failures
        both(p, "missing build", ev, "--build-dir", str(p.tmp / "no-such-build"), want=3)
        both(p, "no build-dir", ev, out=False, want=2)
        rec = p.root / "docs/lab/engineering/rounds/round6/evidence-build.json"
        saved = rec.read_bytes()
        T.edit_json(rec, lambda d: d.update(source_commit="0" * 40))
        p.pl.commit()
        both(p, "wrong build", ev, "--build-dir", str(p.pl.bin_root), want=5)
        rec.unlink()
        p.pl.commit()
        both(p, "no record", ev, "--build-dir", str(p.pl.bin_root), want=3)
        rec.write_bytes(saved)
        p.pl.commit()
        # planted failing verdict: one changed report byte must be reported
        data = norm(res["evidence"][1])
        expect(data != data.replace(b'"differs"', b'"differS"', 1), "planted report byte not reported")
    print(f"r7_reproduce: comparison time {time.monotonic() - t0:.1f} s (informational)")
    return report()


def report():
    if FAIL:
        print(f"{NAME[0]}: FAILED ({len(FAIL)} of {COUNT[0]} checks)")
        return 1
    print(f"{NAME[0]}: OK ({COUNT[0]} checks)")
    return 0


# ------------------------------------------------------------------------------------- MG-954 Part 2: --track
VOLATILE_MANIFEST = {"manifest_sha256", "envelope_sha256", "binary_sha256_informational"}


def track_run(p, ev, name, track=None, causes=None):
    """`mg_evidence reproduce` with an optional --track; returns (proc, report bytes, track document or None)."""
    PP.TOOL["name"], PP.TOOL["exe"] = "evidence", ev
    out = p.tmp / name
    extra = (["--track", track] if track else []) + (["--causes", str(causes)] if causes else [])
    r = T.run_reproduce(p, "--build-dir", str(p.pl.bin_root), "--out", str(out), *extra)
    rep = out / "reproduce-report.json"
    trk = out / "reproduce-track.json"
    return r, rep.read_bytes() if rep.is_file() else b"", json.loads(trk.read_text(encoding="utf-8")) if trk.is_file() else None


def entry(doc, eid):
    return next((e for e in (doc or {}).get("entries", []) if e["id"] == eid), {})


def small_float(doc, path=()):
    """The path of the first float in [0, 1] of a result (a ratio-class value), else None."""
    if isinstance(doc, dict):
        for k in sorted(doc):
            got = small_float(doc[k], path + (k,))
            if got:
                return got
    elif isinstance(doc, float) and 0.0 < doc < 1.0 - 1e-6:
        return path
    return None


def at(doc, path):
    for k in path[:-1]:
        doc = doc[k]
    return doc


def label_ok(doc, want_label, want_cause):
    e = entry(doc, "E81")
    return e.get("label") == want_label and want_cause in e.get("causes", [])


def track_case(p, ev, name, edit, undo, want_label, want_cause, tracks=("B",), causes=None, want_exit=5):
    edit()
    p.pl.commit()
    doc = None
    for tr in tracks:
        r, _, doc = track_run(p, ev, f"{name}-{tr}", tr, causes)
        e = entry(doc, "E81")
        expect(label_ok(doc, want_label, want_cause),
               f"{name} (Track {tr}): label {e.get('label')} causes {e.get('causes')}, want {want_label} {want_cause}: "
               f"{r.stderr[-300:]}")
        expect(r.returncode == want_exit, f"{name} (Track {tr}): exit {r.returncode}, want {want_exit}")
        if want_label != "reproduced":
            expect(entry(doc, "E82").get("label") == "reproduced", f"{name} (Track {tr}): E82 {entry(doc, 'E82')}")
    undo()
    p.pl.commit()
    return doc


def tracks_main(a):
    ev = a.evidence
    bins = {"midigenesis": a.midigenesis, "midigenesis_studio_core": a.studio_core}
    with PP.Pipeline(["E81", "E82"], bins=bins, evidence=True) as p:
        if not expect(p.root.resolve() != REPO.resolve(), "the planted root is the repository checkout"):
            return report()
        PP.TOOL["name"] = "python"
        T.committed_root(p, Ck())
        res_file = p.root / T.RESULTS / "E-81" / "result.json"
        man_file = p.root / T.RESULTS / "E-81" / "manifest.json"
        saved_res, saved_man = res_file.read_bytes(), man_file.read_bytes()

        def restore():
            res_file.write_bytes(saved_res)
            man_file.write_bytes(saved_man)
        # no difference: every entry reproduced under A, B and C; the report byte-equal with and without --track
        r0, rep0, _ = track_run(p, ev, "plain")
        for tr in ("A", "B", "C"):
            r, rep, doc = track_run(p, ev, f"clean-{tr}", tr)
            expect(r.returncode == 0 and doc and doc.get("counts", {}).get("reproduced") == 2
                   and doc.get("schema") == "midigenesis.r7.reproduce_track.v1" and doc.get("track") == tr,
                   f"clean Track {tr}: exit {r.returncode} {doc and doc.get('counts')} {r.stderr[-300:]}")
            expect(norm(rep) == norm(rep0) and norm(r.stdout.encode()) == norm(r0.stdout.encode()),
                   f"clean Track {tr}: reproduce-report.json or stdout differs with --track")
            expect(doc and doc.get("report_sha256") == hashlib.sha256(rep).hexdigest(), f"Track {tr}: report_sha256")
        res = json.loads(saved_res)
        fpath = small_float(res) or ("primary", "estimate")
        base = at(res, fpath)[fpath[-1]]

        def set_float(delta):
            def f():
                T.edit_json(res_file, lambda d: at(d, fpath).__setitem__(fpath[-1], base + delta))
            return f
        # 1. within the class tolerance under B; 3. the same change under A and C fails
        track_case(p, ev, "within tolerance", set_float(5e-10), restore, "reproduced_within_tolerance", "float_order",
                   tracks=("B",), want_exit=0)
        track_case(p, ev, "within tolerance, identical required", set_float(5e-10), restore, "failed", "unexplained",
                   tracks=("A", "C"))
        # 2. outside the tolerance under B
        track_case(p, ev, "outside tolerance", set_float(0.25), restore, "failed", "unexplained")
        # 4. a changed category
        track_case(p, ev, "changed category",
                   lambda: T.edit_json(res_file, lambda d: d.update(outcome=str(d.get("outcome")) + "-planted")),
                   restore, "failed", "unexplained", tracks=("A", "B", "C"))
        # 5. a changed manifest input hash
        man = json.loads(saved_man)
        hkey = next((k for k in sorted(man) if k.endswith("_sha256") and k not in VOLATILE_MANIFEST
                     and isinstance(man[k], str)), "planted_input_sha256")
        track_case(p, ev, "changed input hash",
                   lambda: T.edit_json(man_file, lambda d: d.update({hkey: "0" * 64})), restore, "failed",
                   "input_drift", tracks=("B",))
        _, _, doc = track_run(p, ev, "input-note", "B")  # (restored: nothing left)
        expect(entry(doc, "E81").get("label") == "reproduced", "after the input hash case")
        # 6. library_unspecified named in a cause file: not reproduced, never a pass
        where = "E-81/result.json"
        dotted = ".".join(fpath)
        causes = p.tmp / "causes.json"
        causes.write_text(json.dumps({"schema": "mg.evidence.equiv.causes/1", "causes": [
            {"file": where, "path": dotted, "cause": "library_unspecified",
             "note": "std::sort of equal keys in the planted analysis"}]}), encoding="utf-8")
        lib_doc = track_case(p, ev, "library_unspecified", set_float(0.25), restore, "not_reproduced",
                             "library_unspecified", tracks=("A", "B"), causes=causes)
        # refusals: --track outside A/B/C and --causes without --track (2), cause-file rules (5)
        PP.TOOL["name"], PP.TOOL["exe"] = "evidence", ev
        for label, args, want in (("track D", ["--track", "D"], 2), ("causes alone", ["--causes", str(causes)], 2)):
            r = T.run_reproduce(p, "--build-dir", str(p.pl.bin_root), "--out", str(p.tmp / label.replace(" ", "-")), *args)
            expect(r.returncode == want, f"{label}: exit {r.returncode}, want {want}: {r.stderr[-200:]}")
        for label, cause, note, tr in (("toolchain_version under B", "toolchain_version", "x", "B"),
                                       ("library_unspecified without the call", "library_unspecified", "", "B"),
                                       ("float_order in a cause file", "float_order", "x", "B")):
            causes.write_text(json.dumps({"schema": "mg.evidence.equiv.causes/1", "causes": [
                {"file": where, "path": dotted, "cause": cause, "note": note}]}), encoding="utf-8")
            r, _, _ = track_run(p, ev, "bad-" + cause + tr, tr, causes)
            expect(r.returncode == 5 and (dotted in r.stderr or cause == "float_order"), f"{label}: exit {r.returncode} {r.stderr[-200:]}")
        # planted failing verdict: the real library_unspecified document relabelled as a pass must fail the case's check
        bad = json.loads(json.dumps(lib_doc or {}))
        for e in bad.get("entries", []):
            if e["id"] == "E81":
                e["label"] = "reproduced"
        expect(bool(lib_doc) and label_ok(lib_doc, "not_reproduced", "library_unspecified")
               and not label_ok(bad, "not_reproduced", "library_unspecified"), "planted failing verdict not caught")
    return report()


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
