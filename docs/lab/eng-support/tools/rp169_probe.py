"""RP-169 CLI scriptability probe.

Runs a fixed list of offline commands of the pinned binaries (midigenesis.exe, midigenesis_ws.exe) on temp files
under out/eng-support/rp169/work, and records for each: argv, exit code, whether stdout parses as one JSON
document, and the first stdout/stderr line. Writes out/eng-support/rp169/probe.json.

Offline only: no provider flag is ever passed, no network command exists in the list. Run with `python -I`.
Songs (.mid written by a step) are kept in out/experiments/rp169-probe/<run-utc>/songs/ (RP-185); an earlier work
folder is renamed to work.<utc>, never deleted.
Usage: python -I docs/lab/eng-support/tools/rp169_probe.py [--bin DIR] [--qt-bin DIR]
"""
from __future__ import annotations

import argparse
import json
import os
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[4]
sys.path.insert(0, str(ROOT / "docs" / "lab"))
from keep_songs import Songs, command_of, set_aside  # noqa: E402

OUT = ROOT / "out" / "eng-support" / "rp169"
WORK = OUT / "work"
FORBIDDEN = ("--provider", "--claude", "--qwen", "--api", "--endpoint", "--online", "--lmstudio")


def run(env, argv, stdin=None):
    for a in argv:
        if any(a.startswith(f) for f in FORBIDDEN):
            raise SystemExit(f"refusing provider-like flag {a}")
    p = subprocess.run(argv, cwd=WORK, env=env, input=stdin, capture_output=True, text=True, timeout=300)
    out = p.stdout.strip()
    try:
        json.loads(out)
        is_json = bool(out)
    except ValueError:
        is_json = False
    first = lambda s: (s.strip().splitlines() or [""])[0][:200]
    return {"exit": p.returncode, "stdout_json": is_json, "stdout_first": first(p.stdout),
            "stderr_first": first(p.stderr), "stdout": out[:4000]}


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--bin", default=str(ROOT / "build" / "windows-msvc" / "Release"))
    ap.add_argument("--qt-bin", default=r"C:\Qt\6.11.1\msvc2022_64\bin")
    a = ap.parse_args()
    mg = str(Path(a.bin) / "midigenesis.exe")
    ws = str(Path(a.bin) / "midigenesis_ws.exe")
    env = dict(os.environ)
    env["PATH"] = a.qt_bin + os.pathsep + env.get("PATH", "")
    set_aside(WORK)  # keep an earlier run's work folder (RP-185)
    WORK.mkdir(parents=True)
    plan_src = ROOT / "docs" / "lab" / "ep-pilot" / "01_ignition.mgl"
    shutil.copy(plan_src, WORK / "plan.mgl")
    (WORK / "mx").mkdir()
    (WORK / "bad.mgl").write_text("MGL 1\nCOMPOSITION oops\nKEY H major\n", encoding="utf-8")
    (WORK / "req_info.json").write_text(json.dumps(
        {"schema": "mg.workspace.command/1", "command": "workspace.info", "params": {}}), encoding="utf-8")
    (WORK / "req_branches.json").write_text(json.dumps(
        {"schema": "mg.workspace.command/1", "command": "branch.list", "params": {}}), encoding="utf-8")
    for fname, cmd, params in (
            ("req_branch_create.json", "branch.create", {"name": "draft-rp169", "kind": "draft", "from": "main"}),
            ("req_snapshot.json", "snapshot.read", {"branch": "main"}),
            ("req_stale_commit.json", "change.commit",
             {"branch": "main", "base": "tok_stale", "kind": "manual_edit", "reason": "rp169 stale-base probe"})):
        (WORK / fname).write_text(json.dumps({"schema": "mg.workspace.command/1", "command": cmd, "params": params}),
                                  encoding="utf-8")
    (WORK / "req_ckpt.json").write_text(json.dumps(
        {"schema": "mg.workspace.command/1", "command": "checkpoint.latest", "params": {"branch": "main"}}),
        encoding="utf-8")

    steps = [
        ("version", [mg, "--version"]),
        ("version_json", [mg, "--version", "--json"]),
        ("ws_version_json", [ws, "--version", "--json"]),
        ("presets", [mg, "presets"]),
        ("catalog", [mg, "catalog"]),
        ("strategies", [mg, "strategies", "--search", "bass"]),
        ("generate_preset", [mg, "generate", "--preset", "progressive_trance", "--seed", "7", "--out", "g.mid", "--project", "g.mgproj"]),
        ("generate_prompt", [mg, "generate", "--prompt", "a calm waltz in D minor at 90 bpm", "--seed", "7", "--out", "p.mid", "--project", "p.mgproj"]),
        ("generate_repeat", [mg, "generate", "--preset", "progressive_trance", "--seed", "7", "--out", "g2.mid"]),
        ("validate_mid", [mg, "validate", "g.mid"]),
        ("analyze_mid", [mg, "analyze", "g.mid"]),
        ("analyze_mgproj", [mg, "analyze", "g.mgproj"]),
        ("analyze_json_flag", [mg, "analyze", "g.mid", "--json"]),
        ("midi_export", [mg, "midi-export", "g.mgproj", "--dir", "mx"]),
        ("export_noaudio", [mg, "export", "g.mgproj", "--dir", "ex", "--no-audio"]),
        ("reproduce", [mg, "reproduce", "ex/Untitled/generation_settings.json"]),
        ("mgl_validate_bad", [mg, "mgl", "validate", "bad.mgl"]),
        ("mgl_validate", [mg, "mgl", "validate", "plan.mgl"]),
        ("mgl_format_json", [mg, "mgl", "format", "plan.mgl", "--json"]),
        ("mgl_inspect", [mg, "mgl", "inspect", "plan.mgl"]),
        ("mgl_compile", [mg, "mgl", "compile", "plan.mgl", "--out", "c.mid", "--seed", "3", "--project", "c.mgproj", "--source-map", "c.map.json"]),
        ("mgl_compile_repeat", [mg, "mgl", "compile", "plan.mgl", "--out", "c2.mid", "--seed", "3"]),
        ("mgl_decompile_json", [mg, "mgl", "decompile", "c.mgproj", "--json"]),
        ("mgl_revision", [mg, "mgl", "revision", "plan.mgl", "c.mgproj"]),
        ("mgl_schema", [mg, "mgl", "schema", "--out", "schema.json"]),
        ("mgl_coverage", [mg, "mgl", "coverage", "--out", "cov.txt"]),
        ("mgl_fuzz", [mg, "mgl", "fuzz", "--seed", "1", "--iterations", "20", "plan.mgl"]),
        ("ws_create", [ws, "create", "wsA", "--title", "rp169", "--json"]),
        ("ws_info", [ws, "info", "wsA", "--json"]),
        ("ws_history", [ws, "history", "wsA", "--json"]),
        ("ws_validate", [ws, "validate", "wsA", "--json"]),
        ("ws_health", [ws, "health", "wsA", "--json"]),
        ("ws_import_mgl", [ws, "import", "plan.mgl", "--into", "wsB", "--seed", "3", "--json"]),
        ("ws_export_mid", [ws, "export", "wsB", "--out", "wsB.mid", "--format", "mid", "--json"]),
        ("ws_export_json", [ws, "export", "wsB", "--out", "wsB.json", "--format", "json", "--json"]),
        ("ws_command_info", [ws, "command", "wsB", "--request", "req_info.json"]),
        ("ws_command_branches", [ws, "command", "wsB", "--request", "req_branches.json"]),
        ("ws_command_ckpt", [ws, "command", "wsB", "--request", "req_ckpt.json"]),
        ("ws_command_branch_create", [ws, "command", "wsB", "--request", "req_branch_create.json"]),
        ("ws_command_snapshot", [ws, "command", "wsB", "--request", "req_snapshot.json"]),
        ("ws_command_stale_commit", [ws, "command", "wsB", "--request", "req_stale_commit.json"]),
        ("ws_import_midi", [ws, "import", "g.mid", "--into", "wsC", "--json"]),
        ("ws_studio", [ws, "studio", "--help"]),
        ("ws_album", [ws, "album"]),
        ("mg_judge", [mg, "judge"]),
        ("mg_listen", [mg, "listen"]),
        ("mg_registers", [mg, "mgl", "registers", "plan.mgl"]),
    ]
    results = []
    songs = Songs("rp169-probe")
    for name, argv in steps:
        r = run(env, argv)
        r["name"] = name
        r["argv"] = ["midigenesis.exe" if x == mg else "midigenesis_ws.exe" if x == ws else x for x in argv]
        results.append(r)
        opt = dict(zip(argv, argv[1:]))
        if opt.get("--out", "").endswith(".mid"):  # keep the song with its .mgl/.mgproj (RP-185)
            sources = [WORK / x for x in argv[2:] if x.endswith((".mgl", ".mgproj"))]
            songs.keep(WORK / opt["--out"], "probe", name, opt.get("--seed", "na"), command=command_of(argv),
                       sources=sources)
        print(f"{name:22s} exit={r['exit']:3d} json={r['stdout_json']!s:5s} {r['stdout_first'] or r['stderr_first']}")
    # determinism checks on bytes
    det = {}
    for x, y in (("g.mid", "g2.mid"), ("c.mid", "c2.mid")):
        px, py = WORK / x, WORK / y
        det[f"{x}=={y}"] = px.exists() and py.exists() and px.read_bytes() == py.read_bytes()
    doc = {"pin_binaries": a.bin, "steps": results, "byte_identity": det}
    (OUT / "probe.json").write_text(json.dumps(doc, indent=2), encoding="utf-8")
    print("byte_identity", det)
    return 0


if __name__ == "__main__":
    sys.exit(main())
