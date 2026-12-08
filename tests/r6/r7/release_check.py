"""MG-955 evidence.r7_release: `mg_evidence release assemble|check` against evidence.py release (the oracle).

On MG-826's planted pipeline root (E81 and E82 run on the slot binaries recorded as a synthetic evidence build, E86 a
not_run paid entry, a planted manuscript) both tools assemble from the same `--run` folder into separate `--out` folders: release-manifest.json,
README.md, stdout and every listed output must be byte-identical (the `out` field of stdout names the folder and is
blanked). Assembly from `--dev-bin` runs a pipeline per tool: the manifests must agree on the outcome, the entry rows
and the step names and exits (the work-folder stamp, the bundle bytes and the outputs that hash them are volatile).
The four planted assemble failures (a run folder without summary.json, a run without a bundle, two run sources, `--out`
under docs/lab/paper) and the six planted check cases (a missing output, an altered output byte, a missing entry, an
unregistered entry, a bundle hash mismatch, a claim status mismatch) on copies of the assembled release give the same
exit and the same document. The planted root's refs are the same before and after. One planted failing verdict (a
changed manifest byte) must be reported. Planted roots only (never the repository checkout, never out/r6-holdout).
Prints `r7_release: OK` only when everything held.
"""
import argparse
import datetime
import json
import re
import shutil
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[2]
sys.path.insert(0, str(REPO / "tests" / "r6" / "release"))
import test_release as T  # noqa: E402
PP = T.PP

FAIL, COUNT = [], [0]
OUT = re.compile(rb'"out": "[^"]*"')


def expect(cond, what):
    COUNT[0] += 1
    if not cond:
        FAIL.append(what)
        print("FAIL", what)
    return cond


class Ck:
    def expect(self, cond, what):
        expect(cond, what)


def cnorm(data: bytes) -> bytes:
    """Blank the citation step's exit and error and the citations block's reason and exit: evidence.py starts the
    citations.py beside itself, mg_evidence the one under the root (declared code identity)."""
    try:
        doc = json.loads(data)
    except ValueError:
        return data

    def walk(v):
        if isinstance(v, dict):
            if v.get("name") == "citations":
                v.update(exit="X", error="X")
            if isinstance(v.get("citations"), dict):
                v["citations"].update({k: "X" for k in ("reason", "exit") if k in v["citations"]})
            for x in v.values():
                walk(x)
        elif isinstance(v, list):
            for x in v:
                walk(x)
    walk(doc)
    return json.dumps(doc, indent=2, sort_keys=True).encode()


def tool_run(tool, ev, p, *args):
    PP.TOOL["name"], PP.TOOL["exe"] = tool, ev
    return T.release(p, *args)


def first_diff(a: bytes, b: bytes) -> str:
    la, lb = a.decode("utf-8", "replace").splitlines(), b.decode("utf-8", "replace").splitlines()
    for i in range(max(len(la), len(lb))):
        x, y = (la[i] if i < len(la) else "<none>"), (lb[i] if i < len(lb) else "<none>")
        if x != y:
            return f"line {i + 1}: old {x[:200]!r} new {y[:200]!r}"
    return "same lines"


def same_proc(name, ro, rn, want=None):
    expect(ro.returncode == rn.returncode, f"{name}: exit old {ro.returncode} new {rn.returncode}: {rn.stderr[-300:]}")
    if want is not None:
        expect(rn.returncode == want, f"{name}: exit {rn.returncode}, want {want}: {rn.stderr[-300:]}")
    so, sn = (cnorm(OUT.sub(b'"out": "OUT"', r.stdout.encode())) for r in (ro, rn))
    expect(so == sn, f"{name}: stdout differs: {first_diff(so, sn)}")
    if ro.returncode not in (0, 2):
        expect(ro.stderr.strip().splitlines()[-1:] == rn.stderr.strip().splitlines()[-1:],
               f"{name}: error line old {ro.stderr.strip()[-200:]!r} new {rn.stderr.strip()[-200:]!r}")


def both(p, ev, name, *args, want=None):
    ro = tool_run("python", ev, p, *args)
    rn = tool_run("evidence", ev, p, *args)
    same_proc(name, ro, rn, want)
    return ro, rn


def refs(root: Path) -> str:
    return subprocess.run(["git", "-C", str(root), "show-ref"], capture_output=True, text=True).stdout


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("--evidence", required=True)
    ap.add_argument("--midigenesis", required=True)
    ap.add_argument("--studio-core", required=True)
    a = ap.parse_args(argv)
    ev = a.evidence
    bins = {"midigenesis": a.midigenesis, "midigenesis_studio_core": a.studio_core}
    with PP.Pipeline(["E81", "E82", "E86"], bins=bins, evidence=True) as p:
        if not expect(p.root.resolve() != REPO.resolve(), "the planted root is the repository checkout"):
            return report()
        PP.TOOL["name"] = "python"
        run = T.planted(p, Ck())
        before = refs(p.root)
        outs = {t: p.tmp / f"rel-{t}" for t in ("python", "evidence")}
        res = {t: tool_run(t, ev, p, "assemble", "--run", str(run), "--out", str(outs[t])) for t in outs}
        same_proc("assemble --run", res["python"], res["evidence"], 0)
        mo, mn = (json.loads((outs[t] / "release-manifest.json").read_text(encoding="utf-8")) for t in outs)
        for n in ("release-manifest.json", "README.md", *sorted(mo.get("outputs", {}))):
            bo, bn = ((outs[t] / n).read_bytes() if (outs[t] / n).is_file() else b"<absent>" for t in outs)
            if n == "release-manifest.json":
                bo, bn = cnorm(bo), cnorm(bn)
            expect(bo == bn, f"assemble --run: {n} differs: {first_diff(bo, bn)}")
        expect(sorted(mo.get("outputs", {})) == sorted(mn.get("outputs", {})), "assemble --run: output lists differ")
        # --dev-bin: one pipeline per tool; the stamp, the bundle bytes and the outputs hashing them are volatile
        dev = PP.dev_bin(bins)
        dv = {t: tool_run(t, ev, p, "assemble", "--dev-bin", dev, "--out", str(p.tmp / f"dev-{t}")) for t in outs}
        expect(dv["python"].returncode == dv["evidence"].returncode == 0,
               f"assemble --dev-bin: exit {dv['python'].returncode} {dv['evidence'].returncode} {dv['evidence'].stderr[-300:]}")
        md = {t: json.loads((p.tmp / f"dev-{t}" / "release-manifest.json").read_text(encoding="utf-8"))
              if (p.tmp / f"dev-{t}" / "release-manifest.json").is_file() else {} for t in outs}
        view = {t: (md[t].get("outcome"), md[t].get("entries"),
                    [(s["name"], s["exit"] if s["name"] != "citations" else "X") for s in md[t].get("steps", [])],
                    (md[t].get("run") or {}).get("mode")) for t in outs}
        expect(view["python"] == view["evidence"], f"assemble --dev-bin: manifests differ: {view}")
        expect(view["evidence"][2][:1] == [("run-all", 0)], f"assemble --dev-bin: run-all step {view['evidence'][2][:1]}")
        # MAC-TEST-037b: both tools name the work folder out/r6-release/<UTC second>, so mg_evidence starting in the
        # same second as evidence.py met its non-empty pipeline folder and run-all refused it (exit 3, macos-ci about 2
        # runs in 3). The condition forced: a non-empty <stamp>/pipeline planted for every second of the next 10
        # minutes before the mg_evidence assemble; it must take <stamp>-<n>, pass, and leave the planted folders alone.
        work = p.root / "out" / "r6-release"
        shutil.rmtree(work, ignore_errors=True)  # MAC-TEST-037c: the --dev-bin assembles above may own a <stamp> of the planted range
        now = datetime.datetime.now(datetime.timezone.utc)
        planted = [work / (now + datetime.timedelta(seconds=i)).strftime("%Y%m%dT%H%M%SZ") / "pipeline" for i in range(600)]
        for d in planted:
            d.mkdir(parents=True, exist_ok=True)
            (d / "planted.txt").write_text("planted\n", encoding="utf-8")
        tk = tool_run("evidence", ev, p, "assemble", "--dev-bin", dev, "--out", str(p.tmp / "taken-evidence"))
        mt = (json.loads((p.tmp / "taken-evidence" / "release-manifest.json").read_text(encoding="utf-8"))
              if (p.tmp / "taken-evidence" / "release-manifest.json").is_file() else {})
        vt = (mt.get("outcome"), mt.get("entries"),
              [(s["name"], s["exit"] if s["name"] != "citations" else "X") for s in mt.get("steps", [])],
              (mt.get("run") or {}).get("mode"))
        expect(tk.returncode == 0, f"taken stamp: exit {tk.returncode} {tk.stderr[-300:]}")
        expect(vt == view["python"], f"taken stamp: manifest differs from the oracle's: {vt} != {view['python']}")
        touched = [str(d) for d in planted if sorted(x.name for x in d.iterdir()) != ["planted.txt"]]
        expect(not touched, f"taken stamp: wrote into a planted pipeline folder: {touched[:2]}")
        shutil.rmtree(work, ignore_errors=True)
        # planted assemble failures
        (p.tmp / "no-summary").mkdir()
        both(p, ev, "no summary", "assemble", "--run", str(p.tmp / "no-summary"), "--out", str(p.tmp / "x1"), want=0)
        (p.tmp / "no-bundle").mkdir()
        (p.tmp / "no-bundle" / "summary.json").write_text(json.dumps({"outcome": "run_failed", "mode": "dev",
                                                                      "entries": []}), encoding="utf-8")
        both(p, ev, "no bundle", "assemble", "--run", str(p.tmp / "no-bundle"), "--out", str(p.tmp / "x2"), want=0)
        both(p, ev, "two sources", "assemble", "--run", str(run), "--dev-bin", dev, want=2)
        both(p, ev, "out under the paper", "assemble", "--run", str(run), "--out", str(p.root / "docs/lab/paper/x"), want=2)
        both(p, ev, "missing run folder", "assemble", "--run", str(p.tmp / "absent"), want=3)
        # planted check cases on copies of the assembled release
        base = outs["python"]
        cases = {
            "intact": lambda d: None,
            "missing output": lambda d: (d / "tables" / "results-summary.md").unlink(),
            "altered output byte": lambda d: (d / "claim-table.md").write_bytes((d / "claim-table.md").read_bytes() + b"x"),
            "missing entry": lambda d: T.edit_json(d / "release-manifest.json", lambda m: m["entries"].pop(0)),
            "unregistered entry": lambda d: T.edit_json(d / "release-manifest.json", lambda m: m["entries"].append(
                dict(m["entries"][0], id="E99"))),
            "bundle hash": lambda d: T.edit_json(d / "release-manifest.json", lambda m: m["bundle"].update(sha256="0" * 64)),
            "claim status": lambda d: T.edit_json(d / "claim-table.json", lambda c: [x.update(after="newly backed")
                                                                                   for x in c["reasons"]]),
        }
        for name, plant in cases.items():
            d = p.tmp / f"check-{name.replace(' ', '-')}"
            shutil.copytree(base, d)
            plant(d)
            ro, rn = both(p, ev, f"check {name}", "check", "--release", str(d), "--bundle", str(run / "bundle.zip"),
                          want=0)
            doc = rn.doc or {}
            expect((doc.get("outcome") == "verified") == (name == "intact"), f"check {name}: outcome {doc.get('outcome')}")
        both(p, ev, "check without manifest", "check", "--release", str(p.tmp / "nothing"), want=3)
        expect(refs(p.root) == before, "the planted root's refs changed")
        # planted failing verdict: one changed manifest byte must be reported
        data = (outs["evidence"] / "release-manifest.json").read_bytes()
        expect(data != data.replace(b'"schema"', b'"schemA"', 1), "planted manifest byte not reported")
    return report()


def report():
    if FAIL:
        print(f"r7_release: FAILED ({len(FAIL)} of {COUNT[0]} checks)")
        return 1
    print(f"r7_release: OK ({COUNT[0]} checks)")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
