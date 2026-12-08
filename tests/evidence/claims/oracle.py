"""MG-911 oracle: `mg_evidence claims holm|table` and `tables render|drift` against evidence.py.

    python -I oracle.py EXE WORK
Plants the claim-table rules scenario and the tables scenario of tests/r6/paper (claims_common.py, test_tables.py:
synthetic experiments file, results, inventory, frozen rules, table specs) once per side, runs evidence.py in process
on one copy and mg_evidence on the other and compares exit code, stdout, stderr and every written file. The drift
manuscript holds the rendered fragments and numbers; each drift step edits it the same way for both sides.
Prints FAIL lines, then a count.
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
sys.path.insert(0, str(REPO / "tests" / "r6" / "paper" / "claims"))
sys.path.insert(0, str(REPO / "tests" / "r6" / "paper" / "tables"))
import claims_common as C  # noqa: E402
sys.path.insert(0, str(REPO / "tests" / "r6" / "runner"))
import oracle_evidence  # noqa: E402  (MG-964: the pre-MG-964 evidence.py; the repository's forwards to mg_evidence)
EV = oracle_evidence.load()
import test_tables as T  # noqa: E402

EXE, WORK = sys.argv[1], Path(sys.argv[2])
fails, steps = [], 0
PY_MAIN = {"claims": EV.claims_main, "tables": EV.tables_main, "drift-check": EV.drift_main}
CPP_WORDS = {"claims": ["claims"], "tables": ["tables", "render"], "drift-check": ["tables", "drift"]}


def files(base):
    return {p.relative_to(base).as_posix(): p.read_bytes() for p in sorted(base.rglob("*")) if p.is_file()} \
        if base.is_dir() else {}


def step(name, verb, args, side_args=None, outs=(), expect=None, err_prefix=False):
    """args: the arguments of both sides with {side} for 'py' or 'cpp'; outs: folders (with {side}) to compare."""
    global steps
    steps += 1
    arg = lambda side: [str(a).format(side=side) for a in args]  # noqa: E731
    out, err = io.StringIO(), io.StringIO()
    with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
        prc = PY_MAIN[verb](arg("py"))
    r = subprocess.run([EXE, *CPP_WORDS[verb], *arg("cpp")], capture_output=True, timeout=300)
    cout, cerr, perr = r.stdout.decode("utf-8"), r.stderr.decode("utf-8").replace("\r\n", "\n"), err.getvalue()
    same_err = cerr.split(":")[:2] == perr.split(":")[:2] if err_prefix else cerr == perr
    if (prc, out.getvalue()) != (r.returncode, cout) or not same_err:
        fails.append(f"{name}: exit {r.returncode} vs {prc}\n--- python\n{out.getvalue()}{perr}--- mg_evidence\n{cout}{cerr}")
        return
    for o in outs:
        a, b = files(Path(o.format(side="py"))), files(Path(o.format(side="cpp")))
        if a != b:
            fails.append(f"{name}: files differ under {o}: {sorted(k for k in set(a) | set(b) if a.get(k) != b.get(k))}")
    if expect and expect not in out.getvalue() + perr:
        fails.append(f"{name}: '{expect}' not in {out.getvalue()}{perr}")


shutil.rmtree(WORK, ignore_errors=True)
W = WORK.as_posix()
for side in ("py", "cpp"):
    C.rules_scenario(C.fresh(WORK, f"rules-{side}"))
    T.plant(WORK, f"tab-{side}")
    T.plant(WORK, f"unk-{side}", lambda sid, d: d["columns"].append({"heading": "X", "field": "colour"}))
    stale = T.plant(WORK, f"stale-{side}")
    res = stale / C.RESULTS / "E-02" / "result.json"
    doc = json.loads(res.read_text(encoding="utf-8"))
    doc["primary"]["p_raw"] = 0.3
    res.write_text(json.dumps(doc), encoding="utf-8")
    with (WORK / f"rules-{side}" / C.freeze.EXPERIMENTS).open("a", encoding="utf-8", newline="\n") as f:  # unrun member
        f.write(f"\n## E11\n\n**Planted entry 11**\n\n- **Evidence weight**: contrast\n- **Claim family (Holm)**: C02-R1\n"
                f"- **Claim reasons it may move**: C02-R1\n- **Support predicate**: {C.RULE}\n")
    cols = [{"heading": f"{f} {k}", "field": f, "places": k} for k in range(7) for f in EV.NUMERIC_FIELDS]
    (WORK / f"tab-{side}" / T.SPECS / "places.json").write_text(json.dumps(  # every field, places 0..6, half ties
        {"schema": EV.TABLE_SPEC_SCHEMA, "id": "places", "title": "Places", "entries": "all", "numbers": [],
         "columns": [{"heading": f, "field": f} for f in EV.TABLE_FIELDS if f not in EV.NUMERIC_FIELDS] + cols}),
        encoding="utf-8")


def variant(base, label, change):
    """Copies of the clean <base>-py/-cpp roots changed by change(root); the argument template of the copy."""
    for side in ("py", "cpp"):
        d = WORK / f"v-{label}-{side}"
        shutil.copytree(WORK / f"{base}-{side}", d)
        change(d)
    return W + f"/v-{label}" + "-{side}"


def spec_edit(name, edit):
    def change(root):
        p = root / T.SPECS / f"{name}.json"
        d = json.loads(p.read_text(encoding="utf-8"))
        edit(d)
        p.write_text(json.dumps(d), encoding="utf-8")
    return change


def manifest_mismatch(root):
    (root / C.RESULTS / "E-01" / "manifest.json").write_text(json.dumps({"outcome": "null"}), encoding="utf-8")



def inputs():
    """Every planted input file (the evidence-release folder is the default output), hashed: nothing may change."""
    roots = [WORK / f"{k}-{side}" for k in ("rules", "tab") for side in ("py", "cpp")]
    return {p.as_posix(): p.read_bytes() for r in roots for p in sorted(r.rglob("*"))
            if p.is_file() and EV.EVIDENCE_RELEASE not in p.as_posix() and "rules.md" not in p.name}


before = inputs()
# claims holm / table on the rules scenario
R = W + "/rules-{side}"
step("table before holm", "claims", ["table", "--root", R, "--out", W + "/ct-{side}"], expect="run claims holm first")
step("holm", "claims", ["holm", "--root", R, "--out", W + "/ct-{side}"], outs=[W + "/ct-{side}"], expect="family_table_written")
step("table", "claims", ["table", "--root", R, "--out", W + "/ct-{side}"], outs=[W + "/ct-{side}"], expect="claim_table_written")
step("holm default out", "claims", ["holm", "--root", R], outs=[R + "/" + EV.EVIDENCE_RELEASE])
step("table default out", "claims", ["table", "--root", R], outs=[R + "/" + EV.EVIDENCE_RELEASE])


def other_rules(root):
    p = root / C.RULES
    p.write_text(p.read_text(encoding="utf-8") + "\nother rules\n", encoding="utf-8")
    C.freeze_rules(root)


for label, change in (("experiments missing", lambda r: (r / C.freeze.EXPERIMENTS).unlink()),
                      ("rules missing", lambda r: (r / C.RULES).unlink()),
                      ("frozen missing", lambda r: (r / "scripts/experiments/frozen.json").unlink()),
                      ("registry problem", manifest_mismatch)):
    V = variant("rules", label.replace(" ", "-"), change)
    step(f"holm {label}", "claims", ["holm", "--root", V, "--out", V + "/o"], outs=[V + "/o"])
step("table under other rules", "claims", ["table", "--root", variant("rules", "other", other_rules), "--out",
                                           W + "/ct-{side}"], outs=[W + "/ct-{side}"])
for side in ("py", "cpp"):  # a changed rules file no longer matches frozen.json
    p = WORK / f"rules-{side}" / C.RULES
    p.write_text(p.read_text(encoding="utf-8") + "\nedited\n", encoding="utf-8")
step("holm rules edited", "claims", ["holm", "--root", R, "--out", W + "/ct2-{side}"], outs=[W + "/ct2-{side}"])
step("table rules edited", "claims", ["table", "--root", R, "--out", W + "/ct2-{side}"], outs=[W + "/ct2-{side}"])

# tables render on the tables scenario
TR = W + "/tab-{side}"
FT = W + "/ft-{side}"
step("holm tables root", "claims", ["holm", "--root", TR, "--out", FT], outs=[FT])
step("render", "tables", ["--root", TR, "--out", W + "/out-{side}", "--family-table", FT + "/family-table.json"],
     outs=[W + "/out-{side}"], expect="tables_written")
step("render under paper", "tables", ["--root", TR, "--out", TR + "/docs/lab/paper/tables", "--family-table",
                                      FT + "/family-table.json"])
step("render no family table", "tables", ["--root", TR, "--out", W + "/x-{side}", "--family-table", FT + "/none.json"])
step("render default family table", "tables", ["--root", TR, "--out", W + "/x-{side}"])
step("render unknown field", "tables", ["--root", W + "/unk-{side}", "--out", W + "/x-{side}", "--family-table",
                                        FT + "/family-table.json"], outs=[W + "/x-{side}"], err_prefix=True)  # dict repr order
step("render stale family table", "tables", ["--root", W + "/stale-{side}", "--out", W + "/x-{side}", "--family-table",
                                             FT + "/family-table.json"], outs=[W + "/x-{side}"])


def mock_result(root):
    d = root / C.RESULTS / "E-99"
    d.mkdir()
    (d / "result.json").write_text(json.dumps({"entry": "E99", "outcome": "support", "mock": True}), encoding="utf-8")
    (d / "manifest.json").write_text(json.dumps({"outcome": "support"}), encoding="utf-8")


for label, change in (("unknown entry", spec_edit("topic", lambda d: d.update(entries=["E99"]))),
                      ("spec schema", spec_edit("topic", lambda d: d.update(schema="midigenesis.r6.table_spec.v0"))),
                      ("no places", spec_edit("topic", lambda d: d["columns"][2].pop("places"))),
                      ("id not file name", spec_edit("topic", lambda d: d.update(id="other"))),
                      ("number not a column", spec_edit("topic", lambda d: d.update(numbers=["mde"]))),
                      ("no spec folder", lambda r: shutil.rmtree(r / T.SPECS)),
                      ("empty spec folder", lambda r: [p.unlink() for p in (r / T.SPECS).glob("*.json")]),
                      ("registry problem", manifest_mismatch), ("mock result", mock_result)):
    V = variant("tab", "t-" + label.replace(" ", "-"), change)
    step(f"render {label}", "tables", ["--root", V, "--out", V + "/o", "--family-table", FT + "/family-table.json"],
         outs=[V + "/o"])

# drift: a manuscript holding the rendered fragments and one sentence per number
frags, nums = EV.drift_fragments(WORK / "out-py")
lines = ["# Paper", "", "## 5. Results", "", "<!-- r6:results-section -->", "Synthetic rows only.", ""]
for tid in sorted(frags):
    lines += frags[tid] + [""]
lines += [f"The value of {n.split('/')[1]} is <!-- r6:num {n} -->{v} here." for n, v in sorted(nums.items())]
lines += ["<!-- /r6:results-section -->", "", "## 6. Discussion", "", "About 12 songs."]
clean = "\n".join(lines) + "\n"
MS = WORK / "manuscript.md"
edits = [("clean", clean, '"clean"'), ("crlf", clean.replace("\n", "\r\n"), None),
         ("digit", clean.replace("| 0.123 |", "| 0.124 |", 1), '"drift"'),
         ("row dropped", "\n".join(ln for ln in clean.split("\n") if not ln.startswith("| E03 |")), '"drift"'),
         ("number", clean.replace("-->0.123 here", "-->0.321 here", 1), None),
         ("unmarked", clean.replace("Synthetic rows only.", "Synthetic rows only, 0.75 of them."), None),
         ("fragment gone", clean.split("<!-- r6:table")[0] + "<!-- /r6:results-section -->\n", '"clean"')]
for label, text, expect in edits:
    MS.write_bytes(text.encode("utf-8"))
    step(f"drift {label}", "drift-check", ["--manuscript", MS, "--tables", W + "/out-{side}"], expect=expect)
step("drift no manuscript", "drift-check", ["--manuscript", W + "/none.md", "--tables", W + "/out-{side}"])
step("drift no tables", "drift-check", ["--manuscript", MS, "--tables", W + "/{side}/none"])

if inputs() != before:
    fails.append("a read-only input changed")
for f in fails:
    print("FAIL", f)
print(f"r7_claims steps {steps}, failures {len(fails)}")
sys.exit(1 if fails else 0)
