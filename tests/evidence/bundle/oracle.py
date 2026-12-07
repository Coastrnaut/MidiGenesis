"""MG-910 oracle: `mg_evidence bundle write|verify|compare` and `lineage write|query|check` against evidence.py.

    python -I oracle.py EXE WORK
Plants the lineage test run folder (tests/r6/paper/lineage/fixtures, entries E-81 and E-82) plus volatile, recorded,
binary and non-ASCII files in two roots, then for each step runs evidence.py in process on one root and mg_evidence on
the other and compares exit code, stdout, stderr and every written file. Read-only steps (verify, compare, lineage)
read the same bundle on both sides. The host and Python version in environment.json follow mg_evidence (decision D2).
Prints FAIL lines, then a count.
"""
import contextlib
import io
import os
import platform
import shutil
import subprocess
import sys
import zipfile
from pathlib import Path

REPO = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(REPO / "scripts" / "experiments"))
import evidence as EV  # noqa: E402

FIX = REPO / "tests" / "r6" / "paper" / "lineage" / "fixtures"
EXE, WORK = sys.argv[1], Path(sys.argv[2])
PY, CPP = WORK / "py", WORK / "cpp"
platform.node = lambda: os.environ.get("COMPUTERNAME") or os.environ.get("HOSTNAME") or ""
platform.python_version = lambda: None
fails, steps = [], 0


def files(base):
    return {p.relative_to(base).as_posix(): p.read_bytes() for p in sorted(base.rglob("*")) if p.is_file()} \
        if base.is_dir() else {}


def step(name, py_argv, cpp_argv, outs=None, expect=None, err_prefix=False):
    """outs: (python folder, mg_evidence folder) whose files must match after the step."""
    global steps
    steps += 1
    out, err = io.StringIO(), io.StringIO()
    with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
        try:
            prc = EV.main([str(a) for a in py_argv])
        except Exception as e:  # evidence.py lets zipfile's bad-CRC error escape (exit 1)
            prc = 1
            print(f"error: {e}", file=sys.stderr)
    r = subprocess.run([EXE, *map(str, cpp_argv)], capture_output=True, timeout=300)
    cout, cerr, perr = r.stdout.decode("utf-8"), r.stderr.decode("utf-8").replace("\r\n", "\n"), err.getvalue()
    same_err = cerr.split(":")[:2] == perr.split(":")[:2] if err_prefix else cerr == perr
    if (prc, out.getvalue()) != (r.returncode, cout) or not same_err:
        fails.append(f"{name}: exit {r.returncode} vs {prc}\n--- python\n{out.getvalue()}{perr}--- mg_evidence\n{cout}{cerr}")
    elif outs and files(outs[0]) != files(outs[1]):
        a, b = files(outs[0]), files(outs[1])
        fails.append(f"{name}: files differ: {sorted(k for k in set(a) | set(b) if a.get(k) != b.get(k))}")
    elif expect and expect not in out.getvalue() + perr:
        fails.append(f"{name}: '{expect}' not in {out.getvalue()}{perr}")


def plant(root, name="run", change=None):
    run = root / name
    shutil.copytree(FIX / "run", run)
    (run / "E-81" / "recorded").mkdir()
    (run / "E-81" / "recorded" / "input.json").write_text('{"b": 1, "a": "2026-12-07T10:00:00Z"}\r\n')
    (run / "E-81" / "notes.txt").write_text("at 2026-12-07T10:00Z in C:\\work\\x and /tmp/y\r\nend\n")
    (run / "E-81" / "events.jsonl").write_text('{"pid": 7, "v": 0.1234567890123456}\n\n{"z": "ü"}\n', encoding="utf-8")
    (run / "E-82" / "song.mid").write_bytes(b"MThd\x00\x00\x00\x06\r\n\x00")
    (run / "E-82" / "über.json").write_text('{"x": [1, 2.5, "\u00e9"], "host": "h"}', encoding="utf-8")
    (run / "E-82" / "skip.tmp").write_text("x")
    if change:
        change(run)
    return run


def both(argv, name, **kw):
    """The same write step on each root's own copy (argv uses {root})."""
    step(name, [str(a).format(root=PY) for a in argv[0]], [str(a).format(root=CPP) for a in argv[1]], **kw)


shutil.rmtree(WORK, ignore_errors=True)
for root in (PY, CPP):
    root.mkdir(parents=True)
    plant(root)
    plant(root, "run2", lambda r: ((r / "E-82" / "result.json").write_text('{"primary": 9}\n'),
                                   (r / "run.log").write_text("other log\n")))
    (root / "empty").mkdir()
    (root / "alt").mkdir()

# bundle write: zip and manifest bytes
for run in ("run", "run2"):
    both((["bundle", "{root}/" + run], ["bundle", "write", "{root}/" + run]), f"bundle {run}",
         outs=(PY / run, CPP / run), expect='"outcome": "bundled"')
both((["bundle", "{root}/run", "--out", "{root}/alt/b.zip"], ["bundle", "write", "{root}/run", "--out", "{root}/alt/b.zip"]),
     "bundle --out", outs=(PY / "alt", CPP / "alt"))
both((["bundle", "{root}/missing"], ["bundle", "write", "{root}/missing"]), "bundle missing folder")
both((["bundle", "{root}/empty"], ["bundle", "write", "{root}/empty"]), "bundle empty folder")
if (PY / "run" / "bundle.zip").read_bytes() != (CPP / "run" / "bundle.zip").read_bytes():
    fails.append("bundle.zip bytes differ")

# verify: clean, damaged, unlisted, not a zip, missing
Z, Z2 = PY / "run" / "bundle.zip", PY / "run2" / "bundle.zip"
step("verify", ["verify", Z], ["bundle", "verify", Z], expect='"verified"')
raw = Z.read_bytes()
bad = WORK / "bad"
bad.mkdir()
i = raw.index(b'"primary"')
(bad / "flip.zip").write_bytes(raw[:i] + b'"pr1mary"' + raw[i + 9:])
step("verify flipped byte", ["verify", bad / "flip.zip"], ["bundle", "verify", bad / "flip.zip"], err_prefix=True)
with zipfile.ZipFile(Z) as src, zipfile.ZipFile(bad / "edit.zip", "w") as dst:
    for n in src.namelist():
        data = src.read(n)
        dst.writestr(n, data.replace(b"E-81", b"E-8X") if n == "content/E-81/manifest.json" else data)
    dst.writestr("content/extra.txt", "unlisted")
step("verify edited entry", ["verify", bad / "edit.zip"], ["bundle", "verify", bad / "edit.zip"], expect="bundle_mismatch")
(bad / "junk.zip").write_bytes(b"not a zip")
step("verify not a zip", ["verify", bad / "junk.zip"], ["bundle", "verify", bad / "junk.zip"], err_prefix=True)
step("verify missing", ["verify", bad / "none.zip"], ["bundle", "verify", bad / "none.zip"], err_prefix=True)

# compare: identical, content differs, invalid, missing, usage
for label, ref, cand, expect in (("identical", Z, PY / "alt" / "b.zip", '"identical"'), ("differs", Z, Z2, "content_differs"),
                                 ("invalid", Z, bad / "flip.zip", None)):
    step(f"compare {label}", ["cleanroom", "--reference", ref, "--candidate", cand, "--report-dir", PY / f"rep-{label}"],
         ["bundle", "compare", "--reference", ref, "--candidate", cand, "--report-dir", CPP / f"rep-{label}"],
         outs=(PY / f"rep-{label}", CPP / f"rep-{label}"), expect=expect, err_prefix=label == "invalid")
step("compare missing", ["cleanroom", "--reference", Z, "--candidate", bad / "none.zip"],
     ["bundle", "compare", "--reference", Z, "--candidate", bad / "none.zip"])
step("compare usage", ["cleanroom", "--reference", Z], ["bundle", "compare", "--reference", Z])

# lineage write, query, check
T = FIX / "tables.json"
step("lineage write", ["lineage", "write", Z, "--tables", T, "--out", PY / "lin"],
     ["lineage", "write", Z, "--tables", T, "--out", CPP / "lin"], outs=(PY / "lin", CPP / "lin"), expect='"written"')
for rid in ("T2", "E-82/primary", "T9"):
    step(f"lineage query {rid}", ["lineage", "query", rid, "--lineage", PY / "lin"],
         ["lineage", "query", rid, "--lineage", CPP / "lin"])
step("lineage check", ["lineage", "check", Z, "--lineage", PY / "lin"], ["lineage", "check", Z, "--lineage", CPP / "lin"],
     expect='"lineage_ok"')
step("lineage check other bundle", ["lineage", "check", Z2, "--lineage", PY / "lin"],
     ["lineage", "check", Z2, "--lineage", CPP / "lin"], expect='"lineage_broken"')
for root in (PY, CPP):
    p = root / "lin" / "T1.prov.json"
    p.write_text(p.read_text(encoding="utf-8").replace('"r6:sha256": "', '"r6:sha256": "0', 1), encoding="utf-8")
step("lineage check edited record", ["lineage", "check", Z, "--lineage", PY / "lin"],
     ["lineage", "check", Z, "--lineage", CPP / "lin"], expect="hash: r6:manifest/E-81")
step("lineage write no tables", ["lineage", "write", Z], ["lineage", "write", Z])
for label, text in (("schema", '{"schema": "x"}'), ("result", '{"schema": "midigenesis.r6.table_list.v1", '
                    '"tables": [{"id": "T1", "results": ["E-99/result.json"]}]}'),
                    ("field", '{"schema": "midigenesis.r6.table_list.v1", "numbers": [{"id": "n", '
                     '"result": "E-82/result.json", "field": "nope"}]}'), ("json", "{")):
    (bad / f"{label}.json").write_text(text)
    step(f"lineage refuses {label}", ["lineage", "write", Z, "--tables", bad / f"{label}.json", "--out", PY / "x"],
         ["lineage", "write", Z, "--tables", bad / f"{label}.json", "--out", CPP / "x"], err_prefix=label == "json")

for f in fails:
    print("FAIL", f)
print(f"r7_bundle steps {steps}, failures {len(fails)}")
sys.exit(1 if fails else 0)
