"""MG-956..959 (Round 7 OC): `mg_evidence op` against `python -I scripts/experiments/studio.py op` (the oracle).

Cases (CTest evidence.r7_op_<case>):
  plan            MG-956: plan/run on the planted runner root (E93), studio requests, secret-like and contract refusals
  transcript      MG-957: every session file byte-compared; verify verdicts on tampered copies
  replay          MG-958: agent-free replay and report of the same recorded sessions, planted divergences
  new-experiment  MG-959: scaffold and freeze on a synthetic root, planted freeze defects, add-only

Both tools run the same steps one after the other at the same paths (the folder is moved away in between), so every
absolute path a child sees is the same. Inputs are development inputs only (checklist 5.1): the planted runner root
(tests/r6/runner/plant.py), tests/fixtures/mgl/valid/reference_plan.json and the studio hosts built in the tree.
stdout and stderr are compared with CRLF read as LF (studio.py prints in text mode; mg_evidence prints LF), and stderr
is not compared on an internal error (exit 1: the exception type names differ). Each case also checks that its
comparison catches a planted difference. Prints `r7_op_<case>: OK` only when everything matched.

MG-963: the repository's studio.py forwards every op verb to mg_evidence, so the oracle is studio.py of the
evidence.r7_oracle_runner export (MG_R7_ORACLE_RUNNER, scripts/experiments at tests/r6/runner/slim/old_rev.txt), run
from a launcher copy whose REPO is this repository and whose import path is the export (path lines only).
"""
import argparse
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parents[3]
SONG = REPO / "tests" / "fixtures" / "mgl" / "valid" / "reference_plan.json"
CLOCK = ["--clock", "2026-01-01T00:00:00Z", "--seed", "7"]
SESSION_FILES = ("transcript.jsonl", "chain-head.txt", "session.json", "plan.json", "catalog.json", "inputs.jsonl",
                 "scratch-state.json", "rejected.jsonl")
problems = []
# An absolute path (drive letter, or a rooted or UNC path at the start of a token), as tests/r6/r7/run_rendering_check.py
ABSOLUTE = re.compile(rb'(?<![A-Za-z0-9])[A-Za-z]:[\\/]|(?:^|[\s"\'=(\[,])(?:/|\\\\)[A-Za-z0-9._~$-]', re.M)
# MG-959b planted drafts (never run; only read by the lint): every rule, imports of experiment modules, shapes the
# scanner must read as the ast does (attribute chains, a chain over a call, a call split over lines, f-string fields,
# keyword arguments, comprehensions, dict displays, the listed fixture four folders up)
LINT_RUN = '''"""Planted lint draft."""
import random
import time, datetime
import subprocess
import helper
from seeded import value
from socket import socket as sock
from pathlib import Path
import pathlib

x = random.random()
t = time.time()
n = datetime.datetime.now()
d = datetime.date.today()
os.system("x")
y = os.popen(
    "y")
h = hash("a")
for k in {1, 2}:
    pass
for k in {1: 2}:
    pass
s = [v for v in set([3, 4])]
u = {a for a in
     frozenset((1,))}
data = open("../../../../fx/a.txt").read()
other = open("../../../../fx/b.txt")
inside = Path("results/x.json")
far = pathlib.Path("/elsewhere/x")
kw = open(file="../../../../fx/c.txt")
r = random.Random()
q = random.Random(4)
v = (random
     .choice([1]))
msg = f"{time.time()} and {x!r:>{len(msg)}}"
g = foo().time.time()
w = random.seed(a=1)


def later(path="../../../../fx/d.txt"):
    return open(path), open(("../../../../fx/e.txt"))
'''
LINT_HELPER = '''import requests
import http.client
from urllib import request
for x in {1, 2}:
    print(x)
'''
LINT_SEEDED = '''import random
import time
random.seed(7)
value = random.random()
rng = random.Random()
stamp = time.time_ns()
'''


def oracle_studio(work):
    """The pre-MG-963 studio.py of the oracle export, as a launcher in WORK (REPO and the import path re-pointed)."""
    folder = os.environ.get("MG_R7_ORACLE_RUNNER")
    if not folder:
        sys.exit("MG_R7_ORACLE_RUNNER is not set (CTest fixture evidence.r7_oracle_runner)")
    lib = Path(folder).resolve() / "scripts" / "experiments"
    text = (lib / "studio.py").read_text(encoding="utf-8")
    for old, new in (("sys.path.insert(0, str(Path(__file__).resolve().parent))", f"sys.path.insert(0, {str(lib)!r})"),
                     ("REPO = Path(__file__).resolve().parents[2]", f"REPO = Path({str(REPO)!r})")):
        if text.count(old) != 1:
            sys.exit(f"oracle studio.py: expected one line {old!r}")
        text = text.replace(old, new)
    launcher = work / "oracle-studio.py"
    launcher.write_text(text, encoding="utf-8")
    return launcher


def run(tool, args, a):
    """(exit, stdout, stderr) of one `op` call through the oracle studio.py ("old") or mg_evidence ("new")."""
    cmd = [sys.executable, "-I", str(a.oracle), "op"] if tool == "old" else [a.evidence, "op"]
    env = dict(os.environ, MG_EVIDENCE_PYTHON=sys.executable)
    p = subprocess.run(cmd + [str(x) for x in args], capture_output=True, env=env, timeout=1200)
    return p.returncode, p.stdout.replace(b"\r\n", b"\n"), p.stderr.replace(b"\r\n", b"\n")


def same_outputs(label, old, new):
    keep = old[0] != 1
    if old[0] != new[0] or old[1] != new[1] or (keep and old[2] != new[2]):
        return f"{label}: old exit {old[0]} {old[1][:400]!r} {old[2][:200]!r} | new exit {new[0]} {new[1][:400]!r} {new[2][:200]!r}"
    return None


def check(label, old, new):
    p = same_outputs(label, old, new)
    if p:
        problems.append(p)


def tree(folder: Path):
    """{relative posix path: bytes} of every file below folder."""
    return {p.relative_to(folder).as_posix(): p.read_bytes() for p in sorted(folder.rglob("*")) if p.is_file()} \
        if folder.is_dir() else {}


def tree_diff(old: dict, new: dict, only=None):
    keys = sorted(set(old) | set(new))
    if only is not None:
        keys = [k for k in keys if only(k)]
    return [k for k in keys if old.get(k) != new.get(k)]


def compare_trees(label, old, new, only=None):
    for k in tree_diff(old, new, only):
        problems.append(f"{label}: {k} differs")


def planted(label, detected):
    """The comparison must catch a planted difference."""
    if not detected:
        problems.append(f"planted difference not detected: {label}")


def both(steps, a, folder: Path, setup=None):
    """Run the same steps through both tools at the same paths. steps(tool) returns a list of (label, outputs);
    folder is moved to folder-<tool> after each tool. Returns {tool: (outputs, tree path)}."""
    out = {}
    for tool in ("old", "new"):
        shutil.rmtree(folder, ignore_errors=True)
        if setup:
            setup()
        res = steps(tool)
        kept = folder.parent / f"{folder.name}-{tool}"
        shutil.rmtree(kept, ignore_errors=True)
        if folder.exists():
            shutil.move(str(folder), str(kept))
        out[tool] = (res, kept)
    for (label, o), (_, n) in zip(out["old"][0], out["new"][0]):
        check(label, o, n)
    return out


def plant_root(work: Path):
    root, pristine = work / "root", work / "root-pristine"
    if not pristine.is_dir():
        p = subprocess.run([sys.executable, "-I", str(REPO / "tests" / "r6" / "runner" / "plant.py"), "--write-root",
                            str(pristine)], capture_output=True, text=True, timeout=600)
        if p.returncode != 0:
            sys.exit(f"planting the runner root failed: {p.stdout}{p.stderr}")

    def reset():
        shutil.rmtree(root, ignore_errors=True)
        shutil.copytree(pristine, root)
    return root, reset


# ---------------------------------------------------------------------------------------------- session recording
def record(tool, a, work: Path, root: Path, with_runner=True):
    """The development sessions of the OC tests: studio requests with a placed input, a failing step, refusals and
    secret-like arguments (session s), and the E93 plan and run on the planted root (session p)."""
    sess = work / "sessions"
    S = ["--session", "s", "--sessions", sess, "--root", root]
    P = ["--session", "p", "--sessions", sess, "--root", root]
    steps = []

    def op(label, *args):
        steps.append((label, run(tool, list(args), a)))
    (sess / "s" / "scratch").mkdir(parents=True, exist_ok=True)
    shutil.copyfile(SONG, sess / "s" / "scratch" / "placed.json")  # placed before the first child
    op("studio info (new session)", "studio", "info", "--input", SONG, *CLOCK, *S, "--bin", a.bin)
    op("studio snapshot", "studio", "snapshot", "--input", "placed.json", "--out", "x.mid", *CLOCK, *S)
    shutil.copyfile(SONG, sess / "s" / "scratch" / "placed2.json")  # placed after two children
    op("studio info on a placed input", "studio", "info", "--input", "placed2.json", *CLOCK, *S)
    op("studio info on a missing file", "studio", "info", "--input", work / "missing.json", *CLOCK, *S)
    op("studio info --expect", "studio", "info", "--input", work / "missing.json", *CLOCK, *S, "--expect", "3",
       "--expect", "5")
    for words in (["nope"], ["info", "--input", "song.json", "--bogus-op"], ["info", "--nope", "1"],
                  ["analyze", "seeds", "--n", "abc", "--spec", "plan.mgl"], ["analyze", "seeds", "--n", "3"],
                  ["snapshot", "--format", "wav", "--out", "x.wav"], ["info", "--branch"],
                  ["info", "--params", "{\"b\": 1, \"a\": 2}"], ["info", "--params", "[1]"],
                  ["info", "--input", "x", "extra-word"]):
        op("studio " + " ".join(words), "studio", *words, *S)
    op("studio --expect x", "studio", "info", "--input", SONG, *S, "--expect", "x")
    op("secret on a session (sk-ant)", "studio", "info", "--note", "sk-ant-" + "a" * 24, *S)
    op("secret option value", "studio", "info", "--api-key", "plainvalue", *S)
    op("secret long run", "studio", "info", "--note", "Ab1" * 14, *S)
    op("secret without a session", "plan", "E93", "--session", "z", "--sessions", sess, "--dev-bin",
       "bearer abcdef")
    op("status s", "status", *S)
    op("run without a plan", "run", *S)
    op("unknown verb", "frobnicate", *S)
    op("no verb")
    op("unknown option", "status", *S, "--bogus")
    op("missing value", "status", "--session")
    op("missing session", "status", "--sessions", sess)
    op("invalid session name", "status", "--session", "bad name!", "--sessions", sess)
    op("no such session", "status", "--session", "nosuch", "--sessions", sess)
    op("invalid clock", "plan", "E93", *P, "--dev-bin", a.bin, "--clock", "2026-02-30T00:00:00Z")
    op("plan without --dev-bin", "plan", "E93", *P)
    op("plan with two entries", "plan", "E93", "E94", *P, "--dev-bin", a.bin)
    op("run with a word", "run", "x", *S)
    if with_runner:
        op("plan E93", "plan", "e93", *P, "--dev-bin", a.bin, "--clock", "2026-01-01T00:00:00Z")
        op("plan again (session exists)", "plan", "E93", *P, "--dev-bin", a.bin)
        op("run", "run", *P, "--clock", "2026-01-01T00:00:00Z")
        op("status p", "status", *P)
        op("studio on a planned session", "studio", "info", "--input", SONG, *CLOCK, *P)
    op("verify s", "verify", *S, "--chain", "--schema")
    op("report s", "report", *S)
    return steps


def relink(transcript: Path):
    """Re-chain a transcript after an edit (prev_sha256, sha256, chain-head.txt), as studio.py Session.append."""
    canon = lambda d: json.dumps(d, sort_keys=True, separators=(",", ":")).encode("utf-8")  # noqa: E731
    prev, out = "0" * 64, b""
    for line in transcript.read_bytes().decode("utf-8").splitlines():
        rec = {k: v for k, v in json.loads(line).items() if k != "sha256"}
        rec["prev_sha256"] = prev
        rec["sha256"] = prev = hashlib.sha256(canon(rec)).hexdigest()
        out += canon(rec) + b"\n"
    transcript.write_bytes(out)
    (transcript.parent / "chain-head.txt").write_text(prev, encoding="ascii")


# ---------------------------------------------------------------------------------------------- cases
def case_plan(a, work):
    root, reset = plant_root(work)
    res = both(lambda tool: record(tool, a, work, root), a, work / "sessions", reset)
    old, new = res["old"][1], res["new"][1]
    compare_trees("plan.json", tree(old / "p"), tree(new / "p"), lambda k: k == "plan.json")
    planted("a changed document", same_outputs("planted", (0, b'{"a": 1}\n', b""), (0, b'{"a": 2}\n', b"")) is not None)
    planted("a changed exit code", same_outputs("planted", (2, b"", b""), (7, b"", b"")) is not None)


def case_transcript(a, work):
    root, reset = plant_root(work)
    res = both(lambda tool: record(tool, a, work, root), a, work / "sessions", reset)
    old, new = res["old"][1], res["new"][1]
    for name in ("s", "p"):
        o, n = tree(old / name), tree(new / name)
        compare_trees(f"session {name}", o, n, lambda k: k in SESSION_FILES)
        ob = sorted(k for k in o if k.startswith("blobs/"))
        nb = sorted(k for k in n if k.startswith("blobs/"))
        if ob != nb:
            problems.append(f"session {name}: blob names differ ({len(ob)} vs {len(nb)})")
    # No credential text, and no absolute local path (home folder, repository, build, work folder) in any file the
    # evidence tool recorded, wherever the repository lives (MAC-TEST-036: on macOS the repository is under the home
    # folder, on Windows not, so a home-only check passed there by accident). session.json is the declared exception:
    # the local paths of this machine (specs/957 spec.md "session.json (local paths, never part of the chain)";
    # studio.py Session writes the same bytes). Resume and replay read them back as real paths (op_verbs.cpp
    # studioSession `bin`, Session::anchors, op_replay.cpp root and bin), it enters no record hash (Session::create
    # writes it before the header; the chain covers transcript.jsonl lines only) and no bundle, release, reproduce or
    # clean-room output reads the session folder. So its keys are checked here, and every other file is held to
    # the no-absolute-path rule.
    home = os.environ.get("USERPROFILE") or os.environ.get("HOME") or ""
    needles = [b"sk-ant-"]
    for path in (home, str(REPO), a.bin, str(work)):
        if path and len(path) > 3:
            needles += [path.lower().encode(), path.lower().replace("\\", "/").encode(),
                        path.lower().replace("\\", "\\\\").encode()]
    for f, data in tree(new).items():
        base = f.split("/")[-1]
        if base not in SESSION_FILES:
            continue
        if base == "session.json":
            keys = set(json.loads(data.decode("utf-8")))
            if not keys <= {"bin", "program", "root", "entry"}:
                problems.append(f"{f}: keys beyond the declared local paths: {sorted(keys)}")
            continue
        low = data.lower()
        for n in needles:
            if n in low:
                problems.append(f"recorded file {f} holds {n!r}")
        hits = [m.group(0) for m in ABSOLUTE.finditer(data)]
        if hits:
            problems.append(f"recorded file {f} holds absolute paths: {hits[:4]}")
    # Tampered copies of each recorded session: both tools give the same verdict.
    tam = work / "tamper"
    shutil.rmtree(tam, ignore_errors=True)
    for name in ("s", "p"):
        lines = (old / name / "transcript.jsonl").read_bytes().split(b"\n")[:-1]
        k = lines[1].index(b'"stdout_sha256":"') + 17
        flipped = lines[1][:k] + (b"0" if lines[1][k:k + 1] != b"0" else b"1") + lines[1][k + 1:]
        copies = {"untouched": lines, "flipped": [lines[0], flipped] + lines[2:],
                  "reordered": [lines[0], lines[2], lines[1]] + lines[3:], "dropped": lines[:2] + lines[3:],
                  "appended": lines + [lines[-1]]}
        for kind, body in copies.items():
            d = tam / f"{name}-{kind}"
            shutil.copytree(old / name, d)
            (d / "transcript.jsonl").write_bytes(b"\n".join(body) + b"\n")
            args = ["verify", "--session", d.name, "--sessions", tam, "--chain", "--schema"]
            check(f"verify {d.name}", run("old", args, a), run("new", args, a))
            if kind == "untouched":
                v = json.loads(run("new", args, a)[1])
                if v.get("result", {}).get("outcome") != "verified":
                    problems.append(f"untouched copy {d.name} does not verify: {v}")
            else:
                v = json.loads(run("new", args, a)[1])
                planted(f"tampered copy {d.name}", v.get("result", {}).get("outcome") == "chain_broken")
    planted("a changed transcript byte", tree_diff({"t": b"a"}, {"t": b"b"}) == ["t"])


def case_replay(a, work):
    root, reset = plant_root(work)
    reset()
    base = work / "base"
    shutil.rmtree(base, ignore_errors=True)
    record("old", a, work, root)
    shutil.move(str(work / "sessions"), str(base))
    # The root as the recording left it (the runner numbers its runs from out/experiments): restored before each tool.
    recorded_root = work / "root-recorded"
    shutil.rmtree(recorded_root, ignore_errors=True)
    shutil.copytree(root, recorded_root)

    def restore():
        shutil.rmtree(root, ignore_errors=True)
        shutil.copytree(recorded_root, root)
    # Planted copies: a rewritten kept output blob, a non-offline provider (chain re-linked), a tampered transcript.
    snap = None
    for line in (base / "s" / "transcript.jsonl").read_text(encoding="utf-8").splitlines():
        rec = json.loads(line)
        if rec.get("kind") == "child" and "snapshot" in rec.get("argv", []):
            snap = rec
    planted_copies = {}
    d = work / "planted"
    shutil.rmtree(d, ignore_errors=True)
    # A recorded output file whose kept bytes and hash were rewritten (chain re-linked): the replay must differ.
    shutil.copytree(base / "s", d / "s-blob")
    t = d / "s-blob" / "transcript.jsonl"
    lines = t.read_text(encoding="utf-8").splitlines()
    planted_bytes = b"planted divergence"
    planted_sha = hashlib.sha256(planted_bytes).hexdigest()
    for i, line in enumerate(lines):
        rec = json.loads(line)
        if rec.get("seq") == snap["seq"]:
            for f in rec["files"]:
                if f["path"] == "x.mid":
                    f.update(sha256=planted_sha, bytes=len(planted_bytes))
            lines[i] = json.dumps(rec, sort_keys=True, separators=(",", ":"))
    t.write_text("\n".join(lines) + "\n", encoding="utf-8")
    relink(t)
    (d / "s-blob" / "blobs" / planted_sha).write_bytes(planted_bytes)
    planted_copies["s-blob"] = ("replay_mismatch", "files")
    shutil.copytree(base / "s", d / "s-provider")
    t = d / "s-provider" / "transcript.jsonl"
    lines = t.read_text(encoding="utf-8").splitlines()
    for i, line in enumerate(lines):
        rec = json.loads(line)
        if rec.get("seq") == snap["seq"]:
            rec["argv"] = rec["argv"][:4] + ["--provider", "anthropic"] + rec["argv"][4:]
            lines[i] = json.dumps(rec, sort_keys=True, separators=(",", ":"))
    t.write_text("\n".join(lines) + "\n", encoding="utf-8")
    relink(t)
    planted_copies["s-provider"] = ("replay_mismatch", "provider")
    shutil.copytree(base / "s", d / "s-tampered")
    t = d / "s-tampered" / "transcript.jsonl"
    t.write_bytes(t.read_bytes().replace(b'"verb":"studio"', b'"verb":"Studio"', 1))
    planted_copies["s-tampered"] = (None, None)

    sess = work / "sessions"
    for name, src in [("s", base / "s"), ("p", base / "p")] + [(n, d / n) for n in planted_copies]:
        def steps(tool, name=name, src=src):
            shutil.copytree(src, sess / name)
            S = ["--session", name, "--sessions", sess]
            return [(f"replay {name}", run(tool, ["replay", *S], a)), (f"report {name}", run(tool, ["report", *S], a)),
                    (f"verify {name} after replay", run(tool, ["verify", *S, "--chain"], a))]
        res = both(steps, a, sess, restore)
        o, n = res["old"][1] / name, res["new"][1] / name
        compare_trees(f"replayed {name}", tree(o), tree(n),
                      lambda k: k in ("transcript.jsonl", "chain-head.txt", "replay-scratch/replay-report.json"))
        doc = json.loads(res["new"][0][0][1][1] or b"{}")
        if name in planted_copies:
            want, field = planted_copies[name]
            if want is None:
                planted(f"{name} refused", doc.get("error", {}).get("code") == "op.replay.unverified")
            else:
                r = doc.get("result", {})
                fields = [s_.get("field") for s_ in r.get("steps", [])]
                planted(f"{name} {field}", r.get("outcome") == want and field in fields)
        elif name == "s" and doc.get("result", {}).get("outcome") != "replayed":
            problems.append(f"replay of the untouched session s: {doc.get('result', {}).get('outcome')}")
    planted("a changed replay report", tree_diff({"r": b"x"}, {"r": b"y"}) == ["r"])


def case_new_experiment(a, work):
    root = work / "exp-root"

    def fill(folder: Path, cost: str):
        text = (folder / "prereg.md").read_text(encoding="utf-8")
        out = []
        for line in text.splitlines():
            if line.startswith("- **") and line.endswith("**: "):
                name = line[4:-4]
                out.append(line + (cost if name == "Cost class" else f"planted value for {name}"))
            else:
                out.append(line)
        (folder / "prereg.md").write_text("\n".join(out) + "\n", encoding="utf-8")

    def fixtures(folder: Path, entries):
        (folder / "fixtures.json").write_text(json.dumps({"fixtures": entries}, indent=2) + "\n", encoding="utf-8")

    def steps(tool):
        R = ["--root", root]
        exp = root / "docs" / "lab" / "experiments"
        res = []

        def op(label, *args):
            res.append((label, run(tool, list(args), a)))
        root.mkdir(parents=True)
        (root / "fx").mkdir()
        (root / "fx" / "a.txt").write_bytes(b"fixture bytes\n")
        good = hashlib.sha256(b"fixture bytes\n").hexdigest()
        op("new-experiment demo", "new-experiment", "demo", *R)
        op("new-experiment demo again", "new-experiment", "demo", *R)
        op("new-experiment bad name", "new-experiment", "Bad_Name", *R)
        op("new-experiment no name", "new-experiment", *R)
        op("new-experiment two names", "new-experiment", "a", "b", *R)
        op("new-experiment unknown option", "new-experiment", "demo2", "--bogus", "x", *R)
        op("freeze missing experiment", "freeze", "nosuch", *R)
        op("freeze empty draft", "freeze", "demo", *R)
        fill(exp / "demo", "paid")
        op("freeze paid cost class", "freeze", "demo", *R)
        (exp / "demo" / "prereg.md").write_text((exp / "demo" / "prereg.md").read_text(encoding="utf-8")
                                                 .replace("**Cost class**: paid", "**Cost class**: offline"),
                                                 encoding="utf-8")
        fixtures(exp / "demo", [{"path": "fx/a.txt", "sha256": "0" * 64}])
        op("freeze changed fixture byte", "freeze", "demo", *R)
        fixtures(exp / "demo", [{"path": "fx/missing.txt", "sha256": good}])
        op("freeze missing fixture", "freeze", "demo", *R)
        fixtures(exp / "demo", [{"path": "fx/a.txt", "sha256": good}])
        op("freeze valid draft", "freeze", "demo", *R)
        before = tree(exp / "demo")
        op("freeze again", "freeze", "demo", *R)
        op("new-experiment demo3", "new-experiment", "demo3", *R)
        fill(exp / "demo3", "offline")
        op("freeze demo3", "freeze", "demo3", *R)
        if tree(exp / "demo") != before:
            problems.append(f"{tool}: freezing demo3 changed demo (add-only)")
        # MG-959b: the reproducibility lint and its repository domain on planted drafts (findings only, never a refusal)
        op("new-experiment lintdemo", "new-experiment", "lintdemo", *R)
        fill(exp / "lintdemo", "offline")
        (exp / "lintdemo" / "run.py").write_text(LINT_RUN, encoding="utf-8")
        (exp / "lintdemo" / "helper.py").write_text(LINT_HELPER, encoding="utf-8")
        (exp / "lintdemo" / "seeded.py").write_text(LINT_SEEDED, encoding="utf-8")
        fixtures(exp / "lintdemo", [{"path": "fx/a.txt", "sha256": good}])
        op("freeze lintdemo", "freeze", "lintdemo", *R)
        (exp / "lintdemo" / "prereg.lock.json").unlink()
        fixtures(exp / "lintdemo", [])
        op("freeze lintdemo without the listed fixture", "freeze", "lintdemo", *R)
        return res
    res = both(steps, a, root)
    compare_trees("experiment files", tree(res["old"][1]), tree(res["new"][1]))
    for tool in ("old", "new"):
        lock = res[tool][1] / "docs" / "lab" / "experiments" / "demo" / "prereg.lock.json"
        if not lock.is_file():
            problems.append(f"{tool}: no lock for the valid draft")
    planted("a changed scaffold byte", tree_diff({"prereg.md": b"a\r\n"}, {"prereg.md": b"a\n"}) == ["prereg.md"])
    # MG-959b: the planted drafts must give findings of every rule (so equal locks are not equal empty lists), and the
    # comparison must catch one changed finding
    lock = res["new"][1] / "docs" / "lab" / "experiments" / "lintdemo" / "prereg.lock.json"
    lint = json.loads(lock.read_text(encoding="utf-8")).get("lint", []) if lock.is_file() else []
    rules = {f["rule"] for f in lint}
    want = {"unseeded-random", "wall-clock", "unlisted-read", "subprocess-or-socket", "hash-order"}
    if rules != want or {f["file"] for f in lint} != {"run.py", "helper.py", "seeded.py"}:
        problems.append(f"lint findings: rules {sorted(rules)} files {sorted({f['file'] for f in lint})}")
    old_res = [o for label, o in res["old"][0] if label.startswith("freeze lintdemo")]
    new_res = [o for label, o in res["new"][0] if label.startswith("freeze lintdemo")]
    if len(old_res) != 2 or [o[1] for o in old_res] != [n[1] for n in new_res]:
        problems.append("lint: the freeze outputs differ between the tools")
    elif old_res[0][1] == old_res[1][1]:
        problems.append("lint: listing the fixture did not change the unlisted-read findings (repository domain)")
    if lint:
        moved = [dict(f) for f in lint]
        moved[0]["line"] += 1
        planted("a changed lint finding", same_outputs("lint", (0, json.dumps(lint).encode(), b""),
                                                       (0, json.dumps(moved).encode(), b"")) is not None)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--case", required=True, choices=["plan", "transcript", "replay", "new-experiment"])
    ap.add_argument("--evidence", required=True)
    ap.add_argument("--bin", help="folder of midigenesis_ws and midigenesis_studio_core")
    ap.add_argument("--work", required=True)
    a = ap.parse_args()
    a.evidence = str(Path(a.evidence).resolve())
    a.bin = str(Path(a.bin).resolve()) if a.bin else None
    work = Path(a.work).resolve()
    work.mkdir(parents=True, exist_ok=True)
    a.oracle = oracle_studio(work)
    if a.case != "new-experiment" and not a.bin:
        sys.exit("--bin is required for this case")
    {"plan": case_plan, "transcript": case_transcript, "replay": case_replay,
     "new-experiment": case_new_experiment}[a.case](a, work)
    name = "r7_op_" + a.case.replace("-", "_")
    if problems:
        for p in problems:
            print("FAIL " + p)
        print(f"{name}: FAILED ({len(problems)} problem(s))")
        return 1
    print(f"{name}: OK")
    return 0


if __name__ == "__main__":
    sys.exit(main())
