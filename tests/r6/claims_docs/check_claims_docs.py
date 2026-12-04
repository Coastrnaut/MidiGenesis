#!/usr/bin/env python3
"""MG-650 (R6-247) claims-code alignment checks: README, engines guide and spec 215 text against main.

Four offline, read-only checks (stdlib only; run with `python -I`), one per statement of the RP-168 audit
(docs/lab/eng-support/claims-code-delta.md):

  readme-status  README round name and record count equal .autonomy/ledger.json (N6)  governance.r6_readme_status
  loopback       README network sentence matches the local-detection trigger policy  docs.r6_readme_loopback_wording
                 (probeAllowed in src/qt/local_detect.cpp) (N8)
  engines        docs/guides/engines.md scopes byte-identical MIDI to the same build   docs.r6_engines_determinism_scope
                 while generators call floating-point library functions (N5)
  spec215        specs/215-mg-215-genre-specialist/amendments/001.md states the soft   docs.r6_spec215_soft_tempo
                 ranges of commit a7b6f391 with the constants of song.h (item 5)
  evidence       runs the four checks and writes the evidence JSON (not a test)

Without file overrides a subcommand runs the real check, then its planted negative self-test (temporary copies, each
must be rejected with its error code). With an override it runs only the check on the given files.
Exit codes: 0 pass, 1 check failure (`ERROR <code>: ...`), 2 usage error or unreadable input.
Contract: specs/650-mg-650-claims-code-alignment-readme-guides-and-spec-tex/contracts/claims-docs-checks.md.
"""
from __future__ import annotations

import argparse
import datetime
import hashlib
import json
import re
import shutil
import subprocess
import sys
import tempfile
import time
from pathlib import Path

SCRIPT = Path(__file__).resolve()
DEFAULT_ROOT = SCRIPT.parents[3]
FIXTURES = SCRIPT.parent / "fixtures"

README = "README.md"
LEDGER = ".autonomy/ledger.json"
POLICY = "src/qt/local_detect.cpp"
GUIDE = "docs/guides/engines.md"
GENERATORS = "src/generators"
SPEC215 = "specs/215-mg-215-genre-specialist/spec.md"
AMENDMENT215 = "specs/215-mg-215-genre-specialist/amendments/001.md"
CONSTANTS = "include/midigenesis/generators/song.h"
COMMIT215 = "a7b6f391"
SPEC215_ORIGINAL = "every tempo of the score's tempo map lies in [tempoMin, tempoMax]"


class UsageError(Exception):
    pass


def read(path: Path) -> str:
    try:
        return path.read_text(encoding="utf-8")
    except OSError as exc:
        raise UsageError(f"cannot read {path}: {exc}") from exc


def norm(text: str) -> str:
    return re.sub(r"\s+", " ", text).strip().lower()


def section(text: str, heading: str) -> str | None:
    """Text from the `## heading` line up to the next `## ` heading (None when absent)."""
    m = re.search(r"^## " + re.escape(heading) + r"[ \t]*$", text, re.M)
    if not m:
        return None
    nxt = re.search(r"^## ", text[m.end():], re.M)
    return text[m.end(): m.end() + nxt.start()] if nxt else text[m.end():]


# ---------------------------------------------------------------------------------------------------------------
# (1) README status vs ledger (N6)

def ledger_expectation(ledger: dict) -> tuple[int, int, dict[int, int], list[str]]:
    errs: list[str] = []
    rounds = sorted(int(k[5:]) for k in ledger if re.fullmatch(r"round\d+", k))
    latest = max(rounds, default=1)
    records = len(ledger.get("features", []))
    breakdown: dict[int, int] = {}
    if latest == 1:
        breakdown[1] = records
    else:
        base: dict[int, int] = {}
        for k in range(2, latest + 1):
            sec = ledger.get(f"round{k}")
            if not isinstance(sec, dict) or not isinstance(sec.get("baseline_count"), int):
                errs.append(f"ERROR RS5: ledger round{k} has no baseline_count; the per-round breakdown cannot be derived")
                return latest, records, {}, errs
            base[k] = sec["baseline_count"]
        breakdown[1] = base[2]
        for k in range(2, latest):
            breakdown[k] = base[k + 1] - base[k]
        breakdown[latest] = records - base[latest]
    return latest, records, breakdown, errs


def check_readme_status(readme: Path, ledger_path: Path) -> tuple[list[str], list[str], str]:
    text = read(readme)
    try:
        ledger = json.loads(read(ledger_path))
    except json.JSONDecodeError as exc:
        raise UsageError(f"{ledger_path} is not JSON: {exc}") from exc
    latest, records, breakdown, errs = ledger_expectation(ledger)
    info: list[str] = []
    status = section(text, "Status")
    if status is None:
        errs.append("ERROR RS3: README has no '## Status' section")
        return errs, info, ""
    m_round = re.search(r"<!--\s*status:round\s*-->\s*Round\s+(\d+)", status)
    m_rec = re.search(r"<!--\s*status:records\s*-->\s*(\d+)", status)
    if not m_round:
        errs.append("ERROR RS3: Status section has no '<!--status:round-->Round N' marker")
    else:
        found = int(m_round.group(1))
        info.append(f"round expected {latest} found {found}")
        if found != latest:
            errs.append(f"ERROR RS1: README status names Round {found}, the ledger's latest declared round is Round {latest}")
    if not m_rec:
        errs.append("ERROR RS3: Status section has no '<!--status:records-->N' marker")
    else:
        found = int(m_rec.group(1))
        info.append(f"records expected {records} found {found}")
        if found != records:
            errs.append(f"ERROR RS2: README status states {found} records, the ledger holds {records}")
    flat = re.sub(r"\s+", " ", status)
    for k, n in sorted(breakdown.items()):
        if not re.search(rf"(?<![0-9]){n} Round {k}\b", flat):
            errs.append(f"ERROR RS5: Status section does not state '{n} Round {k}' (ledger breakdown)")
    if re.search(r"Still being implemented\s*\|[^\n]*Round 4", text):
        errs.append("ERROR RS6: the not-done table still lists the Round 4 features as being implemented")
    return errs, info, f"round {latest} records {records}"


# ---------------------------------------------------------------------------------------------------------------
# (2) README loopback wording vs probeAllowed (N8)

STALE_NETWORK = "networking is off until you choose a mode"
NO_OUTBOUND = "no outbound connection"
TRIGGER_PHRASES = {
    "PlainLaunch": ("never", "a plain launch contacts nothing"),
    "AiSettingsOpened": ("always", "opening AI settings checks only this computer"),
    "AiAccepted": ("after_acceptance", "after you accept AI generation"),
}


def function_body(src: str, signature_rx: str) -> str | None:
    m = re.search(signature_rx, src)
    if not m:
        return None
    start = src.find("{", m.end())
    if start < 0:
        return None
    depth = 0
    for i in range(start, len(src)):
        if src[i] == "{":
            depth += 1
        elif src[i] == "}":
            depth -= 1
            if depth == 0:
                return src[start + 1: i]
    return None


def classify(expr: str) -> str:
    e = expr.strip()
    if e == "false":
        return "never"
    if e == "true":
        return "always"
    return "after_acceptance"


def check_loopback(readme: Path, policy: Path) -> tuple[list[str], list[str], str]:
    text = norm(read(readme))
    src = read(policy)
    errs: list[str] = []
    info: list[str] = []
    body = function_body(src, r"bool\s+probeAllowed\s*\(")
    names_body = function_body(src, r"QString\s+probeTriggerName\s*\(")
    if body is None or names_body is None:
        errs.append("ERROR LW4: probeAllowed or probeTriggerName not found in the policy source; triggers cannot be classified")
        return errs, info, ""
    cases = re.findall(r"case\s+ProbeTrigger::(\w+)\s*:\s*return\s+([^;]+);", body)
    classes = {name: classify(expr) for name, expr in cases}
    enum_names = set(re.findall(r"ProbeTrigger::(\w+)", names_body))
    for name in sorted(enum_names - set(classes)):
        errs.append(f"ERROR LW4: trigger {name} has no classifiable 'case ...: return ...;' in probeAllowed")
    if STALE_NETWORK in text:
        errs.append(f"ERROR LW1: README still says '{STALE_NETWORK}'")
    if NO_OUTBOUND not in text:
        errs.append(f"ERROR LW2: README does not state '{NO_OUTBOUND}'")
    for name in sorted(set(classes) | enum_names):
        if name not in TRIGGER_PHRASES:
            errs.append(f"ERROR LW4: trigger {name} ({classes.get(name, 'unclassified')}) is not stated in the README")
            continue
        claimed, phrase = TRIGGER_PHRASES[name]
        actual = classes.get(name)
        if actual is not None:
            info.append(f'trigger {name} {actual} "{phrase}"')
        if actual is not None and actual != claimed:
            errs.append(f"ERROR LW3: README claims {name} is '{claimed}' ('{phrase}') but probeAllowed makes it '{actual}'")
        if norm(phrase) not in text:
            errs.append(f"ERROR LW5: README lacks the phrase '{phrase}' for trigger {name}")
    for name in sorted(set(TRIGGER_PHRASES) - set(classes) - enum_names):
        errs.append(f"ERROR LW4: README states trigger {name}, which the policy source no longer has")
    return errs, info, f"{len(classes)} triggers"


# ---------------------------------------------------------------------------------------------------------------
# (3) Engines guide determinism scope (N5)

LIBM_RX = re.compile(r"std::(sin|cos|tan|asin|acos|atan2?|exp2?|expm1|pow|log|log2|log10|log1p|sqrt|cbrt|hypot)\s*\(")
DETERMINISM_HEADING = "Determinism, seeds and reproduction"


def bullets(sec: str) -> list[str]:
    out: list[str] = []
    for line in sec.splitlines():
        if line.startswith("- "):
            out.append(line[2:].strip())
        elif out and line.startswith("  ") and line.strip():
            out[-1] += " " + line.strip()
    return out


def check_engines(guide: Path, generators: Path) -> tuple[list[str], list[str], str]:
    if not generators.is_dir():
        raise UsageError(f"generator folder {generators} not found")
    libm = sorted(p.name for p in generators.glob("*.cpp") if LIBM_RX.search(read(p)))
    errs: list[str] = []
    info = [f"libm files {len(libm)}: {', '.join(libm)}"]
    sec = section(read(guide), DETERMINISM_HEADING)
    if sec is None:
        errs.append(f"ERROR ED2: guide has no '## {DETERMINISM_HEADING}' section")
        return errs, info, f"{len(libm)} libm files"
    if libm:
        items = bullets(sec)
        for b in items:
            low = b.lower()
            if "platform-independent" in low and "same build" not in low:
                errs.append("ERROR ED1: a determinism bullet says 'platform-independent' without the same-build scope")
        byte = [b for b in items if "byte-identical" in b.lower()]
        if not byte:
            errs.append("ERROR ED2: no determinism bullet states the byte-identical claim with its same-build scope")
        for b in byte:
            low = b.lower()
            missing = [w for w in ("same build", "compiler", "flags") if w not in low]
            if missing:
                errs.append(f"ERROR ED2: the byte-identical bullet is not scoped to the same build (missing: {', '.join(missing)})")
        flat = re.sub(r"\s+", " ", sec)
        if "E01" not in flat:
            errs.append("ERROR ED3: the determinism section does not point to the E01 determinism census")
        if "mismatch item 16" not in flat:
            errs.append("ERROR ED3: the determinism section does not point to mismatch item 16")
    return errs, info, f"{len(libm)} libm files"


# ---------------------------------------------------------------------------------------------------------------
# (4) Spec 215 soft-tempo amendment (mismatch item 5)

def constant(src: str, name: str) -> float:
    m = re.search(rf"{name}\s*=\s*([0-9]*\.?[0-9]+)", src)
    if not m:
        raise UsageError(f"constant {name} not found in the constants header")
    return float(m.group(1))


def check_spec215(spec: Path, amendment: Path, constants: Path) -> tuple[list[str], list[str], str]:
    errs: list[str] = []
    info: list[str] = []
    consts = read(constants)
    full = constant(consts, "kSoftRangeFullDeviation")
    warn = constant(consts, "kSoftRangeWarnDeviation")
    if SPEC215_ORIGINAL not in read(spec):
        errs.append("ERROR SA5: spec.md no longer carries the original tempo definition (the historical text must stay readable)")
    if not amendment.is_file():
        errs.append(f"ERROR SA1: amendment {amendment.name} not found")
        return errs, info, ""
    text = read(amendment)
    if COMMIT215 not in text:
        errs.append(f"ERROR SA2: amendment does not name commit {COMMIT215}")
    if "soft" not in text.lower():
        errs.append("ERROR SA6: amendment does not state the soft ranges")
    for code, label, value in (("SA3", "Full-penalty deviation", full), ("SA4", "Warning band", warn)):
        m = re.search(rf"{label}:\s*\**\s*([0-9]*\.?[0-9]+)\s*%", text)
        if not m:
            errs.append(f"ERROR {code}: amendment has no '{label}: N%' statement")
        elif abs(float(m.group(1)) / 100.0 - value) > 1e-9:
            errs.append(f"ERROR {code}: amendment states {label} {m.group(1)}%, the code constant is {value * 100:g}%")
    info.append(f"constants full {full} warn {warn}")
    return errs, info, f"commit {COMMIT215} full {full:.2f} warn {warn:.2f}"


# ---------------------------------------------------------------------------------------------------------------
# Self-tests: planted copies, each must be rejected with its code

def run_child(args: list[str]) -> subprocess.CompletedProcess:
    return subprocess.run([sys.executable, "-I", str(SCRIPT), *args], capture_output=True, text=True,
                          encoding="utf-8", errors="replace", timeout=60)


def replace_once(text: str, old: str, new: str) -> str:
    if old not in text:
        raise UsageError(f"self-test anchor not found: {old!r}")
    return text.replace(old, new, 1)


def planted_readme_status(root: Path, tmp: Path) -> list[tuple[str, str, list[str]]]:
    readme = read(root / README)
    ledger = json.loads(read(root / LEDGER))
    latest, records, breakdown, _ = ledger_expectation(ledger)
    cases: list[tuple[str, str, list[str]]] = []

    def put(name: str, text: str) -> str:
        p = tmp / name
        p.write_text(text, encoding="utf-8")
        return str(p)

    real_ledger = str(root / LEDGER)
    r = re.sub(r"(<!--\s*status:round\s*-->\s*Round\s+)\d+", lambda m: m.group(1) + "4", readme, count=1)
    cases.append(("RS1 stale round 'Round 4'", "RS1", ["--readme", put("rs1.md", r), "--ledger", real_ledger]))
    r = re.sub(r"(<!--\s*status:records\s*-->\s*)\d+", lambda m: m.group(1) + "610", readme, count=1)
    cases.append(("RS2 stale count 610", "RS2", ["--readme", put("rs2.md", r), "--ledger", real_ledger]))
    r = re.sub(r"<!--\s*status:(round|records)\s*-->", "", readme)
    cases.append(("RS3 markers removed", "RS3", ["--readme", put("rs3.md", r), "--ledger", real_ledger]))
    led = dict(ledger)
    led[f"round{latest + 1}"] = {"baseline_count": records, "new_count": 1}
    led["features"] = list(ledger["features"]) + [dict(ledger["features"][-1], id="MG-9999")]
    lp = tmp / "rs4-ledger.json"
    lp.write_text(json.dumps(led), encoding="utf-8")
    cases.append(("RS4 ledger with a new round and one more record", "RS1", ["--readme", str(root / README), "--ledger", str(lp)]))
    n = breakdown.get(latest)
    r = replace_once(readme, f"{n} Round {latest}", f"{n - 1} Round {latest}") if n else readme
    cases.append(("RS5 breakdown count wrong", "RS5", ["--readme", put("rs5.md", r), "--ledger", real_ledger]))
    r = readme + "\n| Still being implemented | The Round 4 features (MG-582..MG-610) |\n"
    cases.append(("RS6 stale not-done row", "RS6", ["--readme", put("rs6.md", r), "--ledger", real_ledger]))
    led = {k: v for k, v in ledger.items() if not re.fullmatch(r"round\d+", k)}
    lp = tmp / "rs7-ledger.json"
    lp.write_text(json.dumps(led), encoding="utf-8")
    cases.append(("RS7 ledger without round keys (Round 1 expected)", "RS1", ["--readme", str(root / README), "--ledger", str(lp)]))
    cases.append(("fixture readme_status_round4_unmarked.txt", "RS3",
                  ["--readme", str(FIXTURES / "readme_status_round4_unmarked.txt"), "--ledger", real_ledger]))
    cases.append(("fixture readme_status_stale_count.txt", "RS2",
                  ["--readme", str(FIXTURES / "readme_status_stale_count.txt"), "--ledger", real_ledger]))
    return [(d, c, ["readme-status", *a]) for d, c, a in cases]


def planted_loopback(root: Path, tmp: Path) -> list[tuple[str, str, list[str]]]:
    readme = read(root / README)
    policy = read(root / POLICY)
    real_r, real_p = str(root / README), str(root / POLICY)

    def put(name: str, text: str) -> str:
        p = tmp / name
        p.write_text(text, encoding="utf-8")
        return str(p)

    def drop(text: str, phrase: str) -> str:
        # Phrases may wrap across lines in the README: allow any whitespace between words.
        rx = r"\s+".join(re.escape(w) for w in phrase.split())
        new, n = re.subn(rx, "XXXX", text, count=1, flags=re.I)
        if not n:
            raise UsageError(f"self-test anchor not found: {phrase!r}")
        return new

    cases = [
        ("LW1 stale sentence restored", "LW1",
         ["--readme", put("lw1.md", readme + "\nNetworking is off until you choose a mode in the Models panel.\n"), "--policy", real_p]),
        ("LW2 no-outbound statement removed", "LW2", ["--readme", put("lw2.md", drop(readme, NO_OUTBOUND)), "--policy", real_p]),
        ("LW3 plain launch allowed to probe", "LW3",
         ["--readme", real_r, "--policy", put("lw3.cpp", re.sub(r"(case\s+ProbeTrigger::PlainLaunch\s*:\s*return\s+)false",
                                                                  r"\1true", policy, count=1))]),
        ("LW4 new trigger AutoStart", "LW4",
         ["--readme", real_r, "--policy", put("lw4.cpp", replace_once(
             replace_once(policy, "case ProbeTrigger::PlainLaunch: return false;",
                          "case ProbeTrigger::PlainLaunch: return false;\n        case ProbeTrigger::AutoStart: return true;"),
             'case ProbeTrigger::PlainLaunch: return QStringLiteral("plain_launch");',
             'case ProbeTrigger::PlainLaunch: return QStringLiteral("plain_launch");\n'
             '        case ProbeTrigger::AutoStart: return QStringLiteral("auto_start");'))]),
        ("LW5 AI-settings phrase removed", "LW5",
         ["--readme", put("lw5.md", drop(readme, TRIGGER_PHRASES["AiSettingsOpened"][1])), "--policy", real_p]),
    ]
    return [(d, c, ["loopback", *a]) for d, c, a in cases]


def planted_engines(root: Path, tmp: Path) -> list[tuple[str, str, list[str]]]:
    guide = read(root / GUIDE)
    gens = str(root / GENERATORS)
    head = f"## {DETERMINISM_HEADING}\n\n"

    def put(name: str, text: str) -> str:
        p = tmp / name
        p.write_text(text, encoding="utf-8")
        return str(p)

    cases = [
        ("ED1 original platform-independent bullet", "ED1", ["--guide", put("ed1.md", replace_once(
            guide, head, head + "- All randomness comes from platform-independent xoshiro256** streams.\n")), "--generators", gens]),
        ("ED2 unscoped byte-identical bullet", "ED2", ["--guide", put("ed2.md", replace_once(
            guide, head, head + "- The same request and `--seed` produce byte-identical MIDI.\n")), "--generators", gens]),
        ("ED3 E01 pointer removed", "ED3", ["--guide", put("ed3a.md", guide.replace("E01", "E-x")), "--generators", gens]),
        ("ED3 mismatch item 16 pointer removed", "ED3",
         ["--guide", put("ed3b.md", re.sub(r"mismatch\s+item\s+16", "mismatch list", guide)), "--generators", gens]),
    ]
    return [(d, c, ["engines", *a]) for d, c, a in cases]


def planted_spec215(root: Path, tmp: Path) -> list[tuple[str, str, list[str]]]:
    spec, amend, consts = str(root / SPEC215), root / AMENDMENT215, str(root / CONSTANTS)
    text = read(amend)

    def put(name: str, t: str) -> str:
        p = tmp / name
        p.write_text(t, encoding="utf-8")
        return str(p)

    def bump(label: str, new: str) -> str:
        t, n = re.subn(rf"({label}:\s*\**\s*)[0-9]*\.?[0-9]+(\s*%)", lambda m: m.group(1) + new + m.group(2), text, count=1)
        if not n:
            raise UsageError(f"self-test anchor not found: {label}")
        return t

    cases = [
        ("SA2 commit removed", "SA2", ["--amendment", put("sa2.md", text.replace(COMMIT215, "0000000")), "--spec", spec, "--constants", consts]),
        ("SA3 full-penalty 25% -> 30%", "SA3", ["--amendment", put("sa3.md", bump("Full-penalty deviation", "30")), "--spec", spec, "--constants", consts]),
        ("SA4 warning band 10% -> 15%", "SA4", ["--amendment", put("sa4.md", bump("Warning band", "15")), "--spec", spec, "--constants", consts]),
        ("SA5 original spec line rewritten", "SA5", ["--amendment", str(amend), "--spec",
                                                    put("sa5-spec.md", replace_once(read(root / SPEC215), SPEC215_ORIGINAL,
                                                                                    "the tempo is near the profile range")),
                                                    "--constants", consts]),
        ("SA1 amendment deleted", "SA1", ["--amendment", str(tmp / "missing-001.md"), "--spec", spec, "--constants", consts]),
    ]
    return [(d, c, ["spec215", *a]) for d, c, a in cases]


PLANTERS = {"readme-status": planted_readme_status, "loopback": planted_loopback,
            "engines": planted_engines, "spec215": planted_spec215}


def self_test(sub: str, root: Path) -> tuple[int, int, list[str]]:
    tmp = Path(tempfile.mkdtemp(prefix="mg650-"))
    try:
        cases = PLANTERS[sub](root, tmp)
        errs: list[str] = []
        rejected = 0
        for desc, code, args in cases:
            proc = run_child(args)
            if proc.returncode == 1 and f"ERROR {code}:" in proc.stdout:
                rejected += 1
            else:
                errs.append(f"ERROR SELFTEST: planted case {desc} accepted or wrongly reported "
                            f"(exit {proc.returncode}, expected ERROR {code}): {proc.stdout.strip()[-300:]} {proc.stderr.strip()[-300:]}")
        return rejected, len(cases), errs
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


# ---------------------------------------------------------------------------------------------------------------

TEST_NAMES = {"readme-status": "r6_readme_status", "loopback": "r6_readme_loopback_wording",
              "engines": "r6_engines_determinism_scope", "spec215": "r6_spec215_soft_tempo"}
CTEST_NAMES = {"readme-status": "governance.r6_readme_status", "loopback": "docs.r6_readme_loopback_wording",
               "engines": "docs.r6_engines_determinism_scope", "spec215": "docs.r6_spec215_soft_tempo"}


def run_check(sub: str, ns: argparse.Namespace) -> int:
    root = Path(ns.root).resolve()
    overrides = {k: v for k, v in vars(ns).items() if k not in ("sub", "root", "out") and v is not None}

    def p(key: str, default: str) -> Path:
        return Path(overrides[key]) if key in overrides else root / default

    if sub == "readme-status":
        errs, info, summary = check_readme_status(p("readme", README), p("ledger", LEDGER))
    elif sub == "loopback":
        errs, info, summary = check_loopback(p("readme", README), p("policy", POLICY))
    elif sub == "engines":
        errs, info, summary = check_engines(p("guide", GUIDE), p("generators", GENERATORS))
    else:
        errs, info, summary = check_spec215(p("spec", SPEC215), p("amendment", AMENDMENT215), p("constants", CONSTANTS))
    for line in info:
        print(line)
    for line in errs:
        print(line)
    name = TEST_NAMES[sub]
    if errs:
        print(f"{name}: FAILED ({len(errs)} errors)")
        return 1
    if overrides:
        print(f"{name}: OK {summary}")
        return 0
    rejected, total, st_errs = self_test(sub, root)
    for line in st_errs:
        print(line)
    if st_errs:
        print(f"{name}: FAILED self-test {rejected}/{total} planted rejected")
        return 1
    print(f"{name}: OK {summary}; self-test {rejected}/{total} planted rejected")
    return 0


def run_evidence(ns: argparse.Namespace) -> int:
    root = Path(ns.root).resolve()
    out = Path(ns.out)
    if not out.is_absolute():
        out = root / out
    logs = out.parent / "logs"
    logs.mkdir(parents=True, exist_ok=True)
    rev = subprocess.run(["git", "-C", str(root), "rev-parse", "HEAD"], capture_output=True, text=True).stdout.strip()
    checks = []
    for sub in ("readme-status", "loopback", "engines", "spec215"):
        t0 = time.monotonic()
        proc = run_child([sub, "--root", str(root)])
        dur = round(time.monotonic() - t0, 3)
        log = proc.stdout + proc.stderr
        lp = logs / f"{TEST_NAMES[sub]}.log"
        lp.write_bytes(log.encode("utf-8"))
        ok = [l for l in proc.stdout.splitlines() if l.startswith(TEST_NAMES[sub] + ": ")]
        checks.append({"name": CTEST_NAMES[sub],
                       "command": f"python -I tests/r6/claims_docs/check_claims_docs.py {sub}",
                       "exit_code": proc.returncode, "duration_s": dur,
                       "log": lp.relative_to(root).as_posix() if lp.is_relative_to(root) else str(lp),
                       "log_sha256": hashlib.sha256(log.encode("utf-8")).hexdigest(),
                       "result_line": ok[-1] if ok else ""})
    doc = {"feature": "MG-650", "r6_id": "R6-247", "revision": rev,
           "created_utc": datetime.datetime.now(datetime.timezone.utc).replace(microsecond=0).isoformat(),
           "checks": checks, "all_passed": all(c["exit_code"] == 0 for c in checks),
           "all_under_10s": all(c["duration_s"] < 10 for c in checks)}
    out.write_text(json.dumps(doc, indent=2) + "\n", encoding="utf-8")
    for c in checks:
        print(f"{c['name']}: exit {c['exit_code']} {c['duration_s']}s {c['result_line']}")
    print(f"evidence: {out} all_passed={doc['all_passed']}")
    return 0 if doc["all_passed"] else 1


def main(argv: list[str]) -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    sp = ap.add_subparsers(dest="sub", required=True)
    specs = {"readme-status": ["readme", "ledger"], "loopback": ["readme", "policy"],
             "engines": ["guide", "generators"], "spec215": ["spec", "amendment", "constants"]}
    for sub, opts in specs.items():
        s = sp.add_parser(sub)
        s.add_argument("--root", default=str(DEFAULT_ROOT))
        for o in opts:
            s.add_argument(f"--{o}")
    e = sp.add_parser("evidence")
    e.add_argument("--root", default=str(DEFAULT_ROOT))
    e.add_argument("--out", required=True)
    ns = ap.parse_args(argv)
    try:
        if ns.sub == "evidence":
            return run_evidence(ns)
        return run_check(ns.sub, ns)
    except UsageError as exc:
        print(f"ERROR USAGE: {exc}")
        return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
