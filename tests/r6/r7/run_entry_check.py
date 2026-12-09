"""MG-951/952 evidence.r7_run_entry: `mg_evidence run --entry` against run_experiment.py of the oracle export on planted roots.

Each case runs both runners one after the other on the SAME planted root with a fixed --clock (the out/ folder of the
first run is moved aside first), so run ids, song folders and paths match. Compared: exit code, outcome line and
every byte under out/ (run folder, recorded/, songs/ and index.csv), plus `mg_evidence equiv compare` on the run
folders. Cases: every Context route (stand-in analysis), the planted fixture entries (null, not_estimable,
fallback, holm p, missing MDE), seven preflight faults, three result faults, an analysis exception, the three prereg
cases and not_frozen. New-only cases: analysis_step_failed, the condition 10 missing `ok` (declared: exit 5) and the
call-log step against call_log_difference. Planted failing verdicts must fail. Dev fixtures and synthetic data only;
never out/r6-holdout, never registered inputs. Prints `r7_run_entry: OK` only when everything held."""
import argparse
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[2]
sys.path.insert(0, str(REPO / "tests" / "r6" / "runner"))
import plant as P  # noqa: E402

RUNNER = REPO / "scripts" / "experiments" / "run_experiment.py"
# the old side: run_experiment.py of the oracle export (MG-963 T015, evidence.r7_oracle_runner); the repository's
# runner forwards to mg_evidence and only hosts the new side's analysis step
ORACLE = Path(os.environ["MG_R7_ORACLE_RUNNER"]) / "scripts" / "experiments" / "run_experiment.py"
CLOCK = "2026-12-01T00:00:00Z"
FAIL = []
COUNT = [0]


def expect(cond, what):
    COUNT[0] += 1
    if not cond:
        FAIL.append(what)
        print("FAIL:", what)
    return cond


def volatile_setup(data: bytes) -> bytes:
    """attempts.jsonl with the setup lines' envelope_sha256 blanked: `midigenesis_ws import` prints fresh workspace and
    revision ids (uuid v7) on every call, and the MCP song.read answer names them, in both runners alike (declared
    volatile, not a runner difference; the MCP error answer of the same batch keeps its hash compared)."""
    out = []
    for ln in data.decode("utf-8").splitlines(keepends=True):
        if '"kind": "setup"' in ln or ('"kind": "mcp"' in ln and '"tool": "song.read"' in ln):
            rec = json.loads(ln)
            rec["envelope_sha256" if rec["kind"] == "setup" else "answer_sha256"] = "volatile"
            ln = json.dumps(rec, sort_keys=True) + "\n"
        out.append(ln)
    return "".join(out).encode("utf-8")


def new_only_manifest(data: bytes) -> bytes:
    """manifest.json without the run_environment block only the new runner writes (MG-769 amendment 001: the
    interpreter, git and environment record, a top-level key of the indented manifest); the oracle has none."""
    keep, inside = [], False
    for ln in data.split(b"\n"):
        if ln.startswith(b'  "run_environment": {'):
            inside = True
        elif inside and ln.startswith(b"  }"):
            inside = False
        elif not inside:
            keep.append(ln)
    return b"\n".join(keep)


def tree(d: Path) -> dict:
    t = {f.relative_to(d).as_posix(): f.read_bytes() for f in sorted(d.rglob("*")) if f.is_file()} if d.is_dir() else {}
    t = {k: new_only_manifest(v) if k.endswith("manifest.json") else v for k, v in t.items()}
    return {k: volatile_setup(v) if k.endswith("attempts.jsonl") else v for k, v in t.items()}


def equiv_verdict(exe, a, b) -> str:
    e = subprocess.run([exe, "equiv", "compare", str(a), str(b), "--json"], capture_output=True, timeout=300)
    try:
        return json.loads(e.stdout.decode("utf-8"))["result"]["verdict"]
    except (ValueError, KeyError, TypeError):
        return f"exit {e.returncode}: {e.stdout[-300:]!r} {e.stderr[-300:]!r}"


def tree_diff(a: dict, b: dict) -> list:
    out = [f"only in {'old' if k in a else 'new'}: {k}" for k in sorted(set(a) ^ set(b))]
    return out + [f"bytes differ: {k}" for k in sorted(set(a) & set(b)) if a[k] != b[k]]


def git_state(root: Path) -> str:
    """The planted root's full git status and its rc (gate b24c1713e: E90's dry-run clean value differed between the
    two runners once under load; printed only when a pair's clean_tree details differ). Only a root that is its own
    repository is read, and only below it (pathspec "."): a root inside another checkout never lists that checkout."""
    try:
        top = subprocess.run(["git", "-C", str(root), "rev-parse", "--show-toplevel"], capture_output=True, timeout=120)
        shown = top.stdout.decode("utf-8", "replace").strip()
        if top.returncode != 0 or not shown or os.path.normcase(str(Path(shown).resolve())) != os.path.normcase(
                str(root.resolve())):
            return f"not its own git tree (rev-parse rc {top.returncode})"
        s = subprocess.run(["git", "-C", str(root), "status", "--porcelain", "--untracked-files=all", "--ignored",
                            "--", "."], capture_output=True, timeout=120)
        return f"rc {s.returncode}, out {s.stdout.decode('utf-8', 'replace')!r}, err {s.stderr.decode('utf-8', 'replace')[-300:]!r}"
    except (OSError, subprocess.SubprocessError) as e:
        return f"git status failed: {e!r}"


def clean_details(t: dict) -> list:
    return sorted({m for v in t.values() for m in re.findall(rb"dry run \(clean: (?:True|False)\)", v)})


def first_line_diff(a: bytes, b: bytes) -> str:
    la, lb = a.split(b"\n"), b.split(b"\n")
    for i in range(max(len(la), len(lb))):
        x, y = (la[i] if i < len(la) else b"<none>"), (lb[i] if i < len(lb) else b"<none>")
        if x != y:
            return f"line {i + 1}:\n  old {x[:700]!r}\n  new {y[:700]!r}"
    return "same lines"


class Case:
    def __init__(self, a):
        self.a = a

    def old(self, root, args, cwd):
        return subprocess.run([sys.executable, "-I", str(ORACLE), *args, "--root", str(root)], capture_output=True,
                              timeout=1200, cwd=str(cwd))

    def new(self, root, args, cwd, runner=True):
        extra = ["--python", sys.executable] + (["--runner", str(RUNNER)] if runner else [])
        if args and not args[0].startswith("-"):
            args = ["--entry", args[0], *args[1:]]
        tool = self.a.mg_evidence
        if "--bin-root" in args:  # MG-769 amendment 001 (FZ-01 F3): a registered run starts the frozen folder's copy
            frozen = Path(args[args.index("--bin-root") + 1]) / "release" / P.exe_name("mg_evidence")
            tool = str(frozen) if frozen.is_file() else tool
        return subprocess.run([tool, "run", *args, "--root", str(root), *extra], capture_output=True,
                              timeout=1200, cwd=str(cwd))

    def pair(self, name, pl, args, want_exit=None, compare_dir="out", declared=None):
        """Both runners on pl.root; returns (old tree, new tree, old proc, new proc)."""
        root, park = pl.root, pl.tmp / f"old-{name}"
        git_old = git_state(root)
        r_old = self.old(root, args, pl.tmp)
        if (root / compare_dir).exists():
            shutil.move(str(root / compare_dir), str(park))
        git_new = git_state(root)
        r_new = self.new(root, args, pl.tmp)
        t_old, t_new = tree(park), tree(root / compare_dir)
        if clean_details(t_old) != clean_details(t_new):
            print(f"  {name}: clean_tree details differ: old {clean_details(t_old)} new {clean_details(t_new)}")
            print(f"  {name}: git status before the old run: {git_old}")
            print(f"  {name}: git status before the new run: {git_new}")
        if declared:  # declared 5.3 fields, blanked in both trees before the comparison
            t_old, t_new = ({k: declared(k, v) for k, v in t.items()} for t in (t_old, t_new))
        diffs = tree_diff(t_old, t_new)
        expect(r_old.returncode == r_new.returncode, f"{name}: exit old {r_old.returncode} new {r_new.returncode}: "
               f"{r_new.stderr.decode('utf-8', 'replace')[-600:]}")
        if want_exit is not None:
            expect(r_new.returncode == want_exit, f"{name}: exit {r_new.returncode}, expected {want_exit}")
        expect(not diffs, f"{name}: {diffs[:8]}")
        for d in diffs[:3]:
            if d.startswith("bytes differ: "):
                k = d[len("bytes differ: "):]
                print(f"  {name} {k}: {first_line_diff(t_old[k], t_new[k])}")
        lo = r_old.stdout.decode("utf-8", "replace").replace("\r\n", "\n").strip().splitlines()[-1:]
        ln = r_new.stdout.decode("utf-8", "replace").replace("\r\n", "\n").strip().splitlines()[-1:]
        expect(lo == ln, f"{name}: outcome line old {lo} new {ln}")
        for d in sorted(root.glob(f"{compare_dir}/r6-dry/E-*")) + sorted(root.glob(f"{compare_dir}/reg")):
            rel = d.relative_to(root / compare_dir)
            v = equiv_verdict(self.a.mg_evidence, park / rel, d)
            expect(v == "identical", f"{name}: equiv compare {rel}: {v}")
        if (root / compare_dir).exists():
            shutil.move(str(root / compare_dir), str(pl.tmp / f"new-{name}"))
        return t_old, t_new, r_old, r_new


def result_of(t, eid):
    raw = t.get(f"r6-dry/E-{eid[1:]}/result.json")
    return json.loads(raw) if raw else {}


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("--mg-evidence", required=True)
    ap.add_argument("--dev-bin", required=True)
    ap.add_argument("--standin", required=True)
    a = ap.parse_args(argv)
    c = Case(a)
    dev = ["--dev-bin", a.dev_bin, "--dry-run", "--clock", CLOCK]
    bins = {"midigenesis": str(Path(a.dev_bin) / P.exe_name("midigenesis")),
            "midigenesis_studio_core": str(Path(a.dev_bin) / P.exe_name("midigenesis_studio_core"))}

    # 1. every Context route through a stand-in analysis (E93's slot), plus the call-log step
    with P.Planted() as pl:
        shutil.copyfile(HERE / "run_routes_analysis.py", pl.root / "scripts/experiments/e93/analysis.py")
        shutil.copyfile(REPO / "tests/fixtures/r6/main/songs/main-01.mgl", pl.root / "song.mgl")
        t_old, t_new, _, _ = c.pair("routes", pl, ["E93", *dev], want_exit=0)
        att = t_new.get("r6-dry/E-93/attempts.jsonl", b"").decode("utf-8")
        for kind in ('"kind": "call"', '"kind": "setup"', '"kind": "mcp"', '"kind": "legacy"',
                     '"kind": "exclusion"', "recorded.no_manifest", "recorded.unlisted", "recorded.other_run",
                     "recorded.missing", "recorded.hash_mismatch", '"perturbation"'):
            expect(kind in att, f"routes: attempts.jsonl lacks {kind}")
        idx = next((v for k, v in t_new.items() if k.endswith("songs/index.csv") or k.endswith("/index.csv")), b"")
        expect(b"u1_s7_2.mid" in idx and b"\r\n" in idx, "routes: songs index lacks the taken-name copy u1_s7_2.mid")
        cl = pl.tmp / "calllog.json"
        got = json.loads(cl.read_text(encoding="utf-8")) if cl.is_file() else None
        expect(got and got.get("cases") and all(x["old"] == x["new"] for x in got["cases"]),
               f"call-log step differs from call_log_difference: {got}")
        expect(got and sum(1 for x in got["cases"] if x["old"] is not None) >= 2, "call-log: planted differences not seen")
        # planted extra difference: one changed byte must be reported by both comparisons
        planted = dict(t_new)
        key = "r6-dry/E-93/result.json"
        planted[key] = planted[key].replace(b'"outcome": "', b'"outcome": "x', 1)
        expect(tree_diff(t_old, planted) == [f"bytes differ: {key}"], "planted difference not reported")
        bad = pl.tmp / "planted-new"
        shutil.copytree(pl.tmp / "new-routes", bad)
        (bad / key).write_bytes(planted[key])
        v = equiv_verdict(a.mg_evidence, pl.tmp / "old-routes/r6-dry/E-93", bad / "r6-dry/E-93")
        expect(v != "identical", "planted difference: equiv compare reported identical")

    # 2. planted fixture entries, preflight and result faults, an analysis exception
    with P.Planted() as pl:
        for eid, extra, want in (("E90", [], 0), ("E91", [], 0), ("E92", [], 7), ("E92", ["--use-fallback"], 0),
                                 ("E94", [], 0), ("E95", [], 5), ("E97", [], 5), ("E96", [], 7)):
            c.pair(f"{eid}{''.join(extra)}", pl, [eid, *dev, *extra], want_exit=want)
        # result fault: a cluster bootstrap below the minimum (stats.CLUSTER_BOOTSTRAPS)
        (pl.root / "scripts/experiments/e94/analysis.py").write_text(
            "import _common\nimport stats\n\n\ndef analyze(ctx):\n    stats.CLUSTER_BOOTSTRAPS.append(2)\n"
            "    return _common.contrast([0.4, 0.6, 0.3, 0.8, 0.5, 0.7, 0.2, 0.9, 0.45, 0.55, 0.35, 0.65], mde=0.83)\n",
            encoding="utf-8")
        t_old, _, _, _ = c.pair("cluster", pl, ["E94", *dev])
        expect(result_of(t_old, "E94").get("outcome") == "not_run", "cluster fault not refused by the oracle")
        # result fault: an unknown registry key in the result
        (pl.root / "scripts/experiments/e90/analysis.py").write_text(
            "import _common\n\n\ndef analyze(ctx):\n    r = _common.contrast([0.1, -0.2, 0.05, -0.05, 0.15, -0.1, 0.02, "
            "-0.12, 0.08, -0.03, 0.04, -0.09], mde=0.83)\n    r['primary']['p_adjusted'] = 0.5\n    return r\n",
            encoding="utf-8")
        c.pair("unknown-key", pl, ["E90", *dev])
        # analysis exception
        (pl.root / "scripts/experiments/e91/analysis.py").write_text(
            "def analyze(ctx):\n    ctx.log('before the crash')\n    raise ValueError('planted crash')\n", encoding="utf-8")
        t_old, _, _, _ = c.pair("exception", pl, ["E91", *dev], want_exit=7)
        expect("analysis_error" in result_of(t_old, "E91").get("reason", ""), "exception: oracle reason")
        # new only: the analysis step dies without a report
        (pl.root / "scripts/experiments/e91/analysis.py").write_text(
            "import os\n\n\ndef analyze(ctx):\n    os._exit(3)\n", encoding="utf-8")
        r = c.new(pl.root, ["E91", *dev], pl.tmp)
        res = json.loads((pl.dry_dir("E91") / "result.json").read_text(encoding="utf-8"))
        expect(r.returncode == 7 and "analysis_step_failed" in res.get("reason", ""),
               f"step death: exit {r.returncode} {res.get('reason')}")
        shutil.rmtree(pl.root / "out")
        # preflight: changed entry (after the freeze) and a broken frozen file
        exp = pl.root / "docs/lab/round6/experiments-r6.md"
        text = exp.read_text(encoding="utf-8")
        exp.write_text(text.replace("planted primary of E90", "planted primary of E90 (changed)"), encoding="utf-8")
        c.pair("changed-entry", pl, ["E90", *dev], want_exit=7)
        exp.write_text(text, encoding="utf-8")
        frozen = pl.root / "scripts/experiments/frozen.json"
        keep = frozen.read_bytes() if frozen.is_file() else None
        if expect(keep is not None, "planted root has no frozen.json"):
            # declared (condition 5): the oracle stops with a traceback (exit 1), the new runner exits 5 naming the file
            frozen.write_bytes(b"{ not json")
            r_old = c.old(pl.root, ["E90", *dev], pl.tmp)
            r_new = c.new(pl.root, ["E90", *dev], pl.tmp)
            expect(r_old.returncode == 1 and b"Traceback" in r_old.stderr, f"broken frozen: oracle exit {r_old.returncode}")
            expect(r_new.returncode == 5 and b"frozen.json" in r_new.stderr, f"broken frozen: new exit {r_new.returncode}")
            if (pl.root / "out").exists():
                shutil.rmtree(pl.root / "out")
            frozen.write_bytes(keep)

    with P.Planted(rules=False) as pl:
        c.pair("no-rules", pl, ["E90", *dev])
    with P.Planted(validated=False) as pl:
        c.pair("no-validated-methods", pl, ["E90", *dev])
    with P.Planted(bins=bins) as pl:
        reg = ["--bin-root", str(pl.bin_root), "--clock", CLOCK, "--out", str(pl.root / "out" / "reg")]
        c.pair("registered-no-build-record", pl, ["E90", *reg])
    with P.Planted(bins=bins, evidence=True, git=True) as pl:
        reg = ["--bin-root", str(pl.bin_root), "--clock", CLOCK, "--out", str(pl.root / "out" / "reg")]
        (pl.root / "stray.txt").write_text("dirty\n", encoding="utf-8")
        c.pair("dirty-tree", pl, ["E90", *reg])
    with P.Planted(bins=bins, evidence=True, record_overrides={"fixture_set_sha256": "0" * 64}) as pl:
        reg = ["--bin-root", str(pl.bin_root), "--clock", CLOCK, "--out", str(pl.root / "out" / "reg")]
        c.pair("fixture-mismatch", pl, ["E90", *reg])

    # 3. new only: condition 10, a studio envelope without `ok` stops the run (declared: exit 5, technical_failure)
    with P.Planted() as pl:
        fake = pl.tmp / "fakebin"
        fake.mkdir()
        shutil.copy2(a.standin, fake / P.exe_name("midigenesis_studio_core"))
        (fake / "studio.json").write_text('{"schema": "planted", "result": {}}\n', encoding="utf-8")
        r = c.new(pl.root, ["E93", "--dev-bin", str(fake), "--dry-run", "--clock", CLOCK], pl.tmp)
        res = json.loads((pl.dry_dir("E93") / "result.json").read_text(encoding="utf-8"))
        expect(r.returncode == 5 and "technical_failure: missing_key ok" in res.get("reason", ""),
               f"missing ok: exit {r.returncode} {res.get('reason')}")
        att = (pl.dry_dir("E93") / "attempts.jsonl").read_text(encoding="utf-8")
        expect('"source": "studio_key"' in att, "missing ok: no studio_key technical_failure line")

    # 3b. chore (MG-943 follow-up): Context.evidence `entry analyze` lists inputs_read and stats_calls in both runners;
    # a stand-in mg_evidence prints a planted envelope. Exit 0 lists the read files in manifest.json; exit 7
    # entry.refused.outside_run (a path outside the run folder) is the analysis's refusal and lists nothing.
    ok_env = {"ok": True, "result": {"exclusions": [], "technical_failures": [], "cluster_bootstraps": [],
                                     "stats_calls": [{"function": "contrast", "method": "sign_test"}],
                                     "inputs_read": [{"path": "recorded/call-0001.json", "sha256": "ab" * 32},
                                                     {"path": "songs/A/labels.json", "sha256": "cd" * 32}],
                                     "result": {}}}
    refused_env = {"ok": False, "error": {"code": "entry.refused.outside_run",
                                          "message": "run input ../labels.json is outside the run folder"}}
    analysis = ("def analyze(ctx):\n"
                "    code, env = ctx.evidence(['entry', 'analyze', '--entry', 'E93'])\n"
                "    if code != 0:\n        raise RuntimeError(f'entry analyze exit {code}')\n"
                "    return {'outcome': 'support', 'primary': {'metric': 'planted census', 'estimate': 1.0, "
                "'interval': None, 'p_raw': None, 'mde': 'not_applicable (census of a frozen set)', 'n': 2}}\n")
    for name, env, code in (("inputs-read", ok_env, 0), ("outside-run", refused_env, 7)):
        with P.Planted() as pl:
            fake = pl.tmp / "fakebin"
            fake.mkdir()
            shutil.copy2(a.standin, fake / P.exe_name("mg_evidence"))  # keeps the execute bit (MAC-TEST-042)
            (fake / "entry.json").write_text(json.dumps(env) + "\n", encoding="utf-8")
            (fake / "entry.exit").write_text(str(code), encoding="utf-8")
            (pl.root / "scripts/experiments/e93/analysis.py").write_text(analysis, encoding="utf-8")
            _, t_new, _, _ = c.pair(name, pl, ["E93", "--dev-bin", str(fake), "--dry-run", "--clock", CLOCK],
                                    want_exit=code)
            man = json.loads(t_new.get("r6-dry/E-93/manifest.json", b"{}"))
            att = t_new.get("r6-dry/E-93/attempts.jsonl", b"").decode("utf-8")
            if code == 0:
                expect(man.get("inputs_read") == ok_env["result"]["inputs_read"],
                       f"{name}: manifest inputs_read {man.get('inputs_read')}")
                expect('"kind": "stats"' in att and '"method": "sign_test"' in att, f"{name}: no stats line")
            else:
                expect("inputs_read" not in man, f"{name}: a refused read is listed")
                expect(result_of(t_new, "E93").get("reason", "").startswith("analysis_error"), f"{name}: reason")

    # 4. the research experiment form (prereg)
    with P.Planted() as pl:
        folder = pl.root / "docs/lab/experiments/planted-demo"
        folder.mkdir(parents=True)
        (folder / "prereg.md").write_text("# Planted prereg\n", encoding="utf-8")
        (folder / "run.py").write_text("import sys\nprint('planted run', sys.argv[1:])\n", encoding="utf-8")
        sha = lambda p: hashlib.sha256(p.read_bytes()).hexdigest()  # noqa: E731
        (folder / "fixtures.json").write_text(json.dumps({"fixtures": [{"path": "song.json",
                                                                        "sha256": sha(pl.root / "song.json")}]}),
                                              encoding="utf-8")
        entry = ["--entry", "docs/lab/experiments/planted-demo/prereg.md"]
        c.pair("prereg-not-frozen", pl, entry, want_exit=7, compare_dir="docs/lab/experiments/planted-demo/results")
        (folder / "prereg.lock.json").write_text(json.dumps({"prereg_sha256": sha(folder / "prereg.md"),
                                                             "run_sha256": sha(folder / "run.py"),
                                                             "fixtures_sha256": sha(folder / "fixtures.json")}),
                                                 encoding="utf-8")
        c.pair("prereg-intact", pl, entry, want_exit=0, compare_dir="docs/lab/experiments/planted-demo/results")
        song = pl.root / "song.json"
        keep = song.read_bytes()
        song.write_bytes(keep + b" ")
        c.pair("prereg-fixture", pl, entry, want_exit=7, compare_dir="docs/lab/experiments/planted-demo/results")
        song.write_bytes(keep)
        (folder / "run.py").write_text("print('changed')\n", encoding="utf-8")
        c.pair("prereg-run-changed", pl, entry, want_exit=7, compare_dir="docs/lab/experiments/planted-demo/results")

    if FAIL:
        print(f"r7_run_entry: FAILED ({len(FAIL)} of {COUNT[0]} checks)")
        return 1
    print(f"r7_run_entry: OK ({COUNT[0]} checks)")
    return 0


if __name__ == "__main__":
    os.environ.setdefault("QT_QPA_PLATFORM", "offscreen")
    sys.exit(main(sys.argv[1:]))
