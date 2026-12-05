#!/usr/bin/env python3
"""RP-173 integrity test: the reconcile and readiness tools have no side effects (MG-643 FR-010, MG-619 FR-016).

Runs the read-only modes of the repository's Python reconcile tools (listed in TOOLS; none since MG-867 retired the
final reconciliation and the Round 5 migration audit) against the live tree, each inside a guard process (this file
with --guard) that:
  * blocks and records every socket connect / name lookup (an audit hook plus socket.socket.connect,
    socket.socket.connect_ex and socket.create_connection patched to raise);
  * blocks and records every child process except read-only git subcommands and the repository's own Python scripts,
    which are re-run inside the same guard (so their children are guarded too);
  * records every file opened for writing, removed, renamed or created outside the system temp directory.
The Round 5 handoff check (`mg_repo_check round5-handoff`, live check and --self-test; MG-851) and the release readiness
gate (`mg_repo_check release-readiness verify` and `check`; MG-857) are native programs the guard cannot hook; they run
with the before/after checks below, as does the read-only readiness summary (`mg_repo_check release-readiness
summary`), the one native child the guard lets a guarded Python tool start (exactly MG_REPO_CHECK_EXE with those words).
Around each tool run the test also asserts that the git tags, this checkout's HEAD and .autonomy/ledger.json are
byte-identical before and after.

MG-619 FR-016: the plan lint (src/mgl/lint.cpp, include/midigenesis/mgl/lint.h) lives in the Qt-free core and uses no
file or network API; checked statically over those sources.

Standard library only; run with `python -I`.
"""
from __future__ import annotations

import hashlib
import json
import os
import re
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve()
ROOT = HERE.parents[2]
LEDGER = ROOT / ".autonomy" / "ledger.json"

# MG-867 (R6-291): the final reconciliation and the Round 5 migration audit are retired (last verdicts in
# docs/lab/engineering/rounds/round6/retired-checks.md); the guard stays for any later Python reconcile tool.
TOOLS: list[list[str]] = []

# MG-851: the Round 5 handoff check is `mg_repo_check round5-handoff` (C++, binary path in MG_REPO_CHECK_EXE). The
# Python guard can only hook Python processes, so these runs keep the before/after checks of the git tags, HEAD and
# the ledger bytes; the program itself has no socket, process or ref-writing API (portability scan of MG-851).
NATIVE_TOOLS: list[list[str]] = [
    ["round5-handoff"],
    ["round5-handoff", "--self-test"],
    ["release-readiness", "verify"],  # MG-857: was scripts/release_readiness.py verify/check under the guard
    ["release-readiness", "check"],
    ["release-readiness", "summary"],  # MG-867: was reached through the retired final reconciliation
]

LINT_SOURCES = ["src/mgl/lint.cpp", "include/midigenesis/mgl/lint.h"]
# File and network APIs the lint must not use (MG-619 FR-016). String streams (<sstream>) are not file access.
LINT_BANNED = [
    (r"#\s*include\s*<(fstream|filesystem|cstdio|stdio\.h|io\.h|fcntl\.h|windows\.h|winsock2?\.h|ws2tcpip\.h)>",
     "file/OS/network header"),
    (r"#\s*include\s*<Q\w+", "Qt header"),
    (r"#\s*include\s*\"midigenesis/(qt|workspace_qt|shell|mcp)/", "non-core header"),
    (r"\b(std::)?(i|o)?fstream\b", "file stream"),
    (r"\bstd::filesystem\b", "std::filesystem"),
    (r"\b(fopen|_wfopen|fopen_s|freopen|CreateFile[AW]?|ReadFile|WriteFile|_open|_wopen)\s*\(", "file call"),
    (r"\b(socket|WSAStartup|getaddrinfo|gethostbyname|send|recv|URLDownloadToFile\w*|WinHttp\w+|InternetOpen\w*)\s*\(",
     "network call"),
    (r"\bstd::system\s*\(|\bsystem\s*\(|\b_popen\s*\(|\bCreateProcess\w*\s*\(", "process call"),
]

# Read-only git subcommands the tools may run.
GIT_READ_ONLY = {"rev-parse", "log", "show", "cat-file", "ls-files", "ls-tree", "diff", "diff-tree", "merge-base",
                 "status", "for-each-ref", "rev-list", "describe", "show-ref", "name-rev", "blame", "grep",
                 "check-ignore", "version"}
GIT_GLOBAL_WITH_VALUE = {"-C", "-c", "--git-dir", "--work-tree", "--namespace"}


# ----------------------------------------------------------------------------------------------------------- guard
def git_violation(args: list[str]) -> str | None:
    """None when `git <args>` is read-only, else the reason it is refused."""
    i = 0
    while i < len(args) and args[i].startswith("-"):
        i += 2 if args[i] in GIT_GLOBAL_WITH_VALUE else 1
    if i >= len(args):
        return None
    sub, rest = args[i], args[i + 1:]
    if sub in GIT_READ_ONLY:
        return None
    if sub == "tag":
        listing = not rest or any(a in ("-l", "--list") or a.startswith(("--points-at", "--contains", "--merged",
                                                                           "--no-merged", "--sort", "--format"))
                                  for a in rest)
        if listing and not any(a in ("-d", "--delete", "-a", "-s", "-f", "-m") for a in rest):
            return None
        return "git tag would create or delete a tag"
    if sub == "branch" and all(a.startswith("-") and a not in ("-d", "-D", "-m", "-M", "-c", "-C", "-f") for a in rest):
        return None
    if sub == "config" and any(a in ("--get", "--get-all", "--get-regexp", "-l", "--list") for a in rest):
        return None
    return f"git {sub} is not a read-only git subcommand"


def guard_main(argv: list[str]) -> int:
    log_path, script, *script_args = argv
    import builtins  # noqa: F401  (keep import order explicit)
    import runpy
    import socket

    sys.dont_write_bytecode = True
    log = open(log_path, "a", encoding="utf-8")  # opened before the audit hook: its writes are not audited
    temp = os.path.normcase(os.path.realpath(tempfile.gettempdir()))
    me = str(HERE)

    def record(kind: str, detail: str) -> None:
        log.write(json.dumps({"tool": Path(script).name, "kind": kind, "detail": detail}) + "\n")
        log.flush()

    def outside_temp(path) -> bool:
        if isinstance(path, int):
            return False
        try:
            p = os.path.normcase(os.path.realpath(os.fsdecode(path)))
        except (TypeError, ValueError):
            return True
        if "__pycache__" in p:
            return False
        return not (p == temp or p.startswith(temp + os.sep))

    def refuse_net(*_a, **_k):
        record("network", "socket connect")
        raise ConnectionRefusedError("RP-173 guard: network access refused")

    socket.socket.connect = refuse_net  # type: ignore[method-assign]
    socket.socket.connect_ex = refuse_net  # type: ignore[method-assign]
    socket.create_connection = refuse_net  # type: ignore[assignment]

    real_popen = subprocess.Popen

    class GuardedPopen(real_popen):  # type: ignore[misc, valid-type]
        def __init__(self, args, *a, **k):
            argv_ = [os.fspath(x) for x in ([args] if isinstance(args, (str, bytes, os.PathLike)) else list(args))]
            exe = Path(argv_[0]).name.lower() if argv_ else ""
            if exe in ("python", "python.exe", "python3", "python3.exe") or (argv_ and os.path.normcase(argv_[0]) ==
                                                                           os.path.normcase(sys.executable)):
                rest = argv_[1:]
                flags = []
                while rest and rest[0].startswith("-") and rest[0] != "-c" and rest[0] != "-m":
                    flags.append(rest.pop(0))
                if rest and rest[0].endswith(".py"):
                    argv_ = [sys.executable, *flags, me, "--guard", log_path, *rest]
                else:
                    record("process", "python " + " ".join(rest[:3]))
                    raise PermissionError("RP-173 guard: unexpected python child refused")
            elif (argv_ and os.environ.get("MG_REPO_CHECK_EXE")
                  and os.path.normcase(argv_[0]) == os.path.normcase(os.environ["MG_REPO_CHECK_EXE"])
                  and argv_[1:3] == ["release-readiness", "summary"]):
                pass  # MG-857: the read-only readiness summary (native, checked in NATIVE_TOOLS)
            elif exe in ("git", "git.exe"):
                why = git_violation(argv_[1:])
                if why:
                    record("git", f"{why}: {' '.join(argv_)}")
                    raise PermissionError(f"RP-173 guard: {why}")
            else:
                record("process", " ".join(argv_[:4]))
                raise PermissionError("RP-173 guard: unexpected child process refused")
            super().__init__(argv_, *a, **k)

    subprocess.Popen = GuardedPopen  # type: ignore[misc]

    write_flags = os.O_WRONLY | os.O_RDWR | os.O_APPEND | os.O_CREAT | os.O_TRUNC

    def hook(event: str, args: tuple) -> None:
        if event in ("socket.connect", "socket.getaddrinfo", "socket.gethostbyname", "socket.sendto",
                     "urllib.Request", "http.client.connect", "ftplib.connect", "smtplib.connect"):
            record("network", event)
            raise ConnectionRefusedError(f"RP-173 guard: {event} refused")
        if event == "open":
            path, mode, flags = (list(args) + [None, None, None])[:3]
            writing = (isinstance(mode, str) and any(c in mode for c in "wax+")) or (
                mode is None and isinstance(flags, int) and flags & write_flags)
            if writing and outside_temp(path):
                record("write", f"{os.fsdecode(path)} ({mode or flags})")
                raise PermissionError("RP-173 guard: write outside temp refused")
        elif event in ("os.remove", "os.rename", "os.replace", "os.mkdir", "os.rmdir", "shutil.rmtree",
                       "shutil.move", "os.truncate", "os.link", "os.symlink"):
            if args and outside_temp(args[0]):
                record("write", f"{event} {args[0]}")
                raise PermissionError(f"RP-173 guard: {event} outside temp refused")
        elif event in ("os.system", "os.exec", "os.posix_spawn", "os.spawn", "os.startfile", "_winapi.CreateProcess"):
            if event == "_winapi.CreateProcess":
                return  # subprocess.Popen (already vetted above) ends here
            record("process", event)
            raise PermissionError(f"RP-173 guard: {event} refused")

    sys.addaudithook(hook)
    sys.argv = [script, *script_args]
    sys.path[0] = str(Path(script).resolve().parent)
    try:
        runpy.run_path(script, run_name="__main__")
    except SystemExit as e:
        code = e.code
        return code if isinstance(code, int) else (0 if code is None else 1)
    return 0


# ------------------------------------------------------------------------------------------------------------- test
def refs_snapshot() -> str:
    """Tags and this checkout's HEAD. Branch refs are left out: worktrees of the same repository share them and other
    sessions commit on their own branches while this test runs."""
    r = subprocess.run(["git", "for-each-ref", "--format=%(refname) %(objectname)", "refs/tags"], cwd=ROOT,
                       capture_output=True, text=True, encoding="utf-8", errors="replace")
    h = subprocess.run(["git", "rev-parse", "HEAD"], cwd=ROOT, capture_output=True, text=True, encoding="utf-8",
                       errors="replace")
    return r.stdout + "\n--head--\n" + h.stdout


def sha(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest() if path.is_file() else "missing"


def check_lint_sources() -> list[str]:
    errors = []
    for rel in LINT_SOURCES:
        p = ROOT / rel
        if not p.is_file():
            errors.append(f"lint: missing {rel}")
            continue
        for n, line in enumerate(p.read_text(encoding="utf-8").splitlines(), 1):
            code = line.split("//", 1)[0]
            for pat, what in LINT_BANNED:
                if re.search(pat, code):
                    errors.append(f"lint: {rel}:{n}: {what}: {line.strip()}")
    return errors


def main() -> int:
    errors = check_lint_sources()
    with tempfile.TemporaryDirectory(prefix="rp173-") as td:
        for tool in TOOLS:
            name = " ".join(tool)
            log = Path(td) / "guard.jsonl"
            log.write_text("", encoding="utf-8")
            refs0, ledger0 = refs_snapshot(), sha(LEDGER)
            r = subprocess.run([sys.executable, "-I", str(HERE), "--guard", str(log), str(ROOT / tool[0]), *tool[1:]],
                               cwd=ROOT, capture_output=True, text=True, encoding="utf-8", errors="replace",
                               timeout=600)
            refs1, ledger1 = refs_snapshot(), sha(LEDGER)
            hits = [json.loads(x) for x in log.read_text(encoding="utf-8").splitlines() if x.strip()]
            for h in hits:
                errors.append(f"{name}: {h['kind']} side effect in {h['tool']}: {h['detail']}")
            if refs0 != refs1:
                errors.append(f"{name}: git tags or HEAD changed")
            if ledger0 != ledger1:
                errors.append(f"{name}: .autonomy/ledger.json changed")
            if "Traceback" in r.stderr and not hits:
                errors.append(f"{name}: crashed under the guard: {r.stderr.strip().splitlines()[-1]}")
            print(f"ran {name}: exit {r.returncode}, {len(hits)} side effect(s)")
    exe = os.environ.get("MG_REPO_CHECK_EXE")
    if not exe:
        errors.append("MG_REPO_CHECK_EXE is not set (run through CTest): the native tool runs were not checked")
    for tool in NATIVE_TOOLS if exe else []:
        name = "mg_repo_check " + " ".join(tool)
        refs0, ledger0 = refs_snapshot(), sha(LEDGER)
        r = subprocess.run([exe, tool[0], "--root", str(ROOT), *tool[1:]], cwd=ROOT, capture_output=True, text=True,
                           encoding="utf-8", errors="replace", timeout=600)
        refs1, ledger1 = refs_snapshot(), sha(LEDGER)
        if refs0 != refs1:
            errors.append(f"{name}: git tags or HEAD changed")
        if ledger0 != ledger1:
            errors.append(f"{name}: .autonomy/ledger.json changed")
        if r.returncode not in (0, 1):
            errors.append(f"{name}: exit {r.returncode}: {(r.stdout + r.stderr).strip()[-300:]}")
        print(f"ran {name}: exit {r.returncode}")
    for e in errors:
        print(f"ERROR {e}")
    if errors:
        print(f"reconcile no side effects: FAIL ({len(errors)} error(s))")
        return 1
    print(f"reconcile no side effects: OK ({len(TOOLS)} tool runs, {len(NATIVE_TOOLS)} native tool runs, "
          f"{len(LINT_SOURCES)} lint sources)")
    return 0


if __name__ == "__main__":
    if len(sys.argv) > 1 and sys.argv[1] == "--guard":
        sys.exit(guard_main(sys.argv[2:]))
    sys.exit(main())
