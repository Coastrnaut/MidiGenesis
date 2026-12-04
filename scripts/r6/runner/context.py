"""Run context handed to an entry's analysis: entry fields, mode, seeds, the studio CLI caller and the attempt log."""
import hashlib
import json
import os
import subprocess
from pathlib import Path

from . import STUDIO_PROGRAMS
from .build_check import exe


def qt_path_env(bin_dir: Path):
    """PATH with the Qt bin folder appended when the build tree's CMakeCache.txt names Qt6_DIR (slot builds; the
    evidence tree has the Qt runtime deployed beside the binaries)."""
    env = dict(os.environ)
    for cache in (bin_dir.parent / "CMakeCache.txt", bin_dir / "CMakeCache.txt"):
        if cache.is_file():
            for line in cache.read_text(encoding="utf-8", errors="replace").splitlines():
                if line.startswith("Qt6_DIR:"):
                    qt_bin = Path(line.split("=", 1)[1].strip()).parents[2] / "bin"
                    env["PATH"] = env.get("PATH", "") + os.pathsep + str(qt_bin)
                    return env
    return env


class Context:
    def __init__(self, root: Path, entry, mode: str, mock: bool, seeds, out_dir: Path, bin_dirs: dict,
                 fixture_manifest, attempts_path: Path, fallback_active=False, methods_refused=()):
        self.root = root
        self.entry = entry
        self.mode = mode
        self.mock = mock
        self.seeds = list(seeds)
        self.out_dir = out_dir
        self.bin_dirs = bin_dirs              # configuration -> folder (absent when no binaries were given)
        self.fixture_manifest = fixture_manifest
        self.fallback_active = fallback_active
        self.methods_refused = list(methods_refused)
        self._attempts = attempts_path
        self._seq = 0
        self.notes = []
        self.calls = 0
        self.exclusions = 0

    # -- attempt log ---------------------------------------------------------------------------------------------
    def _append(self, rec: dict):
        self._seq += 1
        rec = dict(rec, seq=self._seq)
        with self._attempts.open("ab") as f:
            f.write((json.dumps(rec, sort_keys=True) + "\n").encode("utf-8"))

    def check(self, step: str, status: str, detail: str = ""):
        self._append({"kind": "check", "step": step, "status": status, "detail": detail})

    def exclude(self, unit: str, reason: str):
        self.exclusions += 1
        self._append({"kind": "exclusion", "unit": unit, "reason": reason})

    def log(self, note: str):
        self.notes.append(note)

    def rel(self, value: str) -> str:
        """Paths inside the root are written relative to it (no home-directory path in outputs)."""
        try:
            p = Path(value)
            if p.is_absolute():
                return p.resolve().relative_to(self.root).as_posix()
        except (ValueError, OSError):
            pass
        return value

    # -- studio CLI ----------------------------------------------------------------------------------------------
    def studio(self, config: str, program: str, args, request=None, timeout=300):
        """Run `<program> studio <args> --json` from the configuration's folder; returns (exit code, envelope or None).
        Only the studio CLI programs are allowed (studio CLI only, JSON in and out)."""
        if program not in STUDIO_PROGRAMS:
            raise ValueError(f"program {program!r} is not a studio CLI program")
        folder = self.bin_dirs.get(config)
        if folder is None:
            raise RuntimeError(f"no binaries for configuration {config}")
        cmd = [str(exe(folder, program)), "studio", *[str(a) for a in args]]
        if "--json" not in cmd:
            cmd.append("--json")
        data = None
        if request is not None:
            if "--request" not in cmd:
                cmd += ["--request", "-"]
            data = json.dumps(request, sort_keys=True).encode("utf-8")
        self.calls += 1
        try:
            proc = subprocess.run(cmd, input=data, capture_output=True, timeout=timeout, env=qt_path_env(folder))
            code, stdout = proc.returncode, proc.stdout
        except subprocess.TimeoutExpired:
            code, stdout = None, b""
        envelope = None
        try:
            envelope = json.loads(stdout.decode("utf-8")) if stdout.strip() else None
        except (ValueError, UnicodeDecodeError):
            envelope = None
        err = (envelope or {}).get("error") or {}
        self._append({"kind": "call", "program": program, "config": config,
                      "args": [self.rel(str(a)) for a in args], "exit": code if code is not None else "timeout",
                      "ok": (envelope or {}).get("ok"), "error_code": err.get("code"),
                      "envelope_sha256": hashlib.sha256(stdout).hexdigest() if stdout else None})
        return code, envelope
