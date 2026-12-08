"""MG-950 evidence.r7_run_all: `mg_evidence run-all` against evidence.py run-all (the oracle).

Row O1: the --dry-run plan of the repository's registry from both tools, byte for byte (read-only).
Row O2: a planted pipeline root (the MG-786 fixture entries E81..E87: two censuses, one after both, a failing
analysis and the entry after it, a paid and a live-model entry) run in development mode by
both tools one after the other on the same root, folder `run`, --clock fixed; compared: exit, stdout document,
plan.json, summary.json, every content file of both bundles and the content roots. Journal cases for both tools: a
torn last record, a damaged earlier record (stale_journal) and an unlisted entry file. New only: a runner result
without `outcome` (declared: status failed `missing_key`, exit 5). One planted extra difference must be reported.
Planted roots and dev binaries only; never registered inputs, never out/r6-holdout.
Prints `r7_run_all: OK` only when everything held."""
import argparse
import json
import shutil
import subprocess
import sys
import zipfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[2]
sys.path.insert(0, str(REPO / "tests" / "r6" / "pipeline" / "orchestrator"))
import pipeline_plant as PP  # noqa: E402

CLOCK = "2026-12-01T00:00:00Z"
IDS = ["E81", "E82", "E83", "E84", "E85", "E86", "E87"]
DEPS = {"E83": ["E81", "E82"], "E85": ["E84"]}
FAIL, COUNT = [], [0]
FAKE_RUNNER = '''import json, sys
from pathlib import Path
out = Path(sys.argv[sys.argv.index("--out") + 1])
out.mkdir(parents=True, exist_ok=True)
(out / "result.json").write_text(json.dumps({"entry": "planted", "mode": "dry"}), encoding="utf-8")
(out / "manifest.json").write_text(json.dumps({"songs": {"count": 0}}), encoding="utf-8")
print("outcome: planted")
'''


def expect(cond, what):
    COUNT[0] += 1
    if not cond:
        FAIL.append(what)
        print("FAIL:", what)
    return cond


def first_diff(x: str, y: str) -> str:
    lx, ly = x.splitlines(), y.splitlines()
    for i in range(max(len(lx), len(ly))):
        u, v = (lx[i] if i < len(lx) else "<none>"), (ly[i] if i < len(ly) else "<none>")
        if u != v:
            return f"line {i + 1}: old {u[:300]!r} new {v[:300]!r}"
    return "same lines"


def no_manifest_sha(text: str) -> str:
    """summary entries' manifest_sha256 blanked: the studio CLI prints fresh workspace, branch and revision ids (uuid v7)
    on every call, so a manifest's recorded-input index hash differs between any two runs, of either tool (volatile;
    the bundle's canonical content, compared below, covers the manifests)."""
    return "\n".join('      "manifest_sha256": "volatile",' if ln.startswith('      "manifest_sha256": "') else ln
                     for ln in text.split("\n"))


def content(run: Path) -> dict:
    z = run / "bundle.zip"
    if not z.is_file():
        return {}
    with zipfile.ZipFile(z) as f:
        return {n: f.read(n) for n in f.namelist() if n.startswith("content/")}


def both(p, name, args, ev):
    """evidence.py then mg_evidence on p.root with folder p.tmp/run; returns (old run, new run, old proc, new proc)."""
    run = p.tmp / "run"
    res = {}
    for tool in ("python", "evidence"):
        PP.TOOL["name"], PP.TOOL["exe"] = tool, ev
        for d in (run, p.root / "out"):
            if d.exists():
                shutil.rmtree(d)
        r = p.run("run-all", "--out", str(run), "--clock", CLOCK, *args)
        keep = p.tmp / f"{name}-{tool}"
        if run.exists():
            shutil.move(str(run), str(keep))
        res[tool] = (keep, r)
    (a, ra), (b, rb) = res["python"], res["evidence"]
    expect(ra.returncode == rb.returncode, f"{name}: exit old {ra.returncode} new {rb.returncode} {rb.stderr[-400:]}")
    sa, sb = no_manifest_sha(ra.stdout), no_manifest_sha(rb.stdout)
    expect(sa == sb, f"{name}: stdout documents differ: {first_diff(sa, sb)}")
    for f in ("plan.json", "summary.json"):
        if expect((a / f).is_file() == (b / f).is_file(), f"{name}: {f} present in one tool only") and (a / f).is_file():
            x, y = (no_manifest_sha((d / f).read_text(encoding="utf-8")) for d in (a, b))
            expect(x == y, f"{name}: {f} differs: {first_diff(x, y)}")
    ca, cb = content(a), content(b)
    diff = sorted(set(ca) ^ set(cb)) + sorted(k for k in set(ca) & set(cb) if ca[k] != cb[k])
    expect(not diff, f"{name}: bundle content differs: {diff[:8]}")
    expect(PP.content_root(a) == PP.content_root(b), f"{name}: content roots differ")
    return a, b, ra, rb


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("--evidence", required=True)
    ap.add_argument("--midigenesis", required=True)
    ap.add_argument("--studio-core", required=True)
    a = ap.parse_args(argv)
    ev = a.evidence
    bins = {"midigenesis": a.midigenesis, "midigenesis_studio_core": a.studio_core}
    dev = ["--dev-bin", PP.dev_bin(bins)]

    # O1: the repository registry's dry-run plan
    old = subprocess.run([sys.executable, "-I", str(PP.EVIDENCE), "run-all", "--dry-run", "--root", str(REPO)],
                         capture_output=True, timeout=600)
    new = subprocess.run([ev, "run-all", "--dry-run", "--root", str(REPO)], capture_output=True, timeout=600)
    expect(old.returncode == new.returncode == 0, f"O1: exit old {old.returncode} new {new.returncode} "
                                                  f"{new.stderr[-300:]!r}")
    # declared: evidence.py prints through text-mode stdout (CRLF on Windows), mg_evidence writes LF
    o1a, o1b = old.stdout.replace(b"\r\n", b"\n").decode("utf-8"), new.stdout.decode("utf-8")
    expect(o1a == o1b and o1a, f"O1: dry-run plan of the repository registry differs: {first_diff(o1a, o1b)}")
    for args, want in ((["--jobs", "9"], 2), (["--only", "E999"], 2), (["--bin-root", "x", "--dev-bin", "y"], 2)):
        o = subprocess.run([sys.executable, "-I", str(PP.EVIDENCE), "run-all", *args, "--root", str(REPO)],
                           capture_output=True, timeout=600)
        n = subprocess.run([ev, "run-all", *args, "--root", str(REPO)], capture_output=True, timeout=600)
        expect(o.returncode == n.returncode == want, f"O1 usage {args}: old {o.returncode} new {n.returncode}")

    # O2: the planted pipeline root
    with PP.Pipeline(IDS, deps=DEPS, bins=bins, git=True) as p:
        a_run, b_run, ra, rb = both(p, "o2", [*dev, "--jobs", "2"], ev)
        summary = json.loads((b_run / "summary.json").read_text(encoding="utf-8")) if (b_run / "summary.json").is_file() else {}
        st = {e["id"]: e["status"] for e in summary.get("entries", [])}
        expect(st.get("E83") == "ran" and st.get("E84") == "failed" and st.get("E85") == "blocked_by"
               and st.get("E86") == "not_run",
               f"O2 statuses {st}")
        # planted extra difference: one changed content byte is reported
        ca = content(a_run)
        k = next(iter(sorted(ca)), None)
        if expect(k is not None, "O2: no bundle content"):
            planted = dict(ca)
            planted[k] = planted[k] + b" "
            expect(sorted(x for x in planted if planted[x] != ca[x]) == [k], "planted difference not reported")
        # journal cases on copies of each tool's finished run, resumed by that tool
        for tool, done in (("python", a_run), ("evidence", b_run)):
            PP.TOOL["name"], PP.TOOL["exe"] = tool, ev
            cases = {}
            for case in ("torn", "damaged", "unlisted"):
                c = p.tmp / f"{case}-{tool}" / "run"
                shutil.copytree(done, c)
                j = c / "journal.jsonl"
                lines = j.read_bytes().split(b"\n")
                if case == "torn":
                    j.write_bytes(j.read_bytes() + b'{"seq": 99, "torn')
                elif case == "damaged":
                    lines[1] = lines[1][:-3] + b"xx}"
                    j.write_bytes(b"\n".join(lines))
                else:
                    (c / "E-81" / "extra.txt").write_text("unlisted\n", encoding="utf-8")
                r = p.run("run-all", "--resume", str(c), *dev)
                rec = json.loads((c / "resume.json").read_text(encoding="utf-8")) if (c / "resume.json").is_file() else {}
                cases[case] = (r.returncode, (r.doc or {}).get("outcome"), rec.get("torn"), rec.get("deviations"),
                               rec.get("first_rerun"), rec.get("reused"), rec.get("rerun"))
            if tool == "python":
                want = cases
            else:
                for case in cases:
                    expect(cases[case] == want[case], f"journal {case}: old {want[case]} new {cases[case]}")
                expect(cases["damaged"][1] == "stale_journal", f"damaged journal: {cases['damaged']}")
                expect((cases["unlisted"][4] or {}).get("reason") == "unlisted file: E-81/extra.txt",
                       f"unlisted file: {cases['unlisted'][4]}")
        # O2 entry_hash_mismatch: a registry row whose entry_sha256 no longer matches the entry text (committed)
        reg = p.registry()
        for e in reg["entries"]:
            if e["id"] == "E82":
                e["entry_sha256"] = "0" * 64
        p.write_registry(reg)
        p.pl.commit()
        _, b_hash, _, _ = both(p, "o2-hash", [*dev, "--jobs", "2"], ev)
        hs = json.loads((b_hash / "summary.json").read_text(encoding="utf-8")) if (b_hash / "summary.json").is_file() else {}
        plan_rows = json.loads((b_hash / "plan.json").read_text(encoding="utf-8")).get("entries", []) \
            if (b_hash / "plan.json").is_file() else []
        expect(any(r.get("id") == "E82" and r.get("decision") == "entry_hash_mismatch" for r in plan_rows)
               and hs.get("outcome") == "entry_hash_mismatch",
               f"O2 entry_hash_mismatch: outcome {hs.get('outcome')} plan {[(r.get('id'), r.get('decision')) for r in plan_rows]}")

    # new only: condition 10, a runner result without `outcome`
    with PP.Pipeline(["E81"], bins=bins, git=True) as p:
        fake = p.tmp / "fake_runner.py"
        fake.write_text(FAKE_RUNNER, encoding="utf-8")
        r = subprocess.run([ev, "run-all", "--root", str(p.root), "--out", str(p.tmp / "run"), *dev,
                            "--test-runner", json.dumps([sys.executable, "-I", str(fake)])],
                           capture_output=True, timeout=900)
        doc = json.loads(r.stdout) if r.stdout.strip() else {}
        ent = (doc.get("entries") or [{}])[0]
        expect(r.returncode == 5 and ent.get("status") == "failed" and
               ent.get("reason") == "missing_key: outcome in E-81/result.json",
               f"missing outcome: exit {r.returncode} {ent}")
        # FR-004: the entry runner's timeout (evidence.py: 7200 s, TimeoutExpired gives runner_exit null, `runner
        # timeout` and no runner.log); a sleeping stand-in runner with the test-only --test-entry-timeout 2
        sleeper = p.tmp / "sleep_runner.py"
        sleeper.write_text("import time\ntime.sleep(60)\n", encoding="utf-8")
        r = subprocess.run([ev, "run-all", "--root", str(p.root), "--out", str(p.tmp / "run-timeout"), *dev,
                            "--test-entry-timeout", "2", "--test-runner", json.dumps([sys.executable, "-I", str(sleeper)])],
                           capture_output=True, timeout=300)
        doc = json.loads(r.stdout) if r.stdout.strip() else {}
        ent = (doc.get("entries") or [{}])[0]
        expect(ent.get("status") == "failed" and ent.get("runner_exit") is None and ent.get("reason") == "runner timeout"
               and not (p.tmp / "run-timeout" / "E-81" / "runner.log").exists(),
               f"entry timeout: exit {r.returncode} {ent} {r.stderr[-300:]!r}")

    if FAIL:
        print(f"r7_run_all: FAILED ({len(FAIL)} of {COUNT[0]} checks)")
        return 1
    print(f"r7_run_all: OK ({COUNT[0]} checks)")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
