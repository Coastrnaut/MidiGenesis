#!/usr/bin/env python3
"""MG-662 (R6-061) executable-level checks of the studio command family (standard library only, `python -I`).

  studio_cli_check.py core          --ws EXE --core EXE --song FILE --schema FILE --work DIR
  studio_cli_check.py deterministic --ws EXE --core EXE --song FILE --schema FILE --work DIR --transcript FILE
  studio_cli_check.py parity        --ws EXE --core EXE --song FILE --schema FILE --work DIR

Prints "studio_cli_check: OK <mode>" on success; any failed expectation prints the reason and exits 1.
Offline: runs only the two product executables.
"""
import argparse
import hashlib
import json
import shutil
import subprocess
import sys
from pathlib import Path

CLOCK = "2026-01-01T00:00:00Z"


class Fail(Exception):
    pass


def expect(cond, msg):
    if not cond:
        raise Fail(msg)


def run(exe, *args, stdin=None):
    p = subprocess.run([str(exe), *map(str, args)], input=stdin, capture_output=True, timeout=300)
    return p.returncode, p.stdout, p.stderr


def type_ok(v, t):
    return {"object": isinstance(v, dict), "array": isinstance(v, list), "string": isinstance(v, str),
            "boolean": isinstance(v, bool), "null": v is None,
            "integer": isinstance(v, int) and not isinstance(v, bool)}.get(t, False)


def validate(v, schema, at="$"):
    if "const" in schema:
        expect(v == schema["const"], f"{at}: const mismatch")
    if "type" in schema:
        types = schema["type"] if isinstance(schema["type"], list) else [schema["type"]]
        expect(any(type_ok(v, t) for t in types), f"{at}: wrong type")
    if "enum" in schema:
        expect(v in schema["enum"], f"{at}: not in enum")
    if isinstance(v, dict):
        for k in schema.get("required", []):
            expect(k in v, f"{at}: missing {k}")
        props = schema.get("properties", {})
        for k, sub in v.items():
            if k in props:
                validate(sub, props[k], f"{at}.{k}")
            else:
                expect(schema.get("additionalProperties", True) is not False, f"{at}: unexpected key {k}")
    if isinstance(v, list) and "items" in schema:
        for i, item in enumerate(v):
            validate(item, schema["items"], f"{at}[{i}]")


def envelope(out, schema):
    text = out.decode("utf-8")
    expect(text.endswith("\n}\n"), "stdout must be one JSON document with one trailing newline")
    doc = json.loads(text)
    validate(doc, schema)
    expect(doc["ok"] == ("result" in doc) and doc["ok"] != ("error" in doc), "ok/result/error exclusivity")
    return doc


def tree_hashes(root):
    return {str(p.relative_to(root)): hashlib.sha256(p.read_bytes()).hexdigest()
            for p in sorted(Path(root).rglob("*")) if p.is_file()}


def fresh(work, name):
    d = Path(work) / name
    shutil.rmtree(d, ignore_errors=True)
    d.mkdir(parents=True)
    return d


def mode_core(a, schema):
    work = fresh(a.work, "core")
    proj = work / "Song"
    code, out, err = run(a.ws, "create", proj, "--title", "Studio check")
    expect(code == 0, f"create failed: {err!r}")
    # info / snapshot / do on the persistent project
    code, out, err = run(a.ws, "studio", "info", "--project", proj, "--json")
    expect(code == 0, f"info exit {code}: {err!r}")
    info = envelope(out, schema)
    head = info["revision"]
    expect(info["result"]["head"]["branch"] == "main" and isinstance(head, str), "info head")
    code, out, err = run(a.ws, "studio", "snapshot", "--project", proj, "--json")
    expect(code == 0, f"snapshot exit {code}: {err!r}")
    envelope(out, schema)
    # dry run of a write command: every project file keeps its sha256
    params = '{"name":"try","kind":"draft","from":"main"}'
    before = tree_hashes(proj)
    code, out, err = run(a.ws, "studio", "do", "branch.create", "--project", proj, "--params", params, "--dry-run", "--json")
    expect(code == 0, f"dry run exit {code}: {err!r}")
    dry = envelope(out, schema)
    expect(dry["dry_run"] is True and dry["result"]["name"] == "try", "dry run result")
    after = tree_hashes(proj)
    expect(before == after, f"dry run changed project files: {sorted(set(before.items()) ^ set(after.items()))}")
    # the branch does not exist after the dry run; the real run creates it with the same exit code
    code, out, err = run(a.ws, "studio", "do", "branch.list", "--project", proj, "--json")
    expect(code == 0 and all(b["name"] != "try" for b in envelope(out, schema)["result"]["branches"]), "dry run persisted a branch")
    code, out, err = run(a.ws, "studio", "do", "branch.create", "--project", proj, "--params", params, "--json")
    expect(code == 0, f"real run exit {code}: {err!r}")
    real = envelope(out, schema)
    expect(real["dry_run"] is False and real["result"]["name"] == "try", "real run result")
    code, out, err = run(a.ws, "studio", "do", "branch.list", "--project", proj, "--json")
    expect(any(b["name"] == "try" for b in envelope(out, schema)["result"]["branches"]), "real run did not create the branch")
    # dry run of the same (now duplicate) command gives the real run's refusal code
    code_dry, out_dry, _ = run(a.ws, "studio", "do", "branch.create", "--project", proj, "--params", params, "--dry-run", "--json")
    code_real, out_real, _ = run(a.ws, "studio", "do", "branch.create", "--project", proj, "--params", params, "--json")
    expect(code_dry == code_real and code_real != 0, f"dry/real refusal codes differ: {code_dry} vs {code_real}")
    expect(envelope(out_dry, schema)["error"]["code"] == envelope(out_real, schema)["error"]["code"], "dry/real error codes differ")
    # stale base revision: 7, nothing written
    before = tree_hashes(proj)
    code, out, err = run(a.ws, "studio", "info", "--project", proj, "--base-revision", "rev_00000000000000000000000000", "--json")
    expect(code == 7 and envelope(out, schema)["error"]["code"] == "ws.service.stale", f"stale base revision exit {code}")
    code, out, err = run(a.ws, "studio", "info", "--project", proj, "--base-revision", head, "--json")
    expect(code == 0, "matching base revision refused")
    # Read commands open SQLite read-only: the database and lock files keep their bytes (the -wal/-shm companion files
    # are SQLite's own and may change, docs/guides/workspace-cli.md "Safety rules").
    after = tree_hashes(proj)
    for k in ("workspace.sqlite", "workspace.lock"):
        expect(before.get(k) == after.get(k), f"read commands changed {k}")
    # existing output: 7, file unchanged; output inside the project: 7
    existing = work / "exists.mid"
    existing.write_bytes(b"keep")
    code, out, err = run(a.ws, "studio", "snapshot", "--project", proj, "--out", existing, "--json")
    expect(code == 7 and envelope(out, schema)["error"]["code"] == "studio.output.exists" and existing.read_bytes() == b"keep",
           "existing output not refused")
    code, out, err = run(a.ws, "studio", "snapshot", "--project", proj, "--out", proj / "inside.mid", "--json")
    expect(code == 7 and envelope(out, schema)["error"]["code"] == "studio.output.inside_project", "output inside project not refused")
    # unknown command 2, not a workspace 3, Qt-free host refuses --project with 7
    code, out, err = run(a.ws, "studio", "nope", "--project", proj, "--json")
    expect(code == 2 and envelope(out, schema)["error"]["code"] == "studio.usage.unknown_command", "unknown command")
    code, out, err = run(a.ws, "studio", "info", "--project", work / "missing", "--json")
    expect(code == 3, f"missing project exit {code}")
    code, out, err = run(a.core, "studio", "info", "--project", proj, "--json")
    expect(code == 7 and envelope(out, schema)["error"]["code"] == "studio.host.no_persistent_store", "core host --project")
    print("studio_cli_check: OK core")


def mode_deterministic(a, schema):
    work = fresh(a.work, "deterministic")
    lines = [f"# cli.r6_studio_deterministic transcript (MG-662); clock {CLOCK}, seed 7, song {Path(a.song).name}"]
    for host, exe in (("midigenesis_ws", a.ws), ("midigenesis_studio_core", a.core)):
        runs = []
        for i in (1, 2):
            d = work / host / f"run{i}"
            d.mkdir(parents=True)
            outs = []
            for args in (("info",), ("snapshot", "--out", d / "score.json"), ("snapshot", "--out", d / "song.mid"),
                         ("do", "branch.create", "--params", '{"name":"alt","kind":"alternative","from":"main"}'),
                         ("do", "history.list", "--params", '{"branch":"main","limit":5}')):
                code, out, err = run(exe, "studio", *args, "--input", a.song, "--json", "--clock", CLOCK, "--seed", "7")
                expect(code == 0, f"{host} {args[0]} exit {code}: {err!r}")
                envelope(out, schema)
                outs.append(out)
            runs.append((outs, (d / "score.json").read_bytes(), (d / "song.mid").read_bytes()))
        (o1, j1, m1), (o2, j2, m2) = runs
        for k, (x, y) in enumerate(zip(o1, o2)):
            expect(x == y, f"{host}: stdout of step {k} differs between two identical runs")
        expect(j1 == j2, f"{host}: score JSON differs between two identical runs")
        expect(m1 == m2, f"{host}: SMF differs between two identical runs")
        expect(b"createdAt" in o1[0] and CLOCK.encode()[:19] in o1[0], f"{host}: timestamps are not taken from --clock")
        lines.append(f"{host}: 2 runs x 5 commands, stdout sha256 " +
                     hashlib.sha256(b"".join(o1)).hexdigest() + f", score.json sha256 {hashlib.sha256(j1).hexdigest()}, "
                     f"song.mid sha256 {hashlib.sha256(m1).hexdigest()}: identical")
    # Two read runs on one persistent project are identical too.
    proj = work / "Song"
    expect(run(a.ws, "create", proj, "--title", "Det")[0] == 0, "create failed")
    r1 = run(a.ws, "studio", "info", "--project", proj, "--json")
    r2 = run(a.ws, "studio", "info", "--project", proj, "--json")
    expect(r1[0] == 0 and r1[1] == r2[1], "two read runs on one project differ")
    lines.append("midigenesis_ws --project: 2 info runs identical")
    # Invalid --clock and --seed: usage 2, nothing written.
    for bad in (("--clock", "yesterday"), ("--clock", "2026-01-01T00:00:00+01:00"), ("--seed", "-1"), ("--seed", "x7")):
        out_file = work / "bad.json"
        code, out, err = run(a.core, "studio", "snapshot", "--input", a.song, "--out", out_file, "--json", *bad)
        expect(code == 2 and not out_file.exists(), f"invalid {bad} not refused with 2")
        expect(envelope(out, schema)["error"]["code"].startswith("studio.usage."), f"invalid {bad} code")
    lines.append("invalid --clock/--seed: exit 2, nothing written (4 cases)")
    Path(a.transcript).write_text("\n".join(lines) + "\n", encoding="utf-8")
    print("studio_cli_check: OK deterministic")


def mode_parity(a, schema):
    work = fresh(a.work, "parity")
    outs = {}
    for host, exe in (("ws", a.ws), ("core", a.core)):
        target = work / f"{host}.mid"
        code, out, err = run(exe, "studio", "snapshot", "--input", a.song, "--out", target, "--json", "--clock", CLOCK, "--seed", "11")
        expect(code == 0, f"{host} realise exit {code}: {err!r}")
        envelope(out, schema)
        outs[host] = (out, target.read_bytes())
    expect(outs["ws"][0] == outs["core"][0], "stdout of the realise command differs between the two hosts")
    expect(outs["ws"][1] == outs["core"][1], "SMF of the realise command differs between the two hosts")
    expect(outs["ws"][1][:4] == b"MThd", "the realised file is not an SMF")
    # Text mode output is identical too.
    t1 = run(a.ws, "studio", "info", "--input", a.song, "--clock", CLOCK, "--seed", "11")
    t2 = run(a.core, "studio", "info", "--input", a.song, "--clock", CLOCK, "--seed", "11")
    expect(t1[0] == 0 and t1[1] == t2[1], "text output differs between the two hosts")
    # --version --json: the R6-003 fields through the same helper.
    c1, v1, _ = run(a.core, "--version", "--json")
    c2, v2, _ = run(a.ws, "--version", "--json")
    expect(c1 == 0 and c2 == 0, "--version --json failed")
    obj = json.loads(v1)
    for k in ("compiler", "fpMode", "buildType", "engineVersion", "sourceCommit", "qt"):
        expect(k in obj, f"--version --json lacks {k}")
    expect(v1 == v2, "midigenesis_studio_core and midigenesis_ws print different build provenance")
    print("studio_cli_check: OK parity")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("mode", choices=["core", "deterministic", "parity"])
    ap.add_argument("--ws", required=True)
    ap.add_argument("--core", required=True)
    ap.add_argument("--song", required=True)
    ap.add_argument("--schema", required=True)
    ap.add_argument("--work", required=True)
    ap.add_argument("--transcript")
    a = ap.parse_args()
    schema = json.loads(Path(a.schema).read_text(encoding="utf-8"))
    try:
        {"core": mode_core, "deterministic": mode_deterministic, "parity": mode_parity}[a.mode](a, schema)
    except (Fail, json.JSONDecodeError, KeyError, subprocess.TimeoutExpired) as e:
        print(f"studio_cli_check: FAIL {a.mode}: {e}")
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
