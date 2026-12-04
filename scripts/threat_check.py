#!/usr/bin/env python3
"""MG-144 threat register checker and tool-surface policy (standard library only, run with `python -I`).

  python -I scripts/threat_check.py [--root DIR] [--write]

1. Validates docs/lab/engineering/security/threat-register.json: required fields, STRIDE category, low/medium/high scale,
   >= 20 threats covering all six categories and every required area; each implemented mitigation cites
   registered CTest names (explicit `add_test(NAME x` or a QtTest stem tests/{unit,qt,gui}/test_*.cpp,
   optionally `stem::function` which must exist as `void function(` in that file); each planned mitigation
   names a future feature MG-137..MG-301.
2. Regenerates docs/lab/engineering/security/threat-model.md (--write) or fails STALE when it differs from the register.
3. Surface policy over tool/orchestration/MGL/provider/AI code (comments and strings ignored): no command
   shell calls ever; process launches and network transports only where surface_allowlist names the file,
   the call and a justification; unused allowlist entries fail.
Exit 0 clean, 1 problems (THREAT/REGISTER/STALE/SURFACE/ALLOWLIST lines), 2 IO or JSON error.
"""
import argparse
import json
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))  # python -I: make sibling modules importable
import repo_files  # noqa: E402  (git ls-files based enumeration; never walks build trees or worktrees)

REPO = Path(__file__).resolve().parent.parent
REGISTER = Path("docs/lab/engineering/security/threat-register.json")
MODEL = Path("docs/lab/engineering/security/threat-model.md")
CATEGORIES = {"S": "Spoofing", "T": "Tampering", "R": "Repudiation", "I": "Information disclosure",
              "D": "Denial of service", "E": "Elevation of privilege"}
AREAS = ["prompts", "model-output", "tool-calls", "provider-endpoints", "secrets-logs",
         "filesystem", "extensions-workers", "malformed-input", "supply-chain"]
SCALE = ["low", "medium", "high"]
FIELDS = ["id", "category", "area", "asset", "entry_point", "threat", "likelihood", "impact", "mitigations"]
MIN_THREATS = 20
SCAN_DIRS = ["src/mgl", "src/orchestration", "src/mcp", "src/qt", "src/ai",
             "include/midigenesis/mgl", "include/midigenesis/orchestration", "include/midigenesis/mcp",
             "include/midigenesis/qt", "include/midigenesis/ai"]
SRC_SUFFIXES = {".cpp", ".h", ".hpp", ".cc", ".cxx", ".inl"}
# (kind, allowlist label, pattern). Shell calls are never allowlistable.
SURFACE = [
    ("shell", None, re.compile(r"\b_?w?system\s*\(")),
    ("shell", None, re.compile(r"\b_?w?popen\s*\(")),
    ("shell", None, re.compile(r"\bShellExecute\w*")),
    ("shell", None, re.compile(r"\bWinExec\b")),
    ("process", "QProcess", re.compile(r"\bQProcess\b")),
    ("process", "CreateProcess", re.compile(r"\bCreateProcess\w*")),
    ("process", "spawn", re.compile(r"\b_w?spawn[lv]p?e?\b")),
    ("process", "exec", re.compile(r"\b_w?exec[lv]p?e?\b")),
    ("network", "socket", re.compile(r"\bsocket\s*\(|\bWSAStartup\b|\bwinsock2?\.h\b|\bws2tcpip\.h\b")),
    ("network", "QSocket", re.compile(r"\bQ(Tcp|Udp|Ssl|Local)Socket\b|\bQ(Tcp|Local)Server\b")),
    ("network", "QNetworkAccessManager", re.compile(r"\bQNetworkAccessManager\b")),
    ("network", "WinHttp", re.compile(r"\bWinHttp\w*|\bInternetOpen\w*|\bwinhttp\.h\b|\bwininet\.h\b")),
    ("network", "curl", re.compile(r"\bcurl_\w+")),
]
FEATURE_RE = re.compile(r"^MG-(\d{3})$")


SHELL_STRING = re.compile(r'"[^"]*(\bcmd\.exe\b|\bcmd\s+/c\b|\bpowershell(\.exe)?\b|\bpwsh(\.exe)?\b|/bin/(ba)?sh\b|\bbash(\.exe)?\b)[^"]*"', re.I)


def strip_code(text: str, keep_strings: bool = False) -> list:
    """Lines with // and /* */ comments removed, and string/char literals too unless keep_strings."""
    out, in_block = [], False
    for line in text.splitlines():
        res, i = [], 0
        while i < len(line):
            if in_block:
                j = line.find("*/", i)
                if j < 0:
                    break
                in_block, i = False, j + 2
                continue
            if line.startswith("/*", i):
                in_block, i = True, i + 2
                continue
            if line.startswith("//", i):
                break
            ch = line[i]
            if ch in "\"'":
                j = i + 1
                while j < len(line) and line[j] != ch:
                    j += 2 if line[j] == "\\" else 1
                res.append(line[i:j + 1] if keep_strings else " ")
                i = j + 1
                continue
            res.append(ch)
            i += 1
        out.append("".join(res))
    return out


def registered_tests(root: Path):
    names, stems = set(), {}
    cmakelists = repo_files.find(root, names="CMakeLists.txt")
    for cm in cmakelists:
        rel = cm.relative_to(root).as_posix()
        if rel.startswith(("build/", ".claude/", "out/")):
            continue
        names.update(re.findall(r"(?:add_test|mg_add_repo_check)\s*\(\s*NAME\s+([A-Za-z0-9_.\-]+)", cm.read_text(encoding="utf-8", errors="replace")))
    # MG-576: Round 3 tests are registered in tests/*.cmake includes and by mg_add_qtest(<runner> <name> ...), which wraps
    # add_test(NAME ${name}); workspace QtTest suites live in tests/workspace_qt.
    # MG-836: mg_add_repo_check(NAME ...) registrations live in tests/repo_check/batches/*.cmake.
    for cm in list(cmakelists) + list((root / "tests").glob("*.cmake")) + list((root / "tests" / "repo_check").rglob("*.cmake")):
        rel = cm.relative_to(root).as_posix()
        if rel.startswith(("build/", ".claude/", "out/")):
            continue
        text = cm.read_text(encoding="utf-8", errors="replace")
        if cm.suffix == ".cmake":
            names.update(re.findall(r"(?:add_test|mg_add_repo_check)\s*\(\s*NAME\s+([A-Za-z0-9_.\-]+)", text))
        names.update(n for n in re.findall(r"mg_add_qtest\s*\(\s*(?:mg_\w+_tests\s+)?([A-Za-z0-9_.\-]+)", text) if not n.startswith("$"))
    for f in (root / "tests" / "workspace_qt").glob("test_*.cpp"):
        stems[f.stem] = f
    for sub in ("unit", "qt", "gui"):
        for f in (root / "tests" / sub).glob("test_*.cpp"):
            stems[f.stem] = f
    return names, stems


def test_exists(name: str, names: set, stems: dict) -> bool:
    if "::" in name:
        stem, fn = name.split("::", 1)
        f = stems.get(stem)
        return bool(f) and re.search(r"\bvoid\s+" + re.escape(fn) + r"\s*\(", f.read_text(encoding="utf-8", errors="replace")) is not None
    return name in names or name in stems


def effective_status(threat: dict) -> str:
    sts = [m.get("status") for m in threat.get("mitigations", [])]
    return "implemented" if sts and all(s == "implemented" for s in sts) else "planned"


def check_register(reg: dict, root: Path, problems: list):
    names, stems = registered_tests(root)
    if reg.get("schema") != "midigenesis.threat-register" or reg.get("version") != 1:
        problems.append("REGISTER schema/version must be midigenesis.threat-register v1")
    threats = reg.get("threats", [])
    seen = set()
    for t in threats:
        tid = t.get("id", "?")
        if tid in seen:
            problems.append(f"THREAT {tid} duplicate id")
        seen.add(tid)
        for f in FIELDS:
            if f not in t or t[f] in ("", None, []):
                problems.append(f"THREAT {tid} missing field '{f}'")
        if t.get("category") not in CATEGORIES:
            problems.append(f"THREAT {tid} bad category '{t.get('category')}'")
        if t.get("area") not in AREAS:
            problems.append(f"THREAT {tid} unknown area '{t.get('area')}'")
        for k in ("likelihood", "impact"):
            if t.get(k) not in SCALE:
                problems.append(f"THREAT {tid} bad {k} '{t.get(k)}' (scale {'/'.join(SCALE)})")
        for m in t.get("mitigations", []) or []:
            if not m.get("description"):
                problems.append(f"THREAT {tid} mitigation without description")
            st = m.get("status")
            if st == "implemented":
                tests = m.get("tests") or []
                if not tests:
                    problems.append(f"THREAT {tid} implemented mitigation cites no test")
                for name in tests:
                    if not test_exists(name, names, stems):
                        problems.append(f"THREAT {tid} test {name} is not a registered CTest")
            elif st == "planned":
                feat = m.get("feature", "")
                mm = FEATURE_RE.match(feat or "")
                if not mm or not (137 <= int(mm.group(1)) <= 301):
                    problems.append(f"THREAT {tid} planned mitigation needs feature MG-137..MG-301, got '{feat}'")
            else:
                problems.append(f"THREAT {tid} bad mitigation status '{st}'")
    if len(threats) < MIN_THREATS:
        problems.append(f"REGISTER needs at least {MIN_THREATS} threats, has {len(threats)}")
    present = {t.get("category") for t in threats}
    for c in CATEGORIES:
        if c not in present:
            problems.append(f"REGISTER no threat in category {c}")
    areas = {t.get("area") for t in threats}
    for a in AREAS:
        if a not in areas:
            problems.append(f"REGISTER no threat in area {a}")


def render_model(reg: dict) -> str:
    threats = reg.get("threats", [])
    open_ = [t for t in threats if effective_status(t) == "planned"]
    L = ["# MidiGenesis threat model", "",
         "Generated from `docs/lab/engineering/security/threat-register.json` by `python -I scripts/threat_check.py --write`.",
         "Do not edit by hand; CTest `governance.threat_model` fails when this file is stale.", "",
         "Likelihood and impact use a three-level scale (low, medium, high) for prioritising only; they are",
         "not a quantitative risk score. An entry's status is its weakest mitigation: it is `implemented` only",
         "when every mitigation is implemented and cites a registered automated test.", "",
         "## Trust boundaries", "",
         "| Boundary | Trusted side | Untrusted input |", "|---|---|---|",
         "| User and project files | application | project JSON, MIDI, MusicXML/import files, prompts |",
         "| Local model (LM Studio/Qwen) | application | model output over loopback HTTP |",
         "| Remote provider (Claude API) | application | responses, redirects, endpoint configuration |",
         "| Tool clients (MCP stdio) | tool server | tool requests and arguments |",
         "| Extensions and workers | host | manifests, child-process output, crashes |",
         "| Supply chain | repository | dependencies, model files, downloads |", "",
         f"## Summary", "",
         f"- Threats: {len(threats)}; fully mitigated with tests: {len(threats) - len(open_)}; open (planned work remains): {len(open_)}.", ""]
    for c, name in CATEGORIES.items():
        L.append(f"- {name} ({c}): {sum(1 for t in threats if t.get('category') == c)}")
    L += ["", "## Register", "",
          "| ID | STRIDE | Area | Asset | Entry point | Threat | L | I | Status |", "|---|---|---|---|---|---|---|---|---|"]
    for t in threats:
        L.append(f"| {t.get('id')} | {t.get('category')} | {t.get('area')} | {t.get('asset')} | {t.get('entry_point')} | "
                 f"{t.get('threat')} | {t.get('likelihood')} | {t.get('impact')} | {effective_status(t)} |")
    L += ["", "## Mitigations", ""]
    for t in threats:
        L.append(f"### {t.get('id')}: {t.get('threat')}")
        L.append("")
        for m in t.get("mitigations", []) or []:
            if m.get("status") == "implemented":
                ev = ", ".join(f"`{x}`" for x in m.get("tests", []))
                L.append(f"- implemented: {m.get('description')} (tests: {ev})")
            else:
                L.append(f"- planned in {m.get('feature')}: {m.get('description')}")
        L.append("")
    L += ["## Open risks", ""]
    if open_:
        for t in open_:
            feats = sorted({str(m.get("feature")) for m in t.get("mitigations", []) if m.get("status") == "planned"})
            L.append(f"- {t.get('id')} ({t.get('area')}): {t.get('threat')} — closes with {', '.join(feats)}")
    else:
        L.append("- none")
    L += ["", "## Tool-surface allowlist", "",
          "Command shells are never allowed. These process launches and transports are the only ones permitted",
          "in scanned code (" + ", ".join(f"`{d}`" for d in SCAN_DIRS) + "):", "",
          "| File | Call | Justification |", "|---|---|---|"]
    for a in reg.get("surface_allowlist", []):
        L.append(f"| `{a.get('file')}` | `{a.get('call')}` | {a.get('justification')} |")
    L.append("")
    return "\n".join(L)


def check_surface(reg: dict, root: Path, problems: list) -> int:
    allow = reg.get("surface_allowlist", [])
    labels = {lab for _, lab, _ in SURFACE if lab}
    used = set()
    for a in allow:
        if not (a.get("justification") or "").strip():
            problems.append(f"ALLOWLIST {a.get('file')} {a.get('call')} missing justification")
        if a.get("call") not in labels:
            problems.append(f"ALLOWLIST {a.get('file')} {a.get('call')} is not an allowlistable call")
    files = 0
    for base in SCAN_DIRS:
        d = root / base
        if not d.is_dir():
            continue
        for f in sorted(d.rglob("*")):
            if not f.is_file() or f.suffix.lower() not in SRC_SUFFIXES:
                continue
            files += 1
            rel = f.relative_to(root).as_posix()
            text = f.read_text(encoding="utf-8", errors="replace")
            # Shell program names in string literals are never allowed, even in allowlisted launcher files.
            for n, line in enumerate(strip_code(text, keep_strings=True), 1):
                m = SHELL_STRING.search(line)
                if m:
                    problems.append(f"SURFACE {rel}:{n} shell {m.group(1)} in string literal")
            for n, line in enumerate(strip_code(text), 1):
                for kind, lab, pat in SURFACE:
                    m = pat.search(line)
                    if not m:
                        continue
                    hit = next((i for i, a in enumerate(allow) if lab and a.get("file") == rel and a.get("call") == lab), None)
                    if hit is not None:
                        used.add(hit)
                        continue
                    problems.append(f"SURFACE {rel}:{n} {kind} {m.group(0).strip()}")
    for i, a in enumerate(allow):
        if i not in used:
            problems.append(f"ALLOWLIST {a.get('file')} {a.get('call')} unused (no matching call; remove it)")
    return files


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--root")
    ap.add_argument("--write", action="store_true", help="regenerate docs/lab/engineering/security/threat-model.md")
    a = ap.parse_args()
    root = Path(a.root).resolve() if a.root else REPO
    try:
        reg = json.loads((root / REGISTER).read_text(encoding="utf-8"))
    except (OSError, ValueError) as e:
        print(f"cannot read register: {e}")
        return 2
    problems = []
    check_register(reg, root, problems)
    model = render_model(reg)
    mpath = root / MODEL
    if a.write:
        mpath.parent.mkdir(parents=True, exist_ok=True)
        mpath.write_text(model, encoding="utf-8", newline="\n")
    else:
        current = mpath.read_text(encoding="utf-8").replace("\r\n", "\n") if mpath.is_file() else None
        if current != model:
            problems.append(f"STALE {MODEL.as_posix()} differs from the register; run with --write")
    files = check_surface(reg, root, problems)
    for p in problems:
        print(p)
    if problems:
        print(f"{len(problems)} threat-model problem(s)")
        return 1
    print(f"threat model clean ({len(reg['threats'])} threats, {files} scanned files, {len(reg.get('surface_allowlist', []))} allowlist entries)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
