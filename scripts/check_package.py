"""MG-123 package verifier (standard library only).

Usage: python -I scripts/check_package.py <install-prefix> [--manifest OUT.json] [--launch [--no-gui]]
       python -I scripts/check_package.py --zip <package.zip> [--manifest OUT.json] [--launch [--no-gui]]

Checks an installed MidiGenesis tree:
  * required executables, Qt runtime DLLs, platform plugin, VC++ runtime, notices and data files exist
  * no SoundFonts, model weights, PDBs or developer-path references are shipped
  * the Qt third-party attribution page (OD-3, owner decision 2026-12-01 "Generate full page") covers every
    shipped Qt DLL and plugin (scripts/qt_attribution.py check)
  * optional --launch runs the installed CLI, workspace CLI, both MCP servers, visualiser host and studio smoke
    tests with a PATH that contains only the install bin directory and System32 (so no developer Qt or toolchain
    directory can be used); --no-gui skips the studio smoke test, which shows a window
Writes a package manifest with SHA-256 for every file. Exit 0 only when every check passes.
"""
import argparse
import hashlib
import json
import os
import subprocess
import sys
import tempfile
import zipfile
from pathlib import Path

REQUIRED = [
    "bin/midigenesis.exe",
    "bin/midigenesis_studio.exe",
    # Owner decision 2026-12-01 ("Add both tools, keep DLLs"): workspace CLI and MCP server ship in the package.
    "bin/midigenesis_ws.exe",
    "bin/midigenesis_mcp.exe",
    # RP-178 F8-04: every program a user guide tells the user to run ships (workspace MCP server, visualiser host).
    "bin/midigenesis_ws_mcp.exe",
    "bin/midigenesis_visualhost.exe",
    "bin/Qt6Core.dll",
    "bin/Qt6Gui.dll",
    "bin/Qt6Widgets.dll",
    "bin/Qt6Multimedia.dll",
    "bin/Qt6Network.dll",
    "bin/Qt6Sql.dll",
    "bin/vcruntime140.dll",
    "bin/msvcp140.dll",
    "bin/extensions/sample_extension/extension.json",
    "bin/extensions/sample_extension/sample_extension.exe",
    "share/midigenesis/LICENSE",
    "share/midigenesis/README.md",
    "share/midigenesis/THIRD_PARTY_NOTICES.md",
    "share/midigenesis/licenses/Qt-LICENSE-LGPL3-GPL3.txt",
    "share/midigenesis/licenses/FFmpeg-LGPL-2.1-or-later.txt",
    "share/midigenesis/licenses/Qt-third-party-attributions.html",
    "share/midigenesis/licenses/GNU-FDL-1.3.txt",
]
# Components excluded after the MG-133 license review (unused by the studio; unreviewed notices).
FORBIDDEN_NAMES = {"opengl32sw.dll", "d3dcompiler_47.dll", "qsqlibase.dll", "qsqlmimer.dll", "qsqloci.dll", "qsqlodbc.dll", "qsqlpsql.dll"}
REQUIRED_GLOBS = ["plugins/platforms/qwindows*.dll", "plugins/sqldrivers/qsqlite*.dll"]
FORBIDDEN_SUFFIXES = {".sf2", ".sf3", ".sfz", ".onnx", ".safetensors", ".gguf", ".pt", ".bin", ".ckpt", ".pdb", ".ilk"}
DEV_MARKERS = [b"C:\\Qt\\", b"C:/Qt/", b"\\Users\\rpanc", b"/Users/rpanc"]
# Clean-PATH launch checks (relative to bin/); the studio smoke test shows a window and is skipped with --no-gui.
LAUNCH_COMMANDS = [
    ["midigenesis.exe", "--version"],
    ["midigenesis.exe", "catalog"],
    ["midigenesis_ws.exe", "--version"],
    ["midigenesis_mcp.exe", "--version"],
    ["midigenesis_ws_mcp.exe", "--version"],
    # The visualiser host has no --version; started without arguments it prints its usage and exits 2, which proves
    # that it and its Qt DLLs load (a missing DLL exits 0xC0000135 instead).
    ["midigenesis_visualhost.exe"],
    ["midigenesis_studio.exe", "--smoke-test"],
]
GUI_COMMANDS = {"midigenesis_studio.exe"}
EXPECTED_EXIT = {"midigenesis_visualhost.exe": 2}
# Config/data files the runtime reads; docs (README, notices) may legitimately mention default install folders.
TEXT_SUFFIXES = {".json", ".conf", ".ini"}


def sha256(p: Path) -> str:
    h = hashlib.sha256()
    with p.open("rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def qt_attribution_problems(root: Path) -> list:
    """OD-3: every shipped Qt DLL and plugin must be covered by the generated attribution page."""
    import importlib.util
    spec = importlib.util.spec_from_file_location("mg_qt_attribution", Path(__file__).resolve().parent / "qt_attribution.py")
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod.check(root)


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("prefix", nargs="?")
    ap.add_argument("--zip")
    ap.add_argument("--manifest")
    ap.add_argument("--launch", action="store_true")
    ap.add_argument("--no-gui", action="store_true")
    a = ap.parse_args()
    tmp = None
    if a.zip:
        tmp = tempfile.TemporaryDirectory(prefix="mg_zipcheck_")
        with zipfile.ZipFile(a.zip) as z:
            for n in z.namelist():
                if n.startswith("/") or ".." in Path(n).parts:
                    print("FAIL: unsafe path in zip:", n)
                    return 1
            z.extractall(tmp.name)
        tops = [p for p in Path(tmp.name).iterdir() if p.is_dir()]
        if len(tops) != 1:
            print("FAIL: zip must contain exactly one top-level directory")
            return 1
        root = tops[0].resolve()
    elif a.prefix:
        root = Path(a.prefix).resolve()
    else:
        ap.error("prefix or --zip required")
    problems = []
    for rel in REQUIRED:
        if not (root / rel).is_file():
            problems.append(f"missing {rel}")
    for g in REQUIRED_GLOBS:
        if not list((root / "bin").glob(g)) and not list(root.glob(g)):
            problems.append(f"missing {g}")
    files = sorted(p for p in root.rglob("*") if p.is_file())
    entries = []
    for p in files:
        rel = p.relative_to(root).as_posix()
        if p.name.lower() in FORBIDDEN_NAMES:
            problems.append(f"excluded component shipped: {rel}")
        if p.suffix.lower() in FORBIDDEN_SUFFIXES:
            problems.append(f"forbidden file shipped: {rel}")
        if p.suffix.lower() in TEXT_SUFFIXES or p.name == "qt.conf":
            data = p.read_bytes()
            for m in DEV_MARKERS:
                if m in data:
                    problems.append(f"developer path {m.decode()} in {rel}")
        entries.append({"path": rel, "bytes": p.stat().st_size, "sha256": sha256(p)})
    problems.extend(qt_attribution_problems(root))
    launches = []
    if a.launch and not problems:
        sysroot = os.environ.get("SystemRoot", r"C:\Windows")
        env = {k: v for k, v in os.environ.items() if k.upper() not in ("QT_QPA_PLATFORM", "PATH", "QTDIR", "QT_PLUGIN_PATH", "QT_QPA_PLATFORM_PLUGIN_PATH", "CMAKE_PREFIX_PATH")}
        env["PATH"] = os.pathsep.join([str(root / "bin"), str(Path(sysroot) / "System32"), sysroot])
        # Use the shipped "windows" platform plugin (what users get); never force a plugin the package lacks.
        env.pop("QT_QPA_PLATFORM", None)
        for exe, *args in LAUNCH_COMMANDS:
            if a.no_gui and exe in GUI_COMMANDS:
                continue
            cmd = [str(root / "bin" / exe), *args]
            r = subprocess.run(cmd, env=env, cwd=str(root), capture_output=True, timeout=120, stdin=subprocess.DEVNULL)
            launches.append({"command": [Path(cmd[0]).name] + cmd[1:], "exit_code": r.returncode})
            if r.returncode != EXPECTED_EXIT.get(exe, 0):
                problems.append(f"{Path(cmd[0]).name} {' '.join(cmd[1:])} exited {r.returncode}: {r.stderr.decode(errors='replace')[:300]}")
    report = {"schema": "midigenesis.package-manifest", "version": 1, "source": a.zip or str(a.prefix), "file_count": len(entries),
              "total_bytes": sum(e["bytes"] for e in entries), "launch_checks": launches,
              "clean_path_launch": bool(a.launch), "gui_launch_skipped": bool(a.launch and a.no_gui), "problems": problems, "files": entries}
    if a.manifest:
        Path(a.manifest).write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    for p in problems:
        print("FAIL:", p)
    print(f"{len(entries)} files, {report['total_bytes']} bytes; launches: {launches}; problems: {len(problems)}")
    return 0 if not problems else 1


if __name__ == "__main__":
    sys.exit(main())
