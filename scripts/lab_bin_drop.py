"""Research binary drop (build proposal B5).

After each merge to main the lead publishes the research-facing executables from the Release build tree to
out/lab-bin/<short-sha>/ (out/ is gitignored) so research sessions run a known, hashed build instead of probing
worktrees or fighting locked and stale executables:

    python -I scripts/lab_bin_drop.py

The drop holds midigenesis, midigenesis_ws, midigenesis_mcp and mg_qt_tests, the Qt runtime they need (windeployqt
with --no-translations --no-compiler-runtime, or an env.cmd/env.ps1 that puts the Qt bin directory on PATH when
windeployqt is unavailable or fails), the non-Qt DLLs they import from the build directory, and manifest.json (commit,
dirty flag excluding docs/lab/, preset, UTC time, sha256 of every exe and DLL, and the captured catalog/strategies
output). out/lab-bin/LATEST.txt names the newest drop (no symlinks).

Files are copied, never moved, so a running executable in build/ is not disturbed. The drop is staged in a temporary
directory and renamed into place. The script refuses (exit 2) when an executable is missing or older than HEAD's
commit time, unless --allow-stale. --dry-run prints the plan and writes nothing.
"""
from __future__ import annotations

import argparse
import datetime as _dt
import hashlib
import json
import os
import re
import shutil
import struct
import subprocess
import sys
import time
from pathlib import Path

EXES = ("midigenesis", "midigenesis_ws", "midigenesis_mcp", "mg_qt_tests")
# (executable, arguments) whose stdout is recorded in the manifest. midigenesis_ws and mg_qt_tests have no catalog
# command; the MCP server prints its tool catalog with --print-catalog (MG-200).
CAPTURES = (
    ("midigenesis", ("catalog",)),
    ("midigenesis", ("strategies",)),
    ("midigenesis_mcp", ("--print-catalog",)),
)
DIRTY_EXCLUDE = ("docs/lab/",)
DROP_NAME = re.compile(r"^[0-9a-f]{7,40}$")
EXIT_REFUSED = 2


class Refused(Exception):
    pass


# --------------------------------------------------------------------------------------------------------------- git
def git(repo: Path, *args: str) -> str:
    r = subprocess.run(["git", "-C", str(repo), *args], capture_output=True, text=True, timeout=60)
    if r.returncode != 0:
        raise RuntimeError(f"git {' '.join(args)} failed: {r.stderr.strip()}")
    return r.stdout


def porcelain_paths(text: str) -> list[str]:
    """Paths named by `git status --porcelain=v1` lines (both sides of a rename)."""
    paths = []
    for line in text.splitlines():
        if len(line) < 4:
            continue
        for part in line[3:].split(" -> "):
            part = part.strip()
            if len(part) >= 2 and part[0] == '"' and part[-1] == '"':
                part = part[1:-1]
            paths.append(part)
    return paths


def dirty_paths(repo: Path) -> list[str]:
    paths = porcelain_paths(git(repo, "status", "--porcelain=v1"))
    return [p for p in paths if not any(p.replace("\\", "/").startswith(x) for x in DIRTY_EXCLUDE)]


# ----------------------------------------------------------------------------------------------------- PE imports
def pe_imports(path: Path) -> list[str] | None:
    """DLL names a PE file imports (normal and delay-load), or None when the file is not a readable PE image."""
    try:
        data = path.read_bytes()
        if data[:2] != b"MZ":
            return None
        pe = struct.unpack_from("<I", data, 0x3C)[0]
        if data[pe:pe + 4] != b"PE\0\0":
            return None
        coff = pe + 4
        nsec = struct.unpack_from("<H", data, coff + 2)[0]
        opt_size = struct.unpack_from("<H", data, coff + 16)[0]
        opt = coff + 20
        magic = struct.unpack_from("<H", data, opt)[0]
        dd = opt + (112 if magic == 0x20B else 96)
        sections = []
        for i in range(nsec):
            s = opt + opt_size + 40 * i
            vsize, va, rawsize, rawptr = struct.unpack_from("<IIII", data, s + 8)
            sections.append((va, max(vsize, rawsize), rawptr))

        def off(rva: int) -> int | None:
            for va, size, raw in sections:
                if va <= rva < va + size:
                    return rva - va + raw
            return None

        def cstr(rva: int) -> str | None:
            o = off(rva)
            if o is None:
                return None
            end = data.index(b"\0", o)
            return data[o:end].decode("ascii", "replace")

        names: list[str] = []
        imp_rva = struct.unpack_from("<I", data, dd + 8 * 1)[0]
        o = off(imp_rva) if imp_rva else None
        while o is not None and o + 20 <= len(data):
            desc = data[o:o + 20]
            if desc == b"\0" * 20:
                break
            n = cstr(struct.unpack_from("<I", desc, 12)[0])
            if n:
                names.append(n)
            o += 20
        dl_rva = struct.unpack_from("<I", data, dd + 8 * 13)[0]
        o = off(dl_rva) if dl_rva else None
        while o is not None and o + 32 <= len(data):
            attrs, name_rva = struct.unpack_from("<II", data, o)
            if data[o:o + 32] == b"\0" * 32:
                break
            if attrs & 1:  # RVA-based descriptor (all modern linkers)
                n = cstr(name_rva)
                if n:
                    names.append(n)
            o += 32
        return names
    except (OSError, struct.error, ValueError, IndexError):
        return None


def is_qt_dll(name: str) -> bool:
    return name.lower().startswith("qt6")


def build_dlls_needed(build_dir: Path, exes: list[Path]) -> tuple[list[Path], bool]:
    """Non-Qt DLLs from the build directory that the executables import (transitively). When an executable cannot be
    parsed, every non-Qt DLL in the build directory is taken (conservative). Returns (dlls, qt_needed)."""
    local = {p.name.lower(): p for p in build_dir.glob("*.dll") if not is_qt_dll(p.name)}
    chosen: dict[str, Path] = {}
    qt_needed = False
    todo = list(exes)
    seen: set[str] = set()
    while todo:
        f = todo.pop()
        if f.name.lower() in seen:
            continue
        seen.add(f.name.lower())
        imports = pe_imports(f)
        if imports is None:
            chosen.update(local)
            qt_needed = True
            continue
        for n in imports:
            if is_qt_dll(n):
                qt_needed = True
            elif n.lower() in local and n.lower() not in chosen:
                chosen[n.lower()] = local[n.lower()]
                todo.append(local[n.lower()])
    return sorted(chosen.values(), key=lambda p: p.name.lower()), qt_needed


def qt_importers(exes: list[Path]) -> list[Path]:
    out = []
    for e in exes:
        imp = pe_imports(e)
        if imp is None or any(is_qt_dll(n) for n in imp):
            out.append(e)
    return out


# ------------------------------------------------------------------------------------------------------------ Qt kit
def find_qt_bin(build_dir: Path, explicit: str | None) -> Path | None:
    if explicit:
        p = Path(explicit)
        return p if p.is_dir() else None
    for cache in (build_dir.parent / "CMakeCache.txt", build_dir / "CMakeCache.txt"):
        if not cache.is_file():
            continue
        for line in cache.read_text(encoding="utf-8", errors="replace").splitlines():
            if line.startswith("Qt6_DIR:"):
                qt6_dir = Path(line.split("=", 1)[1].strip())
                cand = (qt6_dir / ".." / ".." / ".." / "bin").resolve()
                if cand.is_dir():
                    return cand
    return None


def write_env_scripts(stage: Path, qt_bin: Path | None) -> list[str]:
    if qt_bin is None:
        return []
    plugins = (qt_bin.parent / "plugins")
    (stage / "env.cmd").write_text(
        "@rem Puts the Qt runtime on PATH for this lab-bin drop (windeployqt was not used).\r\n"
        f'@set "PATH=%~dp0;{qt_bin};%PATH%"\r\n@set "QT_PLUGIN_PATH={plugins}"\r\n', encoding="utf-8")
    (stage / "env.ps1").write_text(
        "# Puts the Qt runtime on PATH for this lab-bin drop (windeployqt was not used). Dot-source it.\n"
        f'$env:PATH = "$PSScriptRoot;{qt_bin};$env:PATH"\n$env:QT_PLUGIN_PATH = "{plugins}"\n', encoding="utf-8")
    return ["env.cmd", "env.ps1"]


def deploy_qt(stage: Path, staged_exes: list[Path], qt_bin: Path | None, use_windeployqt: bool, timeout: float) -> dict:
    targets = qt_importers(staged_exes)
    if not targets:
        return {"method": "not-needed"}
    info: dict = {"qt_bin": str(qt_bin) if qt_bin else None, "targets": [t.name for t in targets]}
    tool = qt_bin / "windeployqt.exe" if qt_bin else None
    if use_windeployqt and tool is not None and tool.is_file():
        cmd = [str(tool), "--no-translations", "--no-compiler-runtime", *[str(t) for t in targets]]
        try:
            r = subprocess.run(cmd, cwd=stage, capture_output=True, text=True, timeout=timeout)
            if r.returncode == 0:
                info["method"] = "windeployqt"
                return info
            info["windeployqt_error"] = f"exit {r.returncode}: {(r.stderr or r.stdout).strip()[-2000:]}"
        except (OSError, subprocess.TimeoutExpired) as e:
            info["windeployqt_error"] = str(e)
    elif use_windeployqt:
        info["windeployqt_error"] = "windeployqt.exe not found" + ("" if qt_bin else " (Qt bin directory unknown)")
    else:
        info["windeployqt_error"] = "disabled (--no-windeployqt)"
    info["env_scripts"] = write_env_scripts(stage, qt_bin)
    info["method"] = "env-script" if info["env_scripts"] else "none"
    return info


# ----------------------------------------------------------------------------------------------------------- helpers
def sha256(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def hash_binaries(stage: Path) -> dict[str, str]:
    out = {}
    for p in sorted(stage.rglob("*")):
        if p.is_file() and p.suffix.lower() in (".exe", ".dll"):
            out[p.relative_to(stage).as_posix()] = sha256(p)
    return out


def capture(stage: Path, qt_bin: Path | None, deploy_method: str, timeout: float) -> dict:
    env = dict(os.environ)
    path = [str(stage)]
    if deploy_method != "windeployqt" and qt_bin is not None:
        path.append(str(qt_bin))
        env["QT_PLUGIN_PATH"] = str(qt_bin.parent / "plugins")
    env["PATH"] = os.pathsep.join(path + [env.get("PATH", "")])
    env["QT_QPA_PLATFORM"] = "offscreen"
    result = {}
    for exe, args in CAPTURES:
        key = " ".join((exe, *args))
        f = stage / (exe + ".exe")
        if not f.is_file():
            f = stage / exe
        # Never start a file that is not a Windows PE image: Windows answers a non-PE ".exe" with a modal
        # "Unsupported 16-Bit Application" dialog on the desktop and the run hangs until the timeout.
        try:
            with open(f, "rb") as fh:
                is_pe = fh.read(2) == b"MZ"
        except OSError as e:
            result[key] = {"status": "unavailable", "error": str(e)}
            continue
        if not is_pe:
            result[key] = {"status": "unavailable", "error": "not a Windows executable (no MZ header); not started"}
            continue
        try:
            r = subprocess.run([str(f), *args], cwd=stage, env=env, capture_output=True, timeout=timeout,
                               stdin=subprocess.DEVNULL)
            if r.returncode == 0:
                result[key] = {"status": "ok", "stdout": r.stdout.decode("utf-8", "replace")}
            else:
                err = (r.stderr or r.stdout).decode("utf-8", "replace").strip()[-2000:]
                result[key] = {"status": "unavailable", "error": f"exit {r.returncode}: {err}"}
        except subprocess.TimeoutExpired:
            result[key] = {"status": "unavailable", "error": f"timeout after {timeout:g} s"}
        except OSError as e:
            result[key] = {"status": "unavailable", "error": str(e)}
    return result


def exe_path(build_dir: Path, name: str) -> Path:
    win = build_dir / (name + ".exe")
    return win if win.exists() or os.name == "nt" else build_dir / name


def existing_drops(out: Path) -> list[tuple[str, Path]]:
    drops = []
    if not out.is_dir():
        return drops
    for d in out.iterdir():
        if d.is_dir() and DROP_NAME.match(d.name) and (d / "manifest.json").is_file():
            try:
                created = json.loads((d / "manifest.json").read_text(encoding="utf-8")).get("created_utc", "")
            except (OSError, ValueError):
                created = ""
            drops.append((created, d))
    drops.sort(key=lambda t: (t[0], t[1].name))
    return drops


def prune_plan(out: Path, current: str, keep: int) -> list[Path]:
    others = [d for _, d in existing_drops(out) if d.name != current]
    budget = max(keep - 1, 0)  # the current drop always counts as one kept drop
    return others[:len(others) - budget] if len(others) > budget else []


def replace_dir(src: Path, dst: Path) -> None:
    old = None
    if dst.exists():
        old = dst.with_name(f".old-{dst.name}-{os.getpid()}")
        os.replace(dst, old)
    for attempt in range(10):  # antivirus may hold a just-run executable briefly
        try:
            os.replace(src, dst)
            break
        except PermissionError:
            if attempt == 9:
                if old is not None:
                    os.replace(old, dst)
                raise
            time.sleep(0.5)
    if old is not None:
        shutil.rmtree(old, ignore_errors=True)


def write_atomic(path: Path, text: str) -> None:
    tmp = path.with_name(f".{path.name}.{os.getpid()}.tmp")
    tmp.write_text(text, encoding="utf-8")
    os.replace(tmp, path)


# -------------------------------------------------------------------------------------------------------------- main
def main(argv: list[str] | None = None) -> int:
    root = Path(__file__).resolve().parents[1]
    ap = argparse.ArgumentParser(description="Publish the research binary drop to out/lab-bin/<short-sha>/.")
    ap.add_argument("--repo", default=str(root), help="git checkout the build belongs to (default: this repository)")
    ap.add_argument("--build-dir", default=None, help="default: <repo>/build/windows-msvc/Release")
    ap.add_argument("--out", default=None, help="default: <repo>/out/lab-bin")
    ap.add_argument("--keep", type=int, default=10, help="drops to keep including the new one (default 10)")
    ap.add_argument("--dry-run", action="store_true", help="print the plan, write nothing")
    ap.add_argument("--allow-stale", action="store_true", help="publish even if an exe is older than HEAD's commit")
    ap.add_argument("--preset", default="windows-msvc-release", help="build preset recorded in the manifest")
    ap.add_argument("--qt-bin", default=None, help="Qt bin directory (default: from the build tree's CMakeCache.txt)")
    ap.add_argument("--no-windeployqt", action="store_true", help="always use the env-script fallback")
    ap.add_argument("--timeout", type=float, default=60.0, help="seconds per captured command (default 60)")
    a = ap.parse_args(argv)

    repo = Path(a.repo).resolve()
    build_dir = Path(a.build_dir).resolve() if a.build_dir else repo / "build" / "windows-msvc" / "Release"
    out = Path(a.out).resolve() if a.out else repo / "out" / "lab-bin"
    try:
        sha = git(repo, "rev-parse", "HEAD").strip()
        short = git(repo, "rev-parse", "--short", "HEAD").strip()
        commit_time = int(git(repo, "log", "-1", "--format=%ct", "HEAD").strip())
        dirty = dirty_paths(repo)

        exes = [exe_path(build_dir, n) for n in EXES]
        missing = [p.name for p in exes if not p.is_file()]
        if missing:
            raise Refused(f"missing executables in {build_dir}: {', '.join(missing)}")
        stale = [p.name for p in exes if p.stat().st_mtime < commit_time]
        if stale and not a.allow_stale:
            raise Refused(f"stale executables (older than HEAD {short} commit time): {', '.join(stale)}; "
                          "rebuild Release or pass --allow-stale")
        dlls, qt_needed = build_dlls_needed(build_dir, exes)
        qt_bin = find_qt_bin(build_dir, a.qt_bin)
        target = out / short
        prune = prune_plan(out, short, a.keep)

        if a.dry_run:
            print("lab_bin_drop: dry run (nothing written)")
            print(f"commit {sha} short {short} dirty={str(bool(dirty)).lower()} ({len(dirty)} paths outside docs/lab/)")
            print(f"build dir {build_dir} preset {a.preset}")
            for p in exes:
                ts = _dt.datetime.fromtimestamp(p.stat().st_mtime, _dt.timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ")
                print(f"  exe {p.name} {p.stat().st_size} bytes mtime {ts}{' STALE' if p.name in stale else ''}")
            for p in dlls:
                print(f"  dll {p.name} {p.stat().st_size} bytes")
            tool = qt_bin / "windeployqt.exe" if qt_bin else None
            method = ("not-needed" if not qt_needed else
                      "windeployqt" if (tool and tool.is_file() and not a.no_windeployqt) else
                      "env-script" if qt_bin else "none")
            print(f"qt bin {qt_bin} deploy {method}")
            print(f"target {target}{' (replaces existing)' if target.exists() else ''}")
            print(f"captures: {', '.join(' '.join((e, *x)) for e, x in CAPTURES)}")
            print(f"LATEST.txt -> {short}")
            print(f"prune {len(prune)}: {', '.join(d.name for d in prune) or '-'}")
            return 0

        out.mkdir(parents=True, exist_ok=True)
        stage = out / f".tmp-{short}-{os.getpid()}"
        if stage.exists():
            shutil.rmtree(stage)
        stage.mkdir()
        try:
            staged = []
            for p in exes:
                shutil.copy2(p, stage / p.name)
                staged.append(stage / p.name)
            for p in dlls:
                shutil.copy2(p, stage / p.name)
            deploy = deploy_qt(stage, staged, qt_bin, not a.no_windeployqt, max(a.timeout, 300.0))
            captures = capture(stage, qt_bin, deploy["method"], a.timeout)
            manifest = {
                "schema": "mg-lab-bin-drop/1",
                "commit": sha,
                "short_sha": short,
                "dirty": bool(dirty),
                "dirty_paths": dirty[:200],
                "dirty_excludes": list(DIRTY_EXCLUDE),
                "build_preset": a.preset,
                "created_utc": _dt.datetime.now(_dt.timezone.utc).strftime("%Y-%m-%dT%H:%M:%S.%fZ"),
                "stale_executables": stale,
                "executables": [p.name for p in staged],
                "build_dlls": [p.name for p in dlls],
                "qt_deploy": deploy,
                "sha256": hash_binaries(stage),
                "captures": captures,
            }
            (stage / "manifest.json").write_text(json.dumps(manifest, indent=1, sort_keys=True) + "\n", encoding="utf-8")
            replace_dir(stage, target)
        finally:
            if stage.exists():
                shutil.rmtree(stage, ignore_errors=True)
        write_atomic(out / "LATEST.txt", short + "\n")
        for d in prune:
            shutil.rmtree(d, ignore_errors=True)
        ok = sum(1 for c in captures.values() if c["status"] == "ok")
        print(f"lab_bin_drop: OK {target} files={len(manifest['sha256'])} deploy={deploy['method']} "
              f"captures={ok}/{len(captures)} dirty={str(bool(dirty)).lower()} pruned={len(prune)}")
        return 0
    except Refused as e:
        print(f"lab_bin_drop: REFUSED {e}", file=sys.stderr)
        return EXIT_REFUSED
    except (RuntimeError, OSError) as e:
        print(f"lab_bin_drop: ERROR {e}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
