#!/usr/bin/env python3
"""B6 Qt-free core include check (read-only; standard library only).

  python -I scripts/qt_free_core_check.py [--root DIR]
  python -I scripts/qt_free_core_check.py --self-test

Worktree builds no longer compile the Qt-free core tree (owner 2026-12-03, build change B6); gates and CI still do.
This fast check keeps the MG-009 contract visible on every test run: no source or header that makes up mg_core may
include a Qt header or a network header.

Covered files: every source under src/<module>/ for each module of MG_CORE_MODULES in src/CMakeLists.txt (read from
that file, so a new core module is covered at once; the modules core, midi, theory, generators, analysis, evolution and
export must be among them), plus every header under include/midigenesis/ except the directories that the
MG_CORE_HEADERS filter in src/CMakeLists.txt excludes (qt, gui, workspace_qt).

Refused includes (#include and __has_include, comments and string literals ignored):
  Qt       <QString>, <QObject> (Q + capital, no extension), <QtCore/...>, <QtGui/...>, any <Qt<Module>/...>,
           lower-case Qt headers such as <qglobal.h>, "qobject.h" or "qobject" (q-names that do not resolve to a file
           in the repository), ui_*.h, moc_*.cpp and *.moc generated files.
  network  Winsock (winsock.h, winsock2.h, ws2tcpip.h, ws2def.h, mswsock.h), winhttp.h, wininet.h, http.h,
           websocket.h, iphlpapi.h, windns.h, urlmon.h, POSIX sockets (sys/socket.h, netinet/, arpa/inet.h, netdb.h),
           curl/, openssl/, boost/asio, asio, httplib.h, cpprest/, QtNetwork/.

Exit 0 clean ("qt_free_core_check: OK ..."), 1 refused (one line per finding), 2 unreadable layout.
"""
import argparse
import re
import shutil
import sys
import tempfile
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
REQUIRED_MODULES = ("core", "midi", "theory", "generators", "analysis", "evolution", "export")
SOURCE_SUFFIXES = {".h", ".hpp", ".hh", ".hxx", ".inl", ".ipp", ".c", ".cc", ".cpp", ".cxx"}

INCLUDE_RE = re.compile(r'^\s*#\s*include\s*([<"])([^>"]+)[>"]')
HAS_INCLUDE_RE = re.compile(r'__has_include\s*\(\s*([<"])([^>"]+)[>"]\s*\)')
MODULES_RE = re.compile(r"set\(\s*MG_CORE_MODULES\s+([^)]*)\)")
HEADER_FILTER_RE = re.compile(r'list\(\s*FILTER\s+MG_CORE_HEADERS\s+EXCLUDE\s+REGEX\s+"/\(([^)]*)\)/"\s*\)')

QT_PATTERNS = [
    re.compile(r"^Q[A-Z][A-Za-z0-9]*$"),            # <QString>, <QObject>
    re.compile(r"^Qt[A-Z][A-Za-z0-9]*/"),           # <QtCore/QObject>, <QtGui/...>, <QtWidgets/...>
    re.compile(r"^Qt[A-Z][A-Za-z0-9]*$"),           # <QtCore> module umbrella headers
    re.compile(r"(^|/)ui_[A-Za-z0-9_]+\.h$"),       # uic output
    re.compile(r"(^|/)moc_[A-Za-z0-9_]+\.cpp$"),    # moc output
    re.compile(r"\.moc$"),
]
QT_LOWER = re.compile(r"^q[a-z0-9_]+(\.h)?$")       # <qglobal.h>, "qobject.h", "qobject" (only when not a repo file)
STD_Q_HEADERS = {"queue"}                           # standard library headers that look like lower-case Qt names
NETWORK_PATTERNS = [
    re.compile(r"^(winsock|winsock2|ws2tcpip|ws2def|mswsock|winhttp|wininet|http|websocket|iphlpapi|windns|urlmon)\.h$",
               re.IGNORECASE),
    re.compile(r"^(sys/socket\.h|arpa/inet\.h|netdb\.h|httplib\.h|asio\.hpp)$"),
    re.compile(r"^(netinet|curl|openssl|asio|cpprest|QtNetwork)/"),
    re.compile(r"^boost/asio"),
]


TOKEN_RE = re.compile(
    r"/\*.*?\*/"                                        # block comment
    r"|//[^\n]*"                                        # line comment
    r"|^[ \t]*#[^\n]*"                                  # preprocessor line: kept (include targets live here)
    r'|R"(?P<delim>[^(\s"]{0,16})\(.*?\)(?P=delim)"'    # raw string literal
    r'|"(?:\\.|[^"\\\n])*"'                             # string literal
    r"|'(?:\\.|[^'\\\n])*'",                            # character literal
    re.DOTALL | re.MULTILINE,
)


_STRIPPED = {}  # file text -> stripped text (the self-test re-checks mostly unchanged copies)


def strip_comments_and_strings(text):
    """Blank out comments and string/char literals (keeping line breaks and preprocessor lines)."""
    def repl(m):
        tok = m.group(0)
        if tok.lstrip(" \t").startswith("#"):
            return tok
        return re.sub(r"[^\n]", " ", tok)
    return TOKEN_RE.sub(repl, text)


def core_layout(root):
    """(modules, excluded header dirs) read from src/CMakeLists.txt; raises ValueError on drift."""
    cmake = root / "src" / "CMakeLists.txt"
    text = cmake.read_text(encoding="utf-8")
    m = MODULES_RE.search(text)
    if not m:
        raise ValueError("src/CMakeLists.txt: set(MG_CORE_MODULES ...) not found")
    modules = m.group(1).split()
    missing = [mod for mod in REQUIRED_MODULES if mod not in modules]
    if missing:
        raise ValueError("src/CMakeLists.txt: MG_CORE_MODULES lacks required module(s) " + ", ".join(missing))
    h = HEADER_FILTER_RE.search(text)
    if not h:
        raise ValueError("src/CMakeLists.txt: list(FILTER MG_CORE_HEADERS EXCLUDE REGEX \"/(...)/\") not found")
    excluded = [d for d in h.group(1).split("|") if d]
    for mod in modules:
        if not (root / "src" / mod).is_dir():
            raise ValueError(f"src/{mod}: core module directory listed in MG_CORE_MODULES does not exist")
    return modules, excluded


def covered_files(root, modules, excluded):
    files = []
    for mod in modules:
        files.extend(p for p in sorted((root / "src" / mod).rglob("*")) if p.is_file() and p.suffix in SOURCE_SUFFIXES)
    inc = root / "include" / "midigenesis"
    if inc.is_dir():
        for p in sorted(inc.rglob("*")):
            if not p.is_file() or p.suffix not in SOURCE_SUFFIXES:
                continue
            if p.relative_to(inc).parts[0] in excluded:
                continue
            files.append(p)
    return files


def resolves_in_repo(root, src, name):
    return any((base / name).is_file() for base in (src.parent, root / "include", root / "src"))


def classify(root, src, name):
    for pat in NETWORK_PATTERNS:
        if pat.search(name):
            if pat.pattern.startswith("^(winsock") and resolves_in_repo(root, src, name):
                return None  # a repository file that happens to be called http.h
            return "network header"
    for pat in QT_PATTERNS:
        if pat.search(name):
            return "Qt header"
    if QT_LOWER.match(name) and name not in STD_Q_HEADERS and not resolves_in_repo(root, src, name):
        return "Qt header"
    return None


def check(root):
    """Return (findings, files, dirs)."""
    modules, excluded = core_layout(root)
    files = covered_files(root, modules, excluded)
    findings = []
    for path in files:
        raw = path.read_text(encoding="utf-8", errors="replace")
        text = _STRIPPED.get(raw)
        if text is None:
            text = _STRIPPED[raw] = strip_comments_and_strings(raw)
        for lineno, line in enumerate(text.splitlines(), 1):
            hits = []
            m = INCLUDE_RE.match(line)
            if m:
                hits.append(m.group(2).strip())
            hits.extend(h.group(2).strip() for h in HAS_INCLUDE_RE.finditer(line))
            for name in hits:
                kind = classify(root, path, name)
                if kind:
                    rel = path.relative_to(root).as_posix()
                    findings.append(f"{rel}:{lineno}: includes <{name}> ({kind}); mg_core must stay Qt- and network-free")
    dirs = [f"src/{m}" for m in modules]
    dirs.append("include/midigenesis (all except " + ", ".join(excluded) + ")")
    return findings, files, dirs


def run(root, quiet=False):
    try:
        findings, files, dirs = check(root)
    except (OSError, ValueError) as exc:
        if not quiet:
            print(f"qt_free_core_check: layout error: {exc}")
        return 2, []
    if findings:
        if not quiet:
            for f in findings:
                print("REFUSED " + f)
            print(f"qt_free_core_check: {len(findings)} finding(s)")
        return 1, findings
    if not quiet:
        print("qt_free_core_check: covered " + "; ".join(dirs))
        print(f"qt_free_core_check: OK ({len(files)} files, no Qt or network includes)")
    return 0, []


def self_test():
    """Inject Qt and network includes into a temporary copy of the covered tree; each must be refused."""
    failures = []
    with tempfile.TemporaryDirectory(prefix="qt_free_core_selftest_") as tmp:
        root = Path(tmp)
        (root / "src").mkdir()
        shutil.copy2(REPO / "src" / "CMakeLists.txt", root / "src" / "CMakeLists.txt")
        modules, excluded = core_layout(REPO)
        for mod in modules:
            shutil.copytree(REPO / "src" / mod, root / "src" / mod)
        shutil.copytree(REPO / "include" / "midigenesis", root / "include" / "midigenesis")

        def expect(label, want_rc, want_text=None, want_kind=None):
            rc, findings = run(root, quiet=True)
            line_ok = not want_text or any(want_text in f and (not want_kind or f"({want_kind})" in f) for f in findings)
            if rc != want_rc or not line_ok:
                failures.append(f"{label}: rc={rc} (want {want_rc}), findings={findings!r}")
            else:
                print(f"self-test: {label}: rc={rc}" + (f" ({findings[0]})" if findings else ""))

        expect("clean copy", 0)

        def first_file(rel_dir, suffixes=(".cpp",)):
            d = root / rel_dir
            return next(p for p in sorted(d.rglob("*")) if p.suffix in suffixes)

        refused = [
            ("src/core", "#include <QString>", "Qt header"),
            ("src/midi", "#include <QtCore/QObject>", "Qt header"),
            ("src/theory", "  #  include <QtGui/QColor>", "Qt header"),
            ("src/generators", "#include <qglobal.h>", "Qt header"),
            ("src/analysis", '#include "qobject"', "Qt header"),
            ("src/evolution", "#include <QtNetwork/QTcpSocket>", "network header"),
            ("src/export", "#include <winsock2.h>", "network header"),
            ("src/export", "#include <curl/curl.h>", "network header"),
            ("src/core", "#include <sys/socket.h>", "network header"),
            ("src/midi", "#if __has_include(<QObject>)\n#endif", "Qt header"),
            ("src/theory", '#include "ui_mainwindow.h"', "Qt header"),
            ("src/generators", "#include <winhttp.h>  // comment after", "network header"),
        ]
        for mod in modules:
            if mod not in REQUIRED_MODULES:
                refused.append((f"src/{mod}", "#include <QCoreApplication>", "Qt header"))
        for rel_dir, line, kind in refused:
            target = first_file(rel_dir, tuple(SOURCE_SUFFIXES))
            original = target.read_bytes()
            target.write_bytes(original + b"\n" + line.encode() + b"\n")
            expect(f"{rel_dir} {line.splitlines()[0].strip()}", 1, f"{target.relative_to(root).as_posix()}:", kind)
            target.write_bytes(original)

        # Headers under include/midigenesis/<core module> are covered.
        header = first_file("include/midigenesis/core", (".h",))
        original = header.read_bytes()
        header.write_bytes(original + b"\n#include <QVariant>\n")
        expect("include/midigenesis/core header", 1, header.relative_to(root).as_posix())
        header.write_bytes(original)

        # Not refused: comments, string literals, raw strings, a repository header named q*.h, excluded Qt dirs.
        target = first_file("src/core")
        original = target.read_bytes()
        target.write_bytes(original + b"\n// #include <QString>\n/* #include <winsock2.h>\n#include <QObject> */\n"
                           b'static const char* kMgSelfTest = "#include <QtCore/QObject>";\n'
                           b'static const char* kMgSelfTestRaw = R"x(\n#include <QWidget>\n)x";\n'
                           b'#include "quantize_selftest.h"\n')
        (target.parent / "quantize_selftest.h").write_text("#pragma once\n", encoding="utf-8")
        for ex in excluded:
            d = root / "include" / "midigenesis" / ex
            d.mkdir(parents=True, exist_ok=True)
            (d / "selftest_qt.h").write_text("#include <QObject>\n#include <QtNetwork/QNetworkReply>\n", encoding="utf-8")
        expect("comments, literals, repo q-header, excluded dirs", 0)
        target.write_bytes(original)
        (target.parent / "quantize_selftest.h").unlink()

        # Layout drift: a required module dropped from MG_CORE_MODULES, a listed module without a directory.
        cmake = root / "src" / "CMakeLists.txt"
        text = cmake.read_text(encoding="utf-8")
        cmake.write_text(text.replace("set(MG_CORE_MODULES core midi", "set(MG_CORE_MODULES midi", 1), encoding="utf-8")
        expect("MG_CORE_MODULES without core", 2)
        cmake.write_text(text.replace("set(MG_CORE_MODULES core", "set(MG_CORE_MODULES core ghostmodule", 1),
                         encoding="utf-8")
        expect("MG_CORE_MODULES with a missing directory", 2)
        cmake.write_text(text, encoding="utf-8")
        expect("restored copy", 0)

    if failures:
        for f in failures:
            print("self-test FAILED: " + f)
        return 1
    print("self-test: OK")
    return 0


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--root", type=Path, default=REPO)
    ap.add_argument("--self-test", action="store_true")
    args = ap.parse_args(argv)
    if args.self_test:
        return self_test()
    rc, _ = run(args.root.resolve())
    return rc


if __name__ == "__main__":
    sys.exit(main())
