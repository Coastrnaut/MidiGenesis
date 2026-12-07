"""MG-666 governance.r6_runner (and, chore 2026-12-06, the harness turns off Windows error dialogs for itself and
its children: check_error_mode): a dry run of a planted census entry through the studio CLI writes manifest.json with
every reuse-key and provenance field, attempts.jsonl with one line per studio call, deviations.md ('none'),
result.json and result.md; runs under `python -I` from another working directory; copies the run files to
--evidence-dir with their sha256; writes no home-directory path; records a missing fixture manifest as null; keeps
the song a studio call wrote (to a temp folder) under out/experiments/E-93/<run-utc>/songs/ with its plan source and a
songs/index.csv whose sha256 match, records the folder and index sha256 in the manifest, and a second run with the
same clock gets its own folder without removing the first run's songs."""
import csv
import hashlib
import json
import os
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import plant as P  # noqa: E402

NAME = "r6_runner"
FIELDS = ("entry", "entry_sha256", "mode", "runner_version", "scripts_r6_sha256", "driving_commit", "driving_clean",
          "evidence_source_commit", "preset", "compiler", "compiler_flags", "build_type", "qt", "engine_version",
          "configurations", "binary_sha256", "seeds", "fixture_set_sha256", "fixture_manifest_sha256", "weight",
          "family", "moves", "methods", "fallback", "support_rule", "method_gate", "claim_table_rules_sha256",
          "checks", "started_utc", "ended_utc", "outcome", "exit_code", "reuse_key")


def home_variants():
    h = str(Path.home())
    return {h, h.replace("\\", "/"), h.replace("\\", "\\\\"), h.lower(), h.replace("\\", "/").lower()}


def check_songs(pl, man, run):
    """The song of the E93 snapshot call, its plan source and index.csv in out/experiments/E-93/<run>/songs."""
    f = []
    songs = pl.root / "out/experiments/E-93" / run / "songs"
    mid = songs / "release" / "reference_plan_s7.mid"
    if not mid.is_file() or mid.read_bytes()[:4] != b"MThd":
        return [f"{run}: song not kept as a standard MIDI file: {mid}"]
    if not (songs / "release" / "reference_plan_s7.plan.json").is_file():
        f.append(f"{run}: plan source not kept beside the song")
    index = songs / "index.csv"
    rows = list(csv.DictReader(index.read_text(encoding="utf-8").splitlines()))
    want = {"file": "release/reference_plan_s7.mid", "kind": "midi", "experiment": "E93", "arm": "release",
            "unit": "reference_plan", "seed": "7", "sha256": hashlib.sha256(mid.read_bytes()).hexdigest()}
    if not any(all(row.get(k) == v for k, v in want.items()) for row in rows):
        f.append(f"{run}: index.csv does not list the song with its sha256: {rows}")
    if not all(row.get("command", "").startswith("midigenesis_studio_core studio snapshot") for row in rows):
        f.append(f"{run}: index.csv command column: {rows}")
    rec = man.get("songs") or {}
    if rec != {"folder": f"out/experiments/E-93/{run}/songs", "count": 1,
               "index_sha256": hashlib.sha256(index.read_bytes()).hexdigest()}:
        f.append(f"{run}: manifest songs block: {rec}")
    return f


def check_error_mode():
    """Windows: each harness module turns off system error dialogs (a child failing with 0xc0000142 must exit nonzero,
    never show a modal box). A child started with the default error mode imports the module and starts a grandchild
    that reports GetErrorMode; FAILCRITICALERRORS, NOGPFAULTERRORBOX and NOOPENFILEERRORBOX must be inherited."""
    if sys.platform != "win32":
        return []
    f = []
    probe = "import ctypes; print(ctypes.windll.kernel32.GetErrorMode())"
    for mod in ("json", "freeze", "run_experiment", "evidence", "studio", "corpus"):  # json: control, mode not set
        code = (f"import subprocess, sys; sys.path.insert(0, {str(P.REPO / 'scripts' / 'experiments')!r}); "
                f"import {mod}; r = subprocess.run([sys.executable, '-I', '-c', {probe!r}], capture_output=True, "
                "text=True); print(r.stdout.strip())")
        r = subprocess.run([sys.executable, "-I", "-c", code], capture_output=True, text=True, timeout=120,
                           creationflags=0x04000000)  # CREATE_DEFAULT_ERROR_MODE: the child starts without our mode
        mode = int(r.stdout.split()[-1]) if r.returncode == 0 and r.stdout.split() else None
        if mode is None or (mode & 0x8003 == 0x8003) != (mod != "json"):
            f.append(f"{mod}: a grandchild's error mode is {mode} (want 0x8003 {'clear' if mod == 'json' else 'set'})"
                     f": {r.stderr[-300:]}")
    return f


def main():
    bins = P.bins_from_args()
    dev = str(Path(bins["midigenesis_studio_core"]).resolve().parent)
    f = check_error_mode()
    with P.Planted() as pl:
        ev = pl.tmp / "evidence"
        other = pl.tmp / "elsewhere"
        other.mkdir()
        r = pl.run("E93", "--dev-bin", dev, "--evidence-dir", str(ev), "--clock", "2026-12-04T00:00:00Z", cwd=str(other))
        d = pl.dry_dir("E93")
        if r.returncode != 0 or "outcome: support" not in r.stdout:
            f.append(f"E93 dry run: exit {r.returncode} {r.stdout} {r.stderr}")
            return P.report(NAME, f)
        man = pl.read(d, "manifest.json")
        f += [f"manifest field missing: {k}" for k in FIELDS if k not in man]
        for k in ("entry_sha256", "compiler", "engine_version", "fixture_set_sha256", "fixture_manifest_sha256",
                  "scripts_r6_sha256", "runner_version", "started_utc", "ended_utc"):
            if not man.get(k):
                f.append(f"manifest field empty: {k}")
        if man.get("mode") != "dry" or man.get("of_record") is not False:
            f.append("dry run not marked dry / not of record")
        if man.get("seeds") != list(range(20261203, 20261213)):
            f.append(f"seeds not the fixture manifest run seeds: {man.get('seeds')}")
        if man.get("compiler_flags", {}).get("fp") not in ("precise", "fast", "strict"):
            f.append(f"compiler flags: {man.get('compiler_flags')}")
        clis = man["configurations"].get("release", {}).get("clis", {})
        if "midigenesis_studio_core" not in clis or not clis["midigenesis_studio_core"].get("binary_sha256_informational"):
            f.append("binary sha256 (informational) not recorded")
        if "informational" not in man.get("binary_sha256", ""):
            f.append("binary sha256 not marked informational")
        lines = [json.loads(x) for x in pl.read(d, "attempts.jsonl").splitlines() if x.strip()]
        calls = [x for x in lines if x["kind"] == "call"]
        if len(calls) != 2 or any(c["exit"] != 0 or c["ok"] is not True for c in calls):
            f.append(f"attempt log calls: {calls}")
        if any(c["program"] != "midigenesis_studio_core" for c in calls):
            f.append("a call did not go through the studio CLI")
        if not any(x["kind"] == "check" for x in lines):
            f.append("attempt log has no check lines")
        if "none" not in pl.read(d, "deviations.md"):
            f.append("deviations.md does not state none")
        res = pl.read(d, "result.json")
        if res.get("outcome") != "support" or "Outcome: support" not in pl.read(d, "result.md"):
            f.append(f"result: {res}")
        # evidence copy
        rr = json.loads((ev / "runner-run.json").read_text(encoding="utf-8"))
        for name, sha in rr["files_sha256"].items():
            if hashlib.sha256((ev / name).read_bytes()).hexdigest() != sha:
                f.append(f"evidence copy sha256 mismatch: {name}")
        if rr.get("exit_code") != 0 or len(rr["files_sha256"]) != 5:
            f.append(f"runner-run.json: {rr}")
        # no home-directory path in any output
        hv = home_variants()
        for folder in (d, ev):
            for p in (q for q in folder.rglob("*") if q.is_file()):
                t = p.read_bytes().decode("utf-8", "replace")
                if any(h in t for h in hv):
                    f.append(f"home-directory path in {p.name}")
        # kept songs (owner 2026-12-05: every experiment song stays importable into a DAW)
        f += check_songs(pl, man, "20261204T000000Z")
        r = pl.run("E93", "--dev-bin", dev, "--clock", "2026-12-04T00:00:00Z", cwd=str(other))
        f += check_songs(pl, pl.read(d, "manifest.json"), "20261204T000000Z-2")
        if not (pl.root / "out/experiments/E-93/20261204T000000Z/songs/release/reference_plan_s7.mid").is_file():
            f.append("the second run removed the first run's song")
        # missing fixture manifest
        (pl.root / "tests/fixtures/r6/manifest.json").unlink()
        r = pl.run("E93", "--dev-bin", dev)
        man = pl.read(d, "manifest.json")
        fx = [c for c in man["checks"] if c["step"] == "fixture_manifest"]
        if r.returncode != 0 or man["fixture_set_sha256"] is not None or not fx or "missing" not in fx[0]["detail"]:
            f.append(f"missing fixture manifest not recorded as null: {man['fixture_set_sha256']} {fx}")
    return P.report(NAME, f, "dry run manifest, attempts, deviations, result, evidence copy")


if __name__ == "__main__":
    sys.exit(main())
