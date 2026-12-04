#!/usr/bin/env python3
"""MG-570 regression and CI evidence checker (read-only; standard library, git and the owner's `gh` CLI).

  python -I scripts/gate_evidence_check.py manifests [--manifest PATH ...] [--root DIR]
  python -I scripts/gate_evidence_check.py ctest-list --revision SHA --out FILE [--build-root DIR]
  python -I scripts/gate_evidence_check.py verify --manifest PATH --ctest-list FILE [--ci | --ci-json FILE]
                                               [--ci-log FILE] [--out FILE]
  python -I scripts/gate_evidence_check.py --self-test

manifests  Offline check of recorded native gate manifests (default: the latest run referenced by a passing ledger
           record). Exact 40-hex source commit known to git, clean worktree, every step exit 0 with an existing log
           whose SHA-256 matches, configure + Release build + Release tests + Qt-free core configure/build/test
           present, and every test log complete: each listed test passed, the count of distinct tests equals the
           ctest summary, and no Not Run, skipped, disabled, failed or timeout line. Owner 2026-12-04: gate ctest
           steps run with `--repeat until-pass:2`; a test whose counted result line failed but whose uncounted retry
           line for the same test number Passed is a known-flaky pass (listed, not refused). A test that fails twice,
           a final timeout, Not Run or Disabled stays refused.
ctest-list Exports the tree of SHA with `git archive` into a new temporary folder, configures the main and Qt-free core
           presets there (configure only, nothing is built) and writes the `ctest -N` test names of the Release and
           core test presets. The file states the revision; the temporary tree is deleted afterwards.
verify     `manifests` for one manifest, plus "no pass on missing tests": the test names in each test log must equal
           the ctest -N list of the same preset made at the same revision (a list of another revision is refused);
           plus the hosted windows-ci run of the exact commit (`gh run list/view --json`, read-only, or a saved JSON):
           completed, success, every job successful, the Release test step successful; with --ci-log, the CI test log
           must also be complete against the Release list. --out writes a JSON report with every finding.

Exit 0 verified, 1 refused (one 'REFUSED <reason>' line per finding), 2 unreadable input or tool failure. It never
pushes, triggers or reruns anything and writes only the --out report and the ctest-list file.
"""
import argparse
import hashlib
import io
import json
import re
import shutil
import subprocess
import sys
import tarfile
import tempfile
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
LEDGER = Path(".autonomy/ledger.json")
SHA_RE = re.compile(r"^[0-9a-f]{40}$")
RUN_RE = re.compile(r"^\d{8}T\d{6}Z$")
# Step name -> what it must run; at least one name of each group must be present and passed.
REQUIRED = {
    "configure": (("configure",), "cmake --preset windows-msvc"),
    "build-release": (("build-release",), "--preset windows-msvc-release"),
    "test-release": (("test-release",), "ctest --preset windows-msvc-release"),
    "core-configure": (("core-configure",), "cmake --preset windows-msvc-core"),
    "core-build": (("core-build", "core-build-release"), "--preset windows-msvc-core-"),
    "core-test": (("core-test", "core-test-release"), "ctest --preset windows-msvc-core-"),
}
TEST_STEPS = {"test-release": "windows-msvc-release", "test-debug": "windows-msvc-debug",
              "core-test": "windows-msvc-core-debug", "core-test-release": "windows-msvc-core-release"}
RESULT_RE = re.compile(r"^\s*\d+/\d+\s+Test\s+#(\d+):\s+(\S+)\s+\.*\**\s*(.+?)\s+[\d.]+\s+sec\s*$")
SUMMARY_RE = re.compile(r"(\d+)% tests passed,?\s*(?:(\d+) tests? failed )?out of (\d+)")
# Not-run, skipped, disabled, failed or timed-out results as ctest prints them: on result lines and in the summary list
# ("N - name (Failed)"); free test output that happens to contain these words is not matched.
BAD_RE = re.compile(r"^\s*\d+/\d+\s+Test\s+#\d+:.*(?:\*\*\*|\bNot Run\b|\bDisabled\b)"
                    r"|^\s*\d+ - \S+ \((?:Failed|Not Run|Disabled|Timeout|Skipped|SEGFAULT|Exception)\)", re.I)
# Uncounted retry line printed by `ctest --repeat until-pass:2` after a first-attempt failure ("    Test #1: name ...").
RETRY_RE = re.compile(r"^\s*Test\s+#(\d+):\s+(\S+)\s+\.*\**\s*(.+?)\s+[\d.]+\s+sec\s*$")
COUNTED_BAD_RE = re.compile(r"^\s*\d+/\d+\s+Test\s+#(\d+):.*\*\*\*")
LIST_RE = re.compile(r"^\s*Test\s+#\s*\d+:\s+(\S+)\s*$")
GH_LOG_PREFIX = re.compile(r"^[^\t\n]+\t[^\t\n]+\t﻿?\d{4}-\d\d-\d\dT[\d:.]+Z ?", re.M)
CI_WORKFLOW = "windows-ci"
CI_TEST_STEP = "Test Release (headless)"


def sha256(p):
    return hashlib.sha256(Path(p).read_bytes()).hexdigest()


def git(root, *args):
    r = subprocess.run(["git", *args], cwd=root, capture_output=True)
    return r.returncode, r.stdout, r.stderr.decode("utf-8", "replace")


def read_json(p):
    return json.loads(Path(p).read_text(encoding="utf-8-sig"))


def parse_test_log(text):
    """Test names with their final result word, the ctest summary (percent, failed, total), bad lines and the
    known-flaky test names (counted line failed, uncounted `--repeat until-pass:2` retry line Passed)."""
    results, numbers, retries, candidates = {}, {}, {}, []
    for ln in text.splitlines():
        m = RESULT_RE.match(ln)
        if m:
            results[m.group(2)] = m.group(3).strip()
            numbers[m.group(2)] = m.group(1)
        else:
            r = RETRY_RE.match(ln)
            if r:
                retries[r.group(1)] = (r.group(2), r.group(3).strip())
        if BAD_RE.search(ln):
            candidates.append(ln)
    flaky = set()
    for name, num in numbers.items():
        retry = retries.get(num)
        if retry and retry[0] == name and retry[1] == "Passed" and results[name] != "Passed":
            results[name] = "Passed"  # the retry is the test's final result
            flaky.add(num)
    bad = []
    for ln in candidates:
        c = COUNTED_BAD_RE.match(ln)
        if c and c.group(1) in flaky:
            continue
        bad.append(ln.strip()[:160])
    s = SUMMARY_RE.search(text)
    summary = (int(s.group(1)), int(s.group(2) or 0), int(s.group(3))) if s else None
    flaky_names = sorted(n for n, num in numbers.items() if num in flaky)
    return results, summary, bad, flaky_names


def check_test_log(name, text, findings, flaky=None):
    results, summary, bad, flaky_names = parse_test_log(text)
    if flaky is not None:
        flaky.extend(f"{name}: {n}" for n in flaky_names)
    if summary is None:
        findings.append(f"{name}: no ctest summary line")
        return results
    pct, failed, total = summary
    if pct != 100 or failed:
        findings.append(f"{name}: summary {pct}% passed, {failed} failed")
    if len(results) != total:
        findings.append(f"{name}: {len(results)} distinct test result lines, summary says {total}")
    if total == 0:
        findings.append(f"{name}: zero tests ran")
    not_passed = sorted(n for n, r in results.items() if r != "Passed")
    if not_passed:
        findings.append(f"{name}: not passed: {', '.join(not_passed[:10])}")
    for ln in bad[:10]:
        findings.append(f"{name}: not-run/skipped/failed line: {ln}")
    return results


def check_manifest(root, mpath, findings, flaky=None):
    """Returns (manifest, {step name: set(test names)}) and appends findings (and known-flaky passes to flaky)."""
    try:
        m = read_json(mpath)
    except (OSError, ValueError) as e:
        findings.append(f"{mpath}: unreadable manifest ({e})")
        return None, {}
    rel = Path(mpath).as_posix()
    rev = str(m.get("source_revision", ""))
    if not SHA_RE.match(rev):
        findings.append(f"{rel}: source_revision is not an exact 40-hex commit ('{rev}')")
    else:
        repo = root if (root / ".git").exists() else REPO  # history lives in the repository, fixtures in a temp copy
        code, _, _ = git(repo, "cat-file", "-e", rev + "^{commit}")
        if code:
            findings.append(f"{rel}: commit {rev} is not in this repository's history")
    if m.get("worktree_dirty") is not False:
        findings.append(f"{rel}: worktree_dirty is {m.get('worktree_dirty')!r} (must be false)")
    steps = {s.get("name"): s for s in m.get("steps", [])}
    tests = {}
    for name, s in steps.items():
        log = root / str(s.get("log", ""))
        if s.get("exit_code") != 0:
            findings.append(f"{rel}: step {name} exit code {s.get('exit_code')}")
        if not log.is_file():
            findings.append(f"{rel}: step {name} log missing ({s.get('log')})")
            continue
        if sha256(log) != s.get("log_sha256"):
            findings.append(f"{rel}: step {name} log SHA-256 differs from the manifest")
        if name in TEST_STEPS:
            tests[name] = set(check_test_log(f"{rel}:{name}", log.read_text(encoding="utf-8", errors="replace"),
                                             findings, flaky))
    for group, (names, cmd) in REQUIRED.items():
        present = [steps[n] for n in names if n in steps]
        if not present:
            findings.append(f"{rel}: required step {group} missing (one of {', '.join(names)})")
        elif not any(cmd in str(s.get("command", "")) for s in present):
            findings.append(f"{rel}: step {group} did not run '{cmd}'")
    return m, tests


def latest_manifests(root, count=1):
    led = read_json(root / LEDGER)
    runs = {}
    for f in led.get("features", []):
        if f.get("state") != "pass":
            continue
        for c in f.get("checks", []):
            rid, log = c.get("run_id"), c.get("log", "")
            man = Path(log).parent / "manifest.json"
            if rid and RUN_RE.match(rid) and log.startswith(".autonomy/evidence/") and (root / man).is_file():
                runs[rid] = man
    return [runs[k] for k in sorted(runs)[-count:]]


def parse_list(text):
    """A ctest-list file: 'revision: SHA' then '[preset]' sections of test names."""
    rev, lists, cur = None, {}, None
    for ln in text.splitlines():
        s = ln.strip()
        if s.startswith("revision:"):
            rev = s.split(":", 1)[1].strip()
        elif s.startswith("[") and s.endswith("]"):
            cur = s[1:-1]
            lists[cur] = set()
        elif s and cur is not None and not s.startswith("#"):
            lists[cur].add(s)
    return rev, lists


def compare_lists(label, ran, listed, findings):
    missing = sorted(listed - ran)
    extra = sorted(ran - listed)
    if missing:
        findings.append(f"{label}: {len(missing)} listed test(s) missing from the log: {', '.join(missing[:10])}")
    if extra:
        findings.append(f"{label}: {len(extra)} test(s) in the log but not in ctest -N: {', '.join(extra[:10])}")


def gh_json(root, *args):
    r = subprocess.run(["gh", *args], cwd=root, capture_output=True, text=True, encoding="utf-8")
    if r.returncode:
        raise OSError(f"gh {' '.join(args[:2])} failed: {r.stderr.strip()[:200]}")
    return json.loads(r.stdout)


def fetch_ci(root, rev):
    runs = gh_json(root, "run", "list", "--workflow", CI_WORKFLOW, "--commit", rev, "--limit", "20",
                   "--json", "databaseId,headSha,status,conclusion,createdAt")
    runs = [r for r in runs if r.get("headSha") == rev]
    if not runs:
        return {"runs": [], "run": None}
    done = [r for r in runs if r.get("status") == "completed"]
    pick = sorted(done or runs, key=lambda r: r.get("createdAt", ""))[-1]
    view = gh_json(root, "run", "view", str(pick["databaseId"]), "--json",
                   "databaseId,headSha,status,conclusion,workflowName,url,jobs")
    return {"runs": runs, "run": view}


def check_ci(ci, rev, findings):
    run = ci.get("run")
    if not run:
        findings.append(f"ci: no {CI_WORKFLOW} run for commit {rev}")
        return
    if run.get("headSha") != rev:
        findings.append(f"ci: run {run.get('databaseId')} tested {run.get('headSha')}, not {rev}")
    if run.get("status") != "completed":
        findings.append(f"ci: run {run.get('databaseId')} is {run.get('status')}")
    if run.get("conclusion") != "success":
        findings.append(f"ci: run {run.get('databaseId')} conclusion {run.get('conclusion')}")
    jobs = run.get("jobs", [])
    if not jobs:
        findings.append("ci: run lists no jobs")
    for j in jobs:
        if j.get("conclusion") != "success":
            failed = [s.get("name") for s in j.get("steps", []) if s.get("conclusion") not in ("success", "skipped")]
            findings.append(f"ci: job {j.get('name')} {j.get('conclusion')} (steps: {', '.join(failed) or 'none listed'})")
    steps = [s for j in jobs for s in j.get("steps", []) if s.get("name") == CI_TEST_STEP]
    if not steps:
        findings.append(f"ci: step '{CI_TEST_STEP}' not found")
    elif any(s.get("conclusion") != "success" for s in steps):
        findings.append(f"ci: step '{CI_TEST_STEP}' {steps[0].get('conclusion')}")


def cmd_manifests(a):
    root = Path(a.root)
    try:
        paths = [Path(p) for p in a.manifest] if a.manifest else latest_manifests(root, a.latest)
    except (OSError, ValueError) as e:
        print(f"ERROR ledger unreadable ({e})")
        return 2
    if not paths:
        print("REFUSED no recorded gate manifest found")
        return 1
    findings, flaky = [], []
    for p in paths:
        m, tests = check_manifest(root, root / p if not p.is_absolute() else p, findings, flaky)
        if m:
            counts = ", ".join(f"{k} {len(v)}" for k, v in sorted(tests.items()))
            print(f"manifest {Path(p).as_posix()}: {m.get('feature')} {m.get('run_id')} at {m.get('source_revision')} ({counts})")
    for f in flaky:
        print(f"FLAKY {f} (passed only on the --repeat until-pass:2 retry; needs a follow-up fix)")
    for f in findings:
        print(f"REFUSED {f}")
    if findings:
        return 1
    print(f"gate_evidence_check manifests: OK ({len(paths)} manifest(s))")
    return 0


def cmd_ctest_list(a):
    root = Path(a.root)
    rev = a.revision
    code, out, err = git(root, "rev-parse", "--verify", rev + "^{commit}")
    if code:
        print(f"ERROR unknown revision {rev}: {err.strip()[:200]}")
        return 2
    full = out.decode().strip()
    code, tar, err = git(root, "archive", "--format=tar", full)
    if code:
        print(f"ERROR git archive failed: {err.strip()[:200]}")
        return 2
    base = Path(tempfile.mkdtemp(prefix="mg570-", dir=a.build_root))
    try:
        with tarfile.open(fileobj=io.BytesIO(tar)) as t:
            t.extractall(base, filter="data")
        lines = [f"revision: {full}", "# ctest -N test names per test preset (configure only; nothing built)"]
        for cfg, presets in (("windows-msvc", ("windows-msvc-release",)),
                             ("windows-msvc-core", ("windows-msvc-core-debug", "windows-msvc-core-release"))):
            r = subprocess.run(["cmake", "--preset", cfg], cwd=base, capture_output=True, text=True)
            if r.returncode:
                print(f"ERROR configure {cfg} failed at {full}: {r.stdout[-400:]}{r.stderr[-400:]}")
                return 2
            for p in presets:
                r = subprocess.run(["ctest", "--preset", p, "-N"], cwd=base, capture_output=True, text=True)
                if r.returncode:
                    print(f"ERROR ctest -N {p} failed: {r.stderr[-300:]}")
                    return 2
                names = [m.group(1) for m in map(LIST_RE.match, r.stdout.splitlines()) if m]
                lines.append(f"[{p}]")
                lines += sorted(names)
                print(f"{p}: {len(names)} tests at {full[:12]}")
        Path(a.out).write_text("\n".join(lines) + "\n", encoding="utf-8")
        print(f"written {a.out}")
        return 0
    finally:
        shutil.rmtree(base, ignore_errors=True)


def verify(root, mpath, list_path, ci, ci_log):
    findings, flaky = [], []
    m, tests = check_manifest(root, mpath, findings, flaky)
    rev = (m or {}).get("source_revision", "")
    report = {"schema": "midigenesis.gate-evidence", "version": 1, "manifest": Path(mpath).as_posix(),
              "feature": (m or {}).get("feature"), "run_id": (m or {}).get("run_id"), "source_revision": rev,
              "steps": [{"name": s.get("name"), "command": s.get("command"), "exit_code": s.get("exit_code"),
                         "log": s.get("log"), "log_sha256": s.get("log_sha256")} for s in (m or {}).get("steps", [])],
              "tests": {k: len(v) for k, v in tests.items()}, "known_flaky": flaky}
    lists = {}
    if list_path:
        lrev, lists = parse_list(Path(list_path).read_text(encoding="utf-8"))
        report["ctest_list"] = {"file": Path(list_path).as_posix(), "sha256": sha256(list_path), "revision": lrev,
                                "presets": {k: len(v) for k, v in lists.items()}}
        if lrev != rev:
            findings.append(f"ctest -N list was made at {lrev}, not at the gated commit {rev}")
        else:
            steps = {s.get("name"): s for s in (m or {}).get("steps", [])}
            for step, ran in tests.items():
                preset = next((p for p in lists if f"--preset {p}" in str(steps[step].get("command", ""))), None)
                if preset is None:
                    findings.append(f"{step}: no ctest -N list for its preset ({steps[step].get('command')})")
                else:
                    compare_lists(f"{step} vs ctest -N {preset}", ran, lists[preset], findings)
    else:
        findings.append("no ctest -N list given: missing tests cannot be ruled out")
    if ci is not None:
        check_ci(ci, rev, findings)
        run = ci.get("run") or {}
        report["ci"] = {"run_id": run.get("databaseId"), "head_sha": run.get("headSha"), "status": run.get("status"),
                        "conclusion": run.get("conclusion"), "url": run.get("url"),
                        "jobs": [{"name": j.get("name"), "conclusion": j.get("conclusion")} for j in run.get("jobs", [])],
                        "other_runs": [r.get("databaseId") for r in ci.get("runs", []) if r.get("databaseId") != run.get("databaseId")]}
        if ci_log:
            text = Path(ci_log).read_text(encoding="utf-8-sig", errors="replace")
            text = GH_LOG_PREFIX.sub("", text)  # `gh run view --log` lines: "<job>\t<step>\t<UTC time> <text>"
            ran = set(check_test_log("ci test log", text, findings))
            if "windows-msvc-release" in lists:
                compare_lists("ci test log vs ctest -N windows-msvc-release", ran, lists["windows-msvc-release"], findings)
            report["ci"]["log_sha256"] = sha256(ci_log)
            report["ci"]["tests"] = len(ran)
    else:
        findings.append("hosted CI not checked")
    report["findings"] = findings
    report["verdict"] = "verified" if not findings else "refused"
    return report


def cmd_verify(a):
    root = Path(a.root)
    mpath = Path(a.manifest)
    mpath = mpath if mpath.is_absolute() else root / mpath
    try:
        ci = None
        if a.ci_json:
            ci = read_json(a.ci_json)
        elif a.ci:
            rev = read_json(mpath).get("source_revision", "")
            ci = fetch_ci(root, rev)
        report = verify(root, mpath, a.ctest_list, ci, a.ci_log)
    except (OSError, ValueError) as e:
        print(f"ERROR {e}")
        return 2
    if a.out:
        Path(a.out).write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(f"{report['feature']} {report['run_id']} at {report['source_revision']}: tests {report['tests']}")
    for f in report["known_flaky"]:
        print(f"FLAKY {f} (passed only on the --repeat until-pass:2 retry; needs a follow-up fix)")
    for f in report["findings"]:
        print(f"REFUSED {f}")
    if report["findings"]:
        return 1
    print("gate_evidence_check verify: OK")
    return 0


# ---------------------------------------------------------------- self-test (synthetic fixtures, no network)
def _log(names, summary_total=None, extra=""):
    total = len(names) if summary_total is None else summary_total
    lines = ["Test project C:/x/build"]
    for i, n in enumerate(names, 1):
        lines.append(f"{i}/{total} Test #{i}: {n} {'.' * 10}   Passed    0.01 sec")
    lines.append(extra)
    lines.append(f"100% tests passed out of {total}")
    return "\n".join(lines) + "\n"


def _retry_log(names, second, summary=None):
    """A `ctest --repeat until-pass:2` log: names[1] fails its counted attempt and its retry ends with `second`."""
    total = len(names)
    lines = ["Test project C:/x/build"]
    for i, n in enumerate(names, 1):
        if i == 2:
            lines += [f"{i}/{total} Test #{i}: {n} {'.' * 10}***Failed    0.03 sec", f"    Start {i}: {n}",
                      f"    Test #{i}: {n} {'.' * 10}{'   ' if second == 'Passed' else '***'}{second}    0.03 sec"]
        else:
            lines.append(f"{i}/{total} Test #{i}: {n} {'.' * 10}   Passed    0.01 sec")
    if summary is None:
        summary = (f"100% tests passed, 0 tests failed out of {total}" if second == "Passed" else
                   f"{100 * (total - 1) // total}% tests passed, 1 tests failed out of {total}" + chr(10) +
                   f"The following tests FAILED:{chr(10)}  2 - {names[1]} ({second})")
    lines.append(summary)
    return chr(10).join(lines) + chr(10)


def _fixture(tmp, rev, mutate=None):
    root = Path(tmp)
    ev = root / ".autonomy/evidence/MG-999/20990101T000000Z"
    ev.mkdir(parents=True, exist_ok=True)
    rel_names = ["a.one", "b.two", "c.three"]
    core_names = ["core.one", "core.two"]
    files = {"configure": "ok\n", "build-debug": "ok\n", "build-release": "ok\n", "test-release": _log(rel_names),
             "core-configure": "ok\n", "core-build-release": "ok\n", "core-test-release": _log(core_names)}
    cmds = {"configure": "cmake --preset windows-msvc", "build-debug": "cmake --build --preset windows-msvc-debug -j 24",
            "build-release": "cmake --build --preset windows-msvc-release -j 24",
            "test-release": "ctest --preset windows-msvc-release --repeat until-pass:2", "core-configure": "cmake --preset windows-msvc-core",
            "core-build-release": "cmake --build --preset windows-msvc-core-release -j 24",
            "core-test-release": "ctest --preset windows-msvc-core-release --repeat until-pass:2"}
    ctx = {"files": files, "cmds": cmds, "rev": rev, "dirty": False, "drop": set(), "exit": {}, "tamper": set(),
           "list_rev": rev, "list_rel": set(rel_names), "list_core": set(core_names),
           "ci": {"run": {"databaseId": 1, "headSha": rev, "status": "completed", "conclusion": "success",
                          "workflowName": CI_WORKFLOW, "url": "https://example.invalid/run/1",
                          "jobs": [{"name": "build-debug", "conclusion": "success", "steps": []},
                                   {"name": "build-test", "conclusion": "success",
                                    "steps": [{"name": CI_TEST_STEP, "conclusion": "success"}]}]}, "runs": []}}
    if mutate:
        mutate(ctx)
    steps = []
    for name, body in ctx["files"].items():
        if name in ctx["drop"]:
            continue
        p = ev / f"{name}.log"
        p.write_text(body, encoding="utf-8")
        h = sha256(p)
        if name in ctx["tamper"]:
            p.write_text(body + "edited\n", encoding="utf-8")
        steps.append({"name": name, "command": ctx["cmds"][name], "exit_code": ctx["exit"].get(name, 0),
                      "log": (p.relative_to(root)).as_posix(), "log_sha256": h})
    man = ev / "manifest.json"
    man.write_text(json.dumps({"feature": "MG-999", "run_id": "20990101T000000Z", "source_revision": ctx["rev"],
                               "worktree_dirty": ctx["dirty"], "kind": "native-windows", "steps": steps}), encoding="utf-8")
    lst = root / "list.txt"
    lst.write_text("\n".join([f"revision: {ctx['list_rev']}", "[windows-msvc-release]", *sorted(ctx["list_rel"]),
                              "[windows-msvc-core-release]", *sorted(ctx["list_core"])]) + "\n", encoding="utf-8")
    return root, man, lst, ctx["ci"]


def self_test():
    code, out, _ = git(REPO, "rev-parse", "HEAD")
    if code:
        print("ERROR git unavailable")
        return 2
    rev = out.decode().strip()
    cases = {
        "dirty worktree": lambda c: c.update(dirty=True),
        "short commit": lambda c: c.update(rev=c["rev"][:12], list_rev=c["rev"][:12]),
        "unknown commit": lambda c: c.update(rev="0" * 40, list_rev="0" * 40),
        "step exit code": lambda c: c["exit"].update({"build-release": 1}),
        "log hash mismatch": lambda c: c["tamper"].add("test-release"),
        "missing core step": lambda c: c["drop"].update({"core-test-release"}),
        "missing release tests": lambda c: c["drop"].update({"test-release"}),
        "missing configure": lambda c: c["drop"].update({"configure"}),
        "core build not core preset": lambda c: c["cmds"].update({"core-build-release": "cmake --build --preset windows-msvc-release"}),
        "test not in log (missing)": lambda c: c["list_rel"].add("d.four"),
        "extra test in log": lambda c: c["list_rel"].discard("c.three"),
        "list of other revision": lambda c: c.update(list_rev="f" * 40),
        "summary count mismatch": lambda c: c["files"].update({"test-release": _log(["a.one", "b.two", "c.three"], summary_total=4)}),
        "skipped test": lambda c: c["files"].update({"test-release": _log(["a.one", "b.two", "c.three"], extra="  4/4 Test #4: e.five ....***Skipped   0.01 sec")}),
        "not run test": lambda c: c["files"].update({"core-test-release": _log(["core.one", "core.two"], extra="The following tests did not run:" + chr(10) + "	  3 - core.three (Not Run)")}),
        "disabled test": lambda c: c["files"].update({"test-release": _log(["a.one", "b.two", "c.three"], extra="  4/4 Test #4: d.four ......***Not Run (Disabled)   0.00 sec")}),
        "failed summary": lambda c: c["files"].update({"test-release": _log(["a.one", "b.two", "c.three"]).replace("100% tests passed", "66% tests passed, 1 tests failed")}),
        "failed twice (retry failed)": lambda c: c["files"].update({"test-release": _retry_log(["a.one", "b.two", "c.three"], "Failed")}),
        "failed twice, summary hidden": lambda c: c["files"].update({"test-release": _retry_log(["a.one", "b.two", "c.three"], "Failed", summary="100% tests passed out of 3")}),
        "retry timed out": lambda c: c["files"].update({"core-test-release": _retry_log(["core.one", "core.two"], "Timeout")}),
        "ci failure": lambda c: c["ci"]["run"].update(conclusion="failure"),
        "ci other commit": lambda c: c["ci"]["run"].update(headSha="e" * 40),
        "ci in progress": lambda c: c["ci"]["run"].update(status="in_progress"),
        "ci job failed": lambda c: c["ci"]["run"]["jobs"][0].update(conclusion="failure"),
        "ci test step missing": lambda c: c["ci"]["run"]["jobs"][1].update(steps=[]),
        "ci no run": lambda c: c["ci"].update(run=None),
    }
    failures = 0
    with tempfile.TemporaryDirectory() as tmp:
        root, man, lst, ci = _fixture(tmp, rev)
        rep = verify(root, man, lst, ci, None)
        if rep["findings"]:
            print("self-test: clean fixture refused: " + "; ".join(rep["findings"]))
            return 1
    for name, mut in cases.items():
        with tempfile.TemporaryDirectory() as tmp:
            root, man, lst, ci = _fixture(tmp, rev, mut)
            rep = verify(root, man, lst, ci, None)
            if not rep["findings"]:
                print(f"self-test: defect '{name}' not detected")
                failures += 1
    with tempfile.TemporaryDirectory() as tmp:  # flaky pass: failed once, passed on the retry -> accepted and listed
        root, man, lst, ci = _fixture(tmp, rev, lambda c: c["files"].update(
            {"test-release": _retry_log(["a.one", "b.two", "c.three"], "Passed")}))
        rep = verify(root, man, lst, ci, None)
        if rep["findings"] or len(rep["known_flaky"]) != 1 or not rep["known_flaky"][0].endswith(": b.two"):
            print(f"self-test: flaky pass not accepted and listed: findings {rep['findings']}, flaky {rep['known_flaky']}")
            failures += 1
    with tempfile.TemporaryDirectory() as tmp:  # no list and no CI: never verified
        root, man, _, _ = _fixture(tmp, rev)
        rep = verify(root, man, None, None, None)
        if rep["verdict"] != "refused":
            print("self-test: verification without a ctest -N list or CI passed")
            failures += 1
    if failures:
        print(f"gate_evidence_check self-test: {failures} undetected")
        return 1
    print(f"gate_evidence_check self-test: OK ({len(cases) + 1} planted defects detected, 1 flaky pass accepted)")
    return 0


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--self-test", action="store_true")
    ap.add_argument("--root", default=str(REPO))
    sub = ap.add_subparsers(dest="cmd")
    p = sub.add_parser("manifests")
    p.add_argument("--manifest", action="append", default=[])
    p.add_argument("--latest", type=int, default=1)
    p = sub.add_parser("ctest-list")
    p.add_argument("--revision", required=True)
    p.add_argument("--out", required=True)
    p.add_argument("--build-root", default=None, help="parent folder of the temporary tree (default: system temp)")
    p = sub.add_parser("verify")
    p.add_argument("--manifest", required=True)
    p.add_argument("--ctest-list")
    g = p.add_mutually_exclusive_group()
    g.add_argument("--ci", action="store_true", help="read the hosted run with gh (read-only)")
    g.add_argument("--ci-json")
    p.add_argument("--ci-log")
    p.add_argument("--out")
    a = ap.parse_args()
    if a.self_test:
        return self_test()
    if a.cmd == "manifests":
        return cmd_manifests(a)
    if a.cmd == "ctest-list":
        return cmd_ctest_list(a)
    if a.cmd == "verify":
        return cmd_verify(a)
    ap.print_help()
    return 2


if __name__ == "__main__":
    sys.exit(main())
