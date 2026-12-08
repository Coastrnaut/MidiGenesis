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
"""
import argparse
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

FAIL, COUNT = [], [0]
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
    expect(ro.returncode == rn.returncode, f"{name}: exit old {ro.returncode} new {rn.returncode}: {rn.stderr[-300:]}")
    if want is not None:
        expect(rn.returncode == want, f"{name}: exit {rn.returncode}, want {want}: {rn.stderr[-300:]}")
    expect(norm(do) == norm(dn), f"{name}: reports differ: {first_diff(norm(do), norm(dn))}")
    tl = {t: sorted(f"{x.get('where')} {x.get('path')}" for x in (json.loads(d or b"{}").get("timing") or []))
          for t, d in (("python", do), ("evidence", dn))}
    if tl["python"] != tl["evidence"]:  # informational: the wall-clock part norm() leaves out
        print(f"{name}: timing lists differ (load-dependent, not compared): python {tl['python']} evidence {tl['evidence']}")
    expect(norm(ro.stdout.encode("utf-8")) == norm(rn.stdout.encode("utf-8")), f"{name}: stdout differs")
    if ro.returncode not in (0, 2, 5):
        expect(ro.stderr.strip().splitlines()[-1:] == rn.stderr.strip().splitlines()[-1:],
               f"{name}: error line old {ro.stderr.strip()[-200:]!r} new {rn.stderr.strip()[-200:]!r}")
    return res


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
    a = ap.parse_args(argv)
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
        print(f"r7_reproduce: FAILED ({len(FAIL)} of {COUNT[0]} checks)")
        return 1
    print(f"r7_reproduce: OK ({COUNT[0]} checks)")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
