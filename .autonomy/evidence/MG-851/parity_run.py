"""MG-851 (R6-275) parity run: each C++ check beside its Python original, on the current tree, on every planted
fixture (written by `mg_repo_check <subcommand> --plant DIR`) and on extra ledger and missing-input cases. Run with
`python -I` while the Python files exist:
    python -I .autonomy/evidence/MG-851/parity_run.py <mg_repo_check.exe> <work dir under the slot>
Writes .autonomy/evidence/MG-851/parity.md and tests/repo_check/parity/r6-275.json. Evidence script only (not a
product check); the Python originals are deleted afterwards. Each planted case runs on its own copy per side. Planted
roots are scrubbed to <root>.
"""
import hashlib
import json
import re
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
EXE = Path(sys.argv[1]).resolve()
WORK = Path(sys.argv[2]).resolve()

# Summary lines (not defects): pass lines and violation counts. Info lines and missing-input lines are compared.
SUMMARY = re.compile(r"^(handoff: OK|handoff: \d+ violation|round5 handoff: OK|round5 handoff: \d+ violation|"
                     r"evaluation protocol: OK|FAIL: \d+ defect)")

CHECKS = [
    ("handoff", ["scripts/handoff_check.py"], ["governance.handoff", "governance.handoff_negative"],
     ["scripts/handoff_check.py"]),
    ("round5-handoff", ["scripts/round5_handoff_check.py"], ["docs.round5_handoff", "docs.round5_handoff_negative"],
     ["scripts/round5_handoff_check.py"]),
    ("evaluation-protocol", ["scripts/evaluation_protocol_check.py"],
     ["governance.evaluation_protocol", "governance.evaluation_protocol_negative"],
     ["scripts/evaluation_protocol_check.py", "tests/scripts/test_evaluation_protocol_check.py"]),
]
# Built-in self-tests / harness of the old side and the new self-test.
SELF_TESTS = [
    ("handoff", ["scripts/handoff_check.py", "--self-test"]),
    ("round5-handoff", ["scripts/round5_handoff_check.py", "--self-test"]),
    ("evaluation-protocol", ["tests/scripts/test_evaluation_protocol_check.py"]),
]


HANDOFF_DRIVER = r"""
import sys
from pathlib import Path
root = Path(sys.argv[1])
sys.path.insert(0, str(root / "scripts"))
import handoff_check as H
try:
    errs, info = H.check(root, ledger=Path(sys.argv[2]))
except H.Missing as e:
    print(f"handoff: missing input {e}")
    sys.exit(2)
for i in info:
    print(i)
for e in errs:
    print(e)
if errs:
    print(f"handoff: {len(errs)} violation(s)")
    sys.exit(1)
print(f"handoff: OK (open work and owner actions complete against the ledger, limitations cite evidence, "
      f"checkpoint current; {len(info)} item(s) passed since)")
"""


def run(cmd):
    r = subprocess.run(cmd, capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=900)
    return r.returncode, r.stdout + r.stderr


def scrub(out, root):
    for form in (str(root).replace("\\", "\\\\"), str(root), Path(root).as_posix()):
        out = out.replace(form, "<root>")
    return out


def defects(out):
    return sorted(l for l in out.splitlines() if l.strip() and not SUMMARY.match(l))


def verdict(rc, out):
    d = defects(out)
    return {"exit": rc, "defects": len(d), "defects_digest": hashlib.sha256("\n".join(d).encode("utf-8")).hexdigest()[:16]}, d


def ledger_variants(work):
    """Synthetic ledgers for the --ledger option (the uses of the ledger-extend suites) and a missing ledger."""
    live = json.loads((ROOT / ".autonomy/ledger.json").read_text(encoding="utf-8"))
    out = {}
    pre = dict(live)
    pre["features"] = [f for f in live["features"] if int(f["id"][3:]) <= 581]
    for k in ("round4", "round5", "round6"):
        pre.pop(k, None)
    out["ledger-round3-only"] = pre
    r4 = dict(live)
    r4["features"] = [f for f in live["features"] if int(f["id"][3:]) <= 611]
    for k in ("round5", "round6"):
        r4.pop(k, None)
    out["ledger-through-round4"] = r4
    r5 = dict(live)
    r5["features"] = [dict(f, state="pending") if 612 <= int(f["id"][3:]) <= 643 else f for f in live["features"]]
    out["ledger-round5-pending"] = r5
    paths = {}
    work.mkdir(parents=True, exist_ok=True)
    for name, d in out.items():
        p = work / f"{name}.json"
        p.write_text(json.dumps(d), encoding="utf-8")
        paths[name] = p
    paths["ledger-missing"] = work / "absent.json"
    return paths


def main():
    shutil.rmtree(WORK, ignore_errors=True)
    WORK.mkdir(parents=True)
    md = ["# MG-851 (R6-275) parity record", "",
          "Old: the Python check (`python -I scripts/<file> --root DIR [args]`). New: `mg_repo_check <subcommand> --root DIR"
          f" [args]`. Executable: `{EXE.name}`. Defect lines (every output line except the pass and violation-count"
          " summary lines; `info:` and missing-input lines are compared too) are compared sorted, with planted roots"
          " scrubbed to `<root>`. Planted fixtures: `mg_repo_check <subcommand> --plant DIR` (the cases of the former"
          " self-tests and of the evaluation protocol harness); each planted case runs on its own copy per side. Extra"
          " cases: synthetic ledgers through `--ledger` (as the ledger-extend suites pass them), a missing ledger and a"
          " tree without the protocol.", ""]
    record = {"batch": "R6-275", "mg": "MG-851",
              "note": "exit codes, defect counts and the first 16 hex digits of the sha256 of the sorted defect lines; full lines in .autonomy/evidence/MG-851/parity.md",
              "checks": []}
    all_equal = True
    ledgers = ledger_variants(WORK / "ledgers")
    total = 0
    for sub, script, tests, replaces in CHECKS:
        plants = WORK / sub / "plants"
        rc, out = run([str(EXE), sub, "--root", str(ROOT), "--plant", str(plants)])
        assert rc == 0, out
        old = [sys.executable, "-I", str(ROOT / script[0])]
        cases = [("current-tree", run(old + ["--root", str(ROOT)]), run([str(EXE), sub, "--root", str(ROOT)]))]
        for d in sorted(p for p in plants.iterdir() if p.is_dir()):
            argf = plants / (d.name + ".args")
            args = [a for a in argf.read_text(encoding="utf-8").splitlines() if a] if argf.exists() else []
            o = WORK / sub / "old" / d.name
            n = WORK / sub / "new" / d.name
            shutil.copytree(d, o)
            shutil.copytree(d, n)
            orc, oout = run(old + ["--root", str(o), *args])
            nrc, nout = run([str(EXE), sub, "--root", str(n), *args])
            cases.append((d.name, (orc, scrub(oout, o)), (nrc, scrub(nout, n))))
        if sub in ("handoff", "round5-handoff"):
            for name, lp in ledgers.items():
                # handoff_check.py has no --ledger option; the ledger-extend suites called check(ROOT, ledger=p):
                # the driver below does that and prints like its main().
                oldl = [sys.executable, "-I", "-c", HANDOFF_DRIVER, str(ROOT), str(lp)] if sub == "handoff" else                     old + ["--root", str(ROOT), "--ledger", str(lp)]
                orc, oout = run(oldl)
                nrc, nout = run([str(EXE), sub, "--root", str(ROOT), "--ledger", str(lp)])
                cases.append((name, (orc, scrub(oout, WORK)), (nrc, scrub(nout, WORK))))
        if sub == "evaluation-protocol":
            empty = WORK / sub / "empty-tree"
            empty.mkdir(parents=True)
            orc, oout = run(old + ["--root", str(empty)])
            nrc, nout = run([str(EXE), sub, "--root", str(empty)])
            cases.append(("missing-protocol", (orc, scrub(oout, empty)), (nrc, scrub(nout, empty))))
        entry = {"check": sub, "tests": tests, "replaces": replaces, "cases": []}
        md.extend([f"## {sub} (replaces {', '.join(replaces)})", "",
                   "| Case | Old exit | New exit | Old defects | New defects | Equal |", "|---|---|---|---|---|---|"])
        detail = []
        for name, (orc, oout), (nrc, nout) in cases:
            ov, od = verdict(orc, oout)
            nv, nd = verdict(nrc, nout)
            eq = ov == nv
            all_equal = all_equal and eq
            total += 1
            entry["cases"].append({"case": name, "old": ov, "new": nv})
            md.append(f"| {name} | {orc} | {nrc} | {len(od)} | {len(nd)} | {'yes' if eq else 'NO'} |")
            if od or nd or not eq:
                detail += [f"### {sub} / {name}", "", "```text", *(od or ["(no defect lines)"]), "```", ""]
                if not eq:
                    detail += ["New:", "", "```text", *(nd or ["(no defect lines)"]), "```", ""]
        md.append("")
        md.extend(detail)
        record["checks"].append(entry)
    md.extend(["## Self-tests", "", "| Check | Old self-test / harness exit | New `--self-test` exit | Equal |",
               "|---|---|---|---|"])
    for sub, cmd in SELF_TESTS:
        orc, oout = run([sys.executable, "-I", str(ROOT / cmd[0]), *cmd[1:]])
        nrc, nout = run([str(EXE), sub, "--root", str(ROOT), "--self-test"])
        all_equal = all_equal and orc == nrc
        total += 1
        last_o = oout.strip().splitlines()[-1] if oout.strip() else ""
        md.append(f"| {sub} | {orc} (`{last_o}`) | {nrc} | {'yes' if orc == nrc else 'NO'} |")
    md.extend(["", f"Overall: {total} comparisons; {'every case agrees' if all_equal else 'DIFFERENCES FOUND'}."])
    text = "\n".join(md) + "\n"
    assert "Users" + "\\" not in text and "/Users/" not in text, "user path in parity record"
    (ROOT / ".autonomy/evidence/MG-851/parity.md").write_text(text, encoding="utf-8", newline="\n")
    (ROOT / "tests/repo_check/parity/r6-275.json").write_text(json.dumps(record, indent=2) + "\n", encoding="utf-8", newline="\n")
    shutil.rmtree(WORK, ignore_errors=True)
    print("parity:", "OK" if all_equal else "DIFFERENCES", total)
    return 0 if all_equal else 1


if __name__ == "__main__":
    sys.exit(main())
