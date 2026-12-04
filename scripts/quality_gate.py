#!/usr/bin/env python3
"""MG-291: quality release gate. Aggregates the release-quality criteria a machine can check, lists the
owner-blocked criteria as blocked (never passed) and states the release status.

Usage:
  python -I scripts/quality_gate.py run --build-dir DIR [--config Release] [--junit FILE] [--probe EXE [--probe-program NAME]] [--jobs N]
  python -I scripts/quality_gate.py check --build-dir DIR [--config Release] [--probe EXE [--probe-program NAME]] [--file PATH]
  python -I scripts/quality_gate.py scan [--root DIR]

run   records a test run (ctest with JUnit output, excluding the gate's own tests) or reads --junit, evaluates every
      criterion and writes docs/lab/engineering/release/quality-gate.json and docs/lab/engineering/release/quality-gate.md.
check validates the committed report: every criterion present, owner criteria never passed, verdicts consistent,
      every criterion equal to a fresh recomputation from the recorded run plus the current static checks, and the
      recorded run covering every currently registered test.
scan  runs only the forbidden-wording and secret scans (prints path:line and a term number, never the term).
Exit 0 ok, 1 violations, 2 tool error. No network; never reads the sealed holdout or opens the local key file.
The forbidden terms exist in this file only as fragments joined at run time.
"""
import argparse
import json
import re
import subprocess
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))  # python -I: make sibling modules importable
import repo_files  # noqa: E402  (git ls-files based enumeration; never walks build trees or worktrees)

ROOT = Path(__file__).resolve().parent.parent
REPORT = Path("docs/lab/engineering/release/quality-gate.json")
SUMMARY = Path("docs/lab/engineering/release/quality-gate.md")
SCHEMA = "midigenesis.quality_gate"
SELF_TESTS = re.compile(r"^governance\.quality_gate")
RELEASE_STATUS = "research preview"
CLAIM = "not permitted"

# ---- forbidden wording (fragments only; joined at run time) ----
_TERM_PARTS = (("pat", "ent"), ("i", "p", " pol", "icy"))
_ATTRIBUTION_PARTS = (("co-auth", "ored-by"), ("generated with ", "claude ", "code"))


def _rx(parts):
    words = "".join(parts).split(" ")
    return re.compile(r"\b" + r"\s+".join(re.escape(w) for w in words), re.IGNORECASE)


TERMS = [_rx(p) for p in _TERM_PARTS]
ATTRIBUTION = [_rx(p) for p in _ATTRIBUTION_PARTS]

# ---- secrets (fragments only) ----
_KEY_RES = [re.compile("sk-" + "ant-" + r"[a-z0-9]{3,}-[A-Za-z0-9_-]{20,}"),
            re.compile("-----BEGIN " + r"(?:RSA |EC |DSA |OPENSSH |ENCRYPTED )?" + "PRIVATE " + "KEY-----"),
            re.compile(r"\bAK" + r"IA[0-9A-Z]{16}\b")]
_FAKE_MARKERS = ("fake", "not-real")
_B64_LINE = re.compile(r"^[A-Za-z0-9+/=]{40,}$")
_KEY_FILE = "claude-" + "api.txt"
_CRED_NAME_RES = [re.compile(r"^" + re.escape(_KEY_FILE) + r"$", re.I), re.compile(r"\.keys\.txt$", re.I),
                  re.compile(r"-api-keys\.txt$", re.I), re.compile(r"^\.env(\..*)?$", re.I),
                  re.compile(r"\.(pem|pfx|p12)$", re.I), re.compile(r"^id_(rsa|ed25519|ecdsa)$", re.I)]
SKIP_DIRS = {".git", "build", "out", "node_modules", "__pycache__"}

AUTOMATIC = [
    ("T01", "All registered tests passed in one recorded run", []),
    ("T02", "Catalog targets: >= 250 strategies, >= 100 metrics, 20 role profiles",
     ["catalog.integration", "core.metric_catalog_target", "core.quality_probe"]),
    ("T03", "Regression library unchanged or versioned; historical baselines reproduce",
     ["core.regression_library", "core.regression_selftest", "benchmark.round1_baseline", "core.metric_baseline"]),
    ("T04", "Performance within the default-gate ceilings", ["perf.selftest", "perf.ceiling"]),
    ("T05", "Research register, research backlog, protocol, threat model, ledger and scope checks clean",
     ["governance.research_register", "governance.research_backlog", "governance.protocol", "governance.threat_model",
      "governance.ledger_validator", "governance.owner_review", "governance.active_scope", "governance.architecture"]),
    ("T06", "Comparative benchmark and metric validity reports reproduce",
     ["benchmark.comparative_report", "metrics.validity_report"]),
    ("T07", "Exported MusicXML validates against the official schema", ["export.musicxml_xsd"]),
    ("T08", "MCP stdio server is interactive (modern, legacy and interactive sessions)",
     ["mcp.stdio_interactive", "mcp.stdio_modern", "mcp.stdio_legacy"]),
    ("T09", "Offline, Qt-free core and repository hygiene", ["core.standalone", "policy.repo_hygiene"]),
    ("T10", "No forbidden wording in tracked files or commit messages", []),
    ("T11", "No tracked secrets or credential files", ["policy.repo_hygiene", "policy.secret_scan_negative"]),
]
TARGETS = {"metrics": 100, "role_profiles": 20}
# Owner decisions recorded in the ledger (2026-11-30): no study or sessions with participants will be run.
NOT_REQUIRED = {
    "H1": "Owner decision 2026-11-30: no study with human participants will be run (not required).",
    "H2": "Owner decision 2026-11-30: no usability sessions with participants will be run (not required).",
}

OWNER = [
    ("H1", "Blinded listening study (preregistered, owner-run)",
     "consented ratings from the owner-run study in docs/lab/engineering/protocol/human-evidence.json (status complete)",
     "docs/lab/engineering/protocol/human-evidence.json",
     "owner runs the MG-285 study under preregistration v2 and records the ratings; then the owner reviews them"),
    ("H2", "Usability sessions (owner-run)",
     "owner-recorded results of at least 5 sessions x 5 tasks", "docs/lab/engineering/release/owner-evidence/usability.json",
     "owner runs the sessions on a clean install and records task outcomes without personal data"),
    ("O1", "Real-model runs (local LLM, Claude direct MGL, Claude tools, A4)",
     "owner consent, credentials, endpoint and budget; recorded runs with cost", "docs/lab/engineering/benchmarks/round2-comparative-tuning.json",
     "owner enables a provider and runs the blocked arms on the tuning set, then the holdout"),
    ("O2", "Sealed holdout final evaluation", "the one-time owner-run final evaluation report",
     "docs/lab/engineering/benchmarks/final-evaluation.json",
     "owner runs compare_tool final-evaluation once, after tuning is finished"),
    ("O3", "Clean-machine install", "owner-recorded install and first-run on a clean Windows machine",
     "docs/lab/engineering/release/owner-evidence/clean-install.json", "owner installs the package on a clean machine and records the result"),
    ("O4", "DAW imports", "owner-recorded imports of exported MIDI/MusicXML into named DAWs and notation programs",
     "docs/lab/engineering/release/owner-evidence/daw-imports.json", "owner imports the reference exports and records what opened correctly"),
]

MINIMUM_HUMAN_EVIDENCE = {
    "listening": {
        "protocol": "docs/lab/engineering/protocol/preregistration-v2.json (draft) on the frozen v1 outcomes and arms",
        "design": "blinded, loudness-matched, randomised order; anonymised stimulus codes; key opened once after all forms are locked",
        "raters": "at least 8 (target 12), consented",
        "pairs": "30 holdout prompt-seed pairs per comparison",
        "scales": "R1 coherence and R2 prompt fit, 7 levels (X1..X5 exploratory)",
        "decision": "a good-music claim needs A1 vs A0 on R1 rejected by the preregistered Holm-corrected Wilcoxon signed-rank test with a positive effect, Krippendorff alpha (interval) >= 0.667 on R1, and owner acceptance",
        "threshold_status": "0.667 is a project default, reversible by the owner; the rest is preregistered",
        "evidence_file": "docs/lab/engineering/protocol/human-evidence.json",
    },
    "usability": {
        "sessions": "at least 5 owner-run sessions with distinct participants on a clean install",
        "tasks": ["generate from a prompt", "lock a track and regenerate", "edit and recompile MGL", "export MIDI",
                  "export MusicXML"],
        "decision": "each task completed without help by at least 4 of 5 participants",
        "privacy": "recorded consent; no personal data in the repository",
        "threshold_status": "project default, reversible by the owner",
        "evidence_file": "docs/lab/engineering/release/owner-evidence/usability.json",
    },
    "sources": ["S033", "S041", "S042", "S087"],
}


# ---------------- file enumeration ----------------

def tracked_files(root):
    try:
        r = subprocess.run(["git", "-C", str(root), "-c", "core.quotepath=off", "ls-files", "-z"], capture_output=True,
                           timeout=120)
        top = subprocess.run(["git", "-C", str(root), "rev-parse", "--show-toplevel"], capture_output=True, text=True,
                             timeout=60)
        if r.returncode == 0 and top.returncode == 0 and Path(top.stdout.strip()).resolve() == root.resolve():
            return [p for p in r.stdout.decode("utf-8").split("\0") if p], True
    except (OSError, subprocess.SubprocessError):
        pass
    # Not a git work tree top level (self-test temp roots): pruned walk, SKIP_DIRS at any depth.
    return repo_files.list_files(root, untracked=False, use_git=False, skip_any=SKIP_DIRS, skip_top=())


def read_text(path):
    try:
        if path.stat().st_size > 8 * 1024 * 1024:
            return None
        data = path.read_bytes()
    except OSError:
        return None
    if b"\0" in data[:8192]:
        return None
    return data.decode("utf-8", errors="replace")


def commit_messages(root):
    try:
        r = subprocess.run(["git", "-C", str(root), "log", "--format=%h%x00%B%x1e", "HEAD"], capture_output=True,
                           timeout=300)
    except (OSError, subprocess.SubprocessError):
        return None
    if r.returncode != 0:
        return None
    msgs = []
    for rec in r.stdout.decode("utf-8", errors="replace").split("\x1e"):
        rec = rec.strip("\n")
        if "\0" in rec:
            h, body = rec.split("\0", 1)
            msgs.append((h, body))
    return msgs


# ---------------- scans ----------------

_FILE_SCANS: dict = {}  # resolved root -> (files, git, wording hits, secret hits): one read per file per process


def _scan_files(root):
    """Read every tracked file once for both scans (RP-172 D) and keep the result for this process, so a check that
    needs both scans, or several checks in one process (the self-test), read the tree once. Hits, their order and
    the files opened are the same as two separate passes: the key file is never read for wording, credential-named
    files are never read for secrets."""
    key = str(Path(root).resolve())
    if key in _FILE_SCANS:
        return _FILE_SCANS[key]
    files, git = tracked_files(root)
    wording, secrets = [], []
    for rel in files:
        name = Path(rel).name
        cred = any(rx.search(name) for rx in _CRED_NAME_RES)
        if cred:
            secrets.append(f"{rel}: credential file name (not opened)")
        want_wording = name.lower() != _KEY_FILE
        if cred and not want_wording:
            continue
        text = read_text(root / rel)
        if text is None:
            continue
        lines = None
        # A per-line match implies a whole-text match, so files without one skip the line loop (speed only).
        if want_wording and any(rx.search(text) for rx in TERMS):
            lines = text.splitlines()
            for i, line in enumerate(lines, 1):
                for k, rx in enumerate(TERMS, 1):
                    if rx.search(line):
                        wording.append(f"{rel}:{i}: forbidden term #{k}")
        # Every secret hit needs a key pattern on its line, which implies a whole-text match (speed only).
        if not cred and any(rx.search(text) for rx in _KEY_RES):
            lines = lines if lines is not None else text.splitlines()
            for i, line in enumerate(lines, 1):
                if any(m in line.lower() for m in _FAKE_MARKERS):
                    continue
                if _KEY_RES[0].search(line) or _KEY_RES[2].search(line):
                    secrets.append(f"{rel}:{i}: key-shaped string")
                elif _KEY_RES[1].search(line) and i < len(lines) and _B64_LINE.match(lines[i].strip()):
                    # private-key armour only counts with key material on the next line (bare headers are test inputs)
                    secrets.append(f"{rel}:{i}: private key block")
    _FILE_SCANS[key] = (files, git, wording, secrets)
    return _FILE_SCANS[key]


def scan_wording(root):
    files, git, file_hits, _ = _scan_files(root)
    hits = list(file_hits)
    msgs = commit_messages(root) if git else None
    for h, body in msgs or []:
        for k, rx in enumerate(TERMS, 1):
            if rx.search(body):
                hits.append(f"commit {h}: forbidden term #{k}")
        for k, rx in enumerate(ATTRIBUTION, 1):
            if rx.search(body):
                hits.append(f"commit {h}: attribution line #{k}")
    scope = f"{len(files)} {'tracked' if git else 'walked'} files; " + (
        f"{len(msgs)} commit messages" if msgs is not None else "commit messages not available")
    return hits, scope


def scan_secrets(root):
    files, git, _, file_hits = _scan_files(root)
    return list(file_hits), f"{len(files)} {'tracked' if git else 'walked'} files"


# ---------------- test run ----------------

def registered_tests(build_dir, config):
    r = subprocess.run(["ctest", "--test-dir", str(build_dir), "-C", config, "-N", "--show-only=json-v1"],
                       capture_output=True, timeout=300)
    if r.returncode != 0:
        raise RuntimeError("ctest -N failed: " + r.stderr.decode("utf-8", errors="replace")[:300])
    data = json.loads(r.stdout.decode("utf-8", errors="replace"))
    return sorted(t["name"] for t in data.get("tests", []) if not SELF_TESTS.match(t["name"]))


def parse_junit(path):
    tree = ET.parse(path)
    results = {}
    for tc in tree.iter("testcase"):
        name = tc.get("name")
        if not name or SELF_TESTS.match(name):
            continue
        status = (tc.get("status") or "run").lower()
        if tc.find("failure") is not None or tc.find("error") is not None or status == "fail":
            results[name] = "failed"
        elif tc.find("skipped") is not None or status in ("notrun", "disabled"):
            results[name] = "not run"
        else:
            results[name] = "passed"
    return results


def run_ctest(build_dir, config, junit, jobs):
    cmd = ["ctest", "--test-dir", str(build_dir), "-C", config, "-E", "^governance\\.quality_gate",
           "--output-junit", str(junit), "-j", str(jobs)]
    print("running:", " ".join(cmd), flush=True)
    subprocess.run(cmd, timeout=6 * 3600)


def test_run_record(results, config):
    tests = sorted(results)
    failed = sorted(t for t, s in results.items() if s == "failed")
    not_run = sorted(t for t, s in results.items() if s == "not run")
    return {"config": config, "total": len(tests), "passed": len(tests) - len(failed) - len(not_run),
            "failed": failed, "not_run": not_run, "tests": tests}


# ---------------- evaluation ----------------

def probe_counts(probe, program=None):
    if not probe:
        return None
    try:
        r = subprocess.run([str(probe), *([program] if program else [])], capture_output=True, text=True, timeout=120)
    except (OSError, subprocess.SubprocessError):
        return None
    if r.returncode != 0:
        return None
    line = r.stdout.strip().splitlines()[0]
    d = json.loads(line)
    return {"metrics": int(d["metrics"]), "role_profiles": int(d["role_profiles"])}


def tests_outcome(run, names):
    status = {t: "passed" for t in run["tests"]}
    for t in run["failed"]:
        status[t] = "failed"
    for t in run["not_run"]:
        status[t] = "not run"
    bad = []
    for n in names:
        s = status.get(n)
        if s is None:
            bad.append(f"{n} not in the recorded run")
        elif s != "passed":
            bad.append(f"{n} {s}")
    return bad


def evaluate(root, run, probe):
    crit = []
    wording, wscope = scan_wording(root)
    secrets, sscope = scan_secrets(root)
    for cid, title, tests in AUTOMATIC:
        bad, detail, static = [], "", False
        if cid == "T01":
            if run["total"] == 0:
                bad.append("no recorded tests")
            bad += [f"{t} failed" for t in run["failed"]]
            bad += [f"{t} not run" for t in run["not_run"]]
            detail = f"{run['passed']} of {run['total']} recorded tests passed ({run['config']})"
        elif cid == "T02":
            bad = tests_outcome(run, tests)
            if probe is None:
                bad.append("probe unavailable")
                detail = "probe unavailable"
            else:
                for k, target in TARGETS.items():
                    if probe[k] < target:
                        bad.append(f"{k} {probe[k]} < {target}")
                detail = (f"strategies: catalog.integration (target 250); metrics {probe['metrics']} (target 100); "
                          f"role profiles {probe['role_profiles']} (target 20)")
        elif cid == "T10":
            static = True
            bad = wording
            detail = "0 hits" if not wording else f"{len(wording)} hit(s)"
        elif cid == "T11":
            static = True
            bad = tests_outcome(run, tests) + secrets
            detail = ("0 hits" if not secrets else f"{len(secrets)} hit(s)")
        else:
            bad = tests_outcome(run, tests)
            detail = f"{len(tests) - len(bad)} of {len(tests)} mapped tests passed"
        evidence = list(tests)
        if cid == "T10":
            evidence = ["scripts/quality_gate.py scan (tracked text files, commit messages)"]
        if cid == "T11":
            evidence = evidence + ["scripts/quality_gate.py scan (key-shaped strings, credential file names)"]
        crit.append({"id": cid, "title": title, "kind": "automatic", "status": "fail" if bad else "pass",
                     "evidence": evidence, "detail": detail, "problems": bad, "static": static})
    scopes = {"T10": wscope, "T11": sscope}
    return crit, scopes


def owner_criteria(root):
    out = []
    for cid, title, waits, ev, unblock in OWNER:
        status, note = "blocked", "no owner evidence"
        p = root / ev
        if cid in NOT_REQUIRED:
            status, note = "not required", NOT_REQUIRED[cid]
        elif cid == "H1":
            try:
                st = json.loads(p.read_text(encoding="utf-8")).get("status")
            except (OSError, ValueError):
                st = None
            note = f"human evidence status: {st}"
            if st == "complete":
                status = "owner review"
        elif cid == "O1":
            try:
                arms = json.loads(p.read_text(encoding="utf-8")).get("blocked_arms", [])
            except (OSError, ValueError):
                arms = []
            blocked = [a.get("id", "?") for a in arms if a.get("status") == "blocked"]
            note = "blocked arms: " + (", ".join(blocked) if blocked else "none recorded")
            if not blocked:
                status = "owner review"
        elif p.is_file():
            status, note = "owner review", "owner evidence file present; awaiting owner acceptance"
        out.append({"id": cid, "title": title, "kind": "owner", "status": status, "waits_for": waits,
                    "evidence_file": ev, "note": note, "unblock": unblock})
    return out


def limitations(root):
    out = [
        "No automatic criterion measures musical quality; conformance metrics are diagnostics (S041, S042).",
        "Owner-blocked criteria are never passed by automation; the release stays a research preview until the owner accepts the human and owner evidence.",
        "The test run is recorded on one development machine and configuration; it is evidence for this revision only.",
        "Benchmark and validity results are exploratory tuning-set results; the sealed holdout has not been evaluated.",
    ]
    try:
        b = json.loads((root / "docs/lab/engineering/research/round2-backlog.json").read_text(encoding="utf-8"))
        openi = [f"{i['id']} ({i['status']})" for i in b["items"] if i["status"] != "fixed"]
        out.append("Unresolved research backlog items: " + ", ".join(openi) + ".")
    except (OSError, ValueError, KeyError):
        out.append("Research backlog unreadable.")
    return out


def build_report(root, run, probe, base_revision):
    crit, scopes = evaluate(root, run, probe)
    owners = owner_criteria(root)
    tech = "pass" if all(c["status"] == "pass" for c in crit) else "fail"
    return {"schema": SCHEMA, "version": 1, "base_revision": base_revision, "test_run": run, "probe": probe,
            "criteria": crit, "scan_scope": scopes, "owner_criteria": owners, "technical_gate": tech,
            "release_status": RELEASE_STATUS, "good_music_claim": CLAIM,
            "minimum_human_evidence": MINIMUM_HUMAN_EVIDENCE, "limitations": limitations(root)}


# ---------------- markdown ----------------

def to_markdown(rep):
    L = ["# Quality release gate (MG-291)", "",
         "> Generated by `python -I scripts/quality_gate.py run`; checked by CTest `governance.quality_gate`. "
         "Do not edit by hand.", "",
         f"**Release status: {rep['release_status']}.** Good-music claim: **{rep['good_music_claim']}**. "
         f"Technical gate: **{rep['technical_gate']}**.", "",
         f"Recorded test run: {rep['test_run']['config']}, {rep['test_run']['passed']} of {rep['test_run']['total']} "
         f"passed, {len(rep['test_run']['failed'])} failed, {len(rep['test_run']['not_run'])} not run; "
         f"base revision `{rep['base_revision']}` plus the working tree it was recorded from.", "",
         "## Automatic criteria", "", "| Id | Criterion | Status | Detail | Problems |", "|---|---|---|---|---|"]
    for c in rep["criteria"]:
        probs = "; ".join(c["problems"]) if c["problems"] else "-"
        L.append(f"| {c['id']} | {c['title']} | {c['status']} | {c['detail']} | {probs} |")
    L += ["", "Evidence per criterion is listed in the JSON report (`criteria[].evidence`).", "",
          "## Owner-blocked criteria (never passed by automation)", "",
          "| Id | Criterion | Status | Waits for | Evidence file | How to unblock |", "|---|---|---|---|---|---|"]
    for c in rep["owner_criteria"]:
        L.append(f"| {c['id']} | {c['title']} | {c['status']} ({c['note']}) | {c['waits_for']} | "
                 f"`{c['evidence_file']}` | {c['unblock']} |")
    m = rep["minimum_human_evidence"]
    li, us = m["listening"], m["usability"]
    L += ["", "## Minimum human evidence before any good-music claim", "",
          "Defined before any data exist. Sources: " + ", ".join(m["sources"]) + " (register).", "",
          "**Listening.** " + "; ".join(f"{k}: {li[k]}" for k in
                                         ("protocol", "design", "raters", "pairs", "scales", "decision",
                                          "threshold_status", "evidence_file")) + ".", "",
          "**Usability.** " + f"sessions: {us['sessions']}; tasks: {', '.join(us['tasks'])}; decision: "
          f"{us['decision']}; privacy: {us['privacy']}; threshold_status: {us['threshold_status']}; "
          f"evidence_file: {us['evidence_file']}.", "",
          "## Unresolved limitations", ""]
    L += [f"- {x}" for x in rep["limitations"]]
    return "\n".join(L) + "\n"


# ---------------- check ----------------

def check_report(rep, root, build_dir, config, probe_exe, probe_program=None):
    errs = []
    if not isinstance(rep, dict) or rep.get("schema") != SCHEMA or rep.get("version") != 1:
        return ["ERROR schema: must be midigenesis.quality_gate version 1"]
    crit = {c.get("id"): c for c in rep.get("criteria", []) if isinstance(c, dict)}
    owners = {c.get("id"): c for c in rep.get("owner_criteria", []) if isinstance(c, dict)}
    for cid, *_ in AUTOMATIC:
        if cid not in crit:
            errs.append(f"ERROR {cid}: missing")
    for cid, *_ in OWNER:
        if cid not in owners:
            errs.append(f"ERROR {cid}: missing")
    if len(rep.get("criteria", [])) != len(crit) or len(rep.get("owner_criteria", [])) != len(owners):
        errs.append("ERROR criteria: duplicate ids")
    for cid, c in owners.items():
        allowed = ("blocked", "owner review") + (("not required",) if cid in NOT_REQUIRED else ())
        if c.get("status") not in allowed:
            errs.append(f"ERROR {cid}: owner criterion status must be one of {allowed}, never {c.get('status')!r}")
    tech = "pass" if crit and all(c.get("status") == "pass" for c in crit.values()) else "fail"
    if rep.get("technical_gate") != tech:
        errs.append(f"ERROR technical_gate: inconsistent with the criteria (expected {tech})")
    if rep.get("release_status") != RELEASE_STATUS:
        errs.append(f"ERROR release_status: must be '{RELEASE_STATUS}' (automation cannot accept owner evidence)")
    if rep.get("good_music_claim") != CLAIM:
        errs.append(f"ERROR good_music_claim: must be '{CLAIM}'")
    run = rep.get("test_run")
    if not isinstance(run, dict) or not isinstance(run.get("tests"), list):
        return errs + ["ERROR test_run: missing"]
    if build_dir:
        try:
            # tests registered for the configuration the run was recorded in (a Debug-only test is not stale)
            for t in registered_tests(build_dir, run.get("config") or config):
                if t not in run["tests"]:
                    errs.append(f"ERROR stale: registered test {t} is not in the recorded run (re-run the gate)")
        except (RuntimeError, OSError, ValueError, subprocess.SubprocessError) as e:
            errs.append(f"ERROR stale-check: {e}")
    else:
        print("stale-check: skipped (no --build-dir)")
    probe = probe_counts(probe_exe, probe_program) if probe_exe else rep.get("probe")
    if probe_exe and probe is None:
        errs.append("ERROR probe: could not run the probe")
    fresh = build_report(root, run, probe, rep.get("base_revision"))
    fc = {c["id"]: c for c in fresh["criteria"]}
    for cid, c in crit.items():
        f = fc.get(cid)
        if f is None:
            errs.append(f"ERROR {cid}: unknown criterion")
        elif c.get("status") != f["status"]:
            errs.append(f"ERROR {cid}: status does not follow the recorded run and current checks (expected {f['status']})")
        elif {k: c.get(k) for k in ("title", "kind", "evidence", "detail", "problems", "static")} != \
                {k: f[k] for k in ("title", "kind", "evidence", "detail", "problems", "static")}:
            errs.append(f"ERROR {cid}: differs from a fresh recomputation")
    fo = {c["id"]: c for c in fresh["owner_criteria"]}
    for cid, c in owners.items():
        if cid in fo and c != fo[cid] and c.get("status") in ("blocked", "owner review"):
            errs.append(f"ERROR {cid}: differs from the current owner evidence")
    if rep.get("minimum_human_evidence") != MINIMUM_HUMAN_EVIDENCE:
        errs.append("ERROR minimum_human_evidence: differs from the defined minimum")
    if rep.get("limitations") != fresh["limitations"]:
        errs.append("ERROR limitations: differ from the current limitations (re-run the gate)")
    md = root / SUMMARY
    if md.is_file() and md.read_text(encoding="utf-8").replace("\r\n", "\n") != to_markdown(rep):
        errs.append("ERROR summary: docs/lab/engineering/release/quality-gate.md does not match the report")
    return errs


# ---------------- main ----------------

def git_head(root):
    try:
        r = subprocess.run(["git", "-C", str(root), "rev-parse", "--short", "HEAD"], capture_output=True, text=True,
                           timeout=60)
        return r.stdout.strip() if r.returncode == 0 else "unknown"
    except (OSError, subprocess.SubprocessError):
        return "unknown"


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("cmd", choices=["run", "check", "scan"])
    ap.add_argument("--build-dir", type=Path)
    ap.add_argument("--config", default="Release")
    ap.add_argument("--junit", type=Path)
    ap.add_argument("--probe", type=Path)
    ap.add_argument("--probe-program", default=None)
    ap.add_argument("--jobs", type=int, default=8)
    ap.add_argument("--file", type=Path)
    ap.add_argument("--root", type=Path, default=ROOT)
    a = ap.parse_args(argv)
    root = a.root.resolve()
    if a.cmd == "scan":
        w, ws = scan_wording(root)
        s, ss = scan_secrets(root)
        for h in w + s:
            print(h)
        print(f"scan: {len(w)} wording hit(s) ({ws}); {len(s)} secret hit(s) ({ss})")
        return 1 if (w or s) else 0
    if a.cmd == "run":
        if not a.build_dir:
            print("ERROR run needs --build-dir")
            return 2
        junit = a.junit
        if junit is None:
            junit = (a.build_dir / "quality-gate-junit.xml").resolve()  # ctest resolves relative paths against --test-dir
            run_ctest(a.build_dir, a.config, junit, a.jobs)
        try:
            results = parse_junit(junit)
        except (OSError, ET.ParseError) as e:
            print(f"ERROR cannot read JUnit results: {e}")
            return 2
        rep = build_report(root, test_run_record(results, a.config), probe_counts(a.probe, a.probe_program), git_head(root))
        out = root / REPORT
        out.parent.mkdir(parents=True, exist_ok=True)
        out.write_text(json.dumps(rep, indent=1, ensure_ascii=False) + "\n", encoding="utf-8", newline="\n")
        (root / SUMMARY).write_text(to_markdown(rep), encoding="utf-8", newline="\n")
        for c in rep["criteria"]:
            print(f"{c['id']} {c['status']:4} {c['title']}" + (f"  [{'; '.join(c['problems'][:5])}]" if c["problems"] else ""))
        for c in rep["owner_criteria"]:
            print(f"{c['id']} {c['status']} {c['title']}")
        print(f"quality gate: technical {rep['technical_gate']}; release: {rep['release_status']}; "
              f"good-music claim: {rep['good_music_claim']}")
        return 0
    path = a.file or (root / REPORT)
    try:
        rep = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, ValueError) as e:
        print(f"ERROR cannot read {path}: {e}")
        return 2
    errs = check_report(rep, root, a.build_dir, a.config, a.probe, a.probe_program)
    for e in errs:
        print(e)
    if errs:
        print(f"quality gate report: {len(errs)} violation(s)")
        return 1
    print(f"quality gate report: OK (technical {rep['technical_gate']}; release: {rep['release_status']}; "
          f"good-music claim: {rep['good_music_claim']})")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
