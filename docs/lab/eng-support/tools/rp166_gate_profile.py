"""RP-166: gate-time and CI profile (research, read-only).

Reads run-gates.ps1 manifests and ctest logs under an evidence directory, RUN_SERIAL markers in the test CMake
files, and optional read-only `gh` JSON saved beforehand. Prints Markdown tables to stdout; writes nothing else.

    python -I docs/lab/eng-support/tools/rp166_gate_profile.py --evidence C:/GIT/MidiGenesis/.autonomy/evidence \
        --repo C:/GIT/MidiGenesis --tests-root tests [--ci-json ci_all.json --ci-jobs-dir jobs --ci-fail-dir fail]
"""
import argparse
import glob
import json
import os
import re
import statistics
import subprocess
import sys
from collections import Counter, defaultdict
from datetime import datetime, timezone

CURRENT_STEPS = ["configure", "build-debug", "build-release", "test-release",
                 "core-configure", "core-build-release", "core-test-release"]
FULL_SUITE_MIN = 500
TEST_RE = re.compile(r"^\s*\d+/\d+ Test\s+#(\d+): (\S+) \.*\s*(\*{3})?([A-Za-z][A-Za-z :]*?)\s+([\d.]+) sec")
TOTAL_RE = re.compile(r"Total Test time \(real\) =\s*([\d.]+) sec")


def rel(path, repo):
    try:
        return os.path.relpath(path, repo).replace("\\", "/")
    except ValueError:
        return path.replace("\\", "/")


def round_of(run_id):
    rid = re.sub(r"^[a-z]+-", "", run_id)
    if rid < "20261130T120000Z":
        return "R1-2"
    if rid < "20261202T000000Z":
        return "R3"
    return "R4/5"


def load_manifests(evidence):
    runs = []
    for path in glob.glob(os.path.join(evidence, "*", "*", "manifest.json")):
        try:
            with open(path, encoding="utf-8-sig") as fh:
                m = json.load(fh)
        except (OSError, ValueError):
            continue
        if not isinstance(m, dict) or not isinstance(m.get("steps"), list):
            continue
        run_id = m.get("run_id") or os.path.basename(os.path.dirname(path))
        runs.append({"path": path, "feature": m.get("feature", "?"), "run_id": str(run_id),
                     "rev": m.get("source_revision", ""), "steps": m["steps"]})
    runs.sort(key=lambda r: re.sub(r"^[a-z]+-", "", r["run_id"]))
    return runs


def parse_ctest(path):
    tests, total = [], None
    try:
        with open(path, encoding="utf-8", errors="replace") as fh:
            for line in fh:
                m = TEST_RE.match(line)
                if m:
                    status = m.group(4).strip()
                    tests.append({"idx": int(m.group(1)), "name": m.group(2),
                                  "status": "Passed" if status == "Passed" and not m.group(3) else status,
                                  "sec": float(m.group(5))})
                    continue
                t = TOTAL_RE.search(line)
                if t:
                    total = float(t.group(1))
    except OSError:
        return None
    if total is None and not tests:
        return None
    return {"path": path, "tests": tests, "total": total}


def fmt(x):
    return f"{x:.1f}"


def step_section(runs, repo, out):
    by_step = defaultdict(list)
    for r in runs:
        for s in r["steps"]:
            d = s.get("duration_s")
            if isinstance(d, (int, float)) and d >= 0:
                by_step[s.get("name")].append((r, float(d), s.get("exit_code")))
    out.append("### Gate step wall time (all manifests)\n")
    out.append("| step | runs | median s | median min | latest s | max s | latest source | max source |")
    out.append("|---|---|---|---|---|---|---|---|")
    names = CURRENT_STEPS + sorted(n for n in by_step if n not in CURRENT_STEPS)
    for n in names:
        rows = by_step.get(n, [])
        if not rows:
            out.append(f"| {n} | 0 | - | - | - | - | none | none |")
            continue
        vals = [d for _, d, _ in rows]
        latest = rows[-1]
        mx = max(rows, key=lambda x: x[1])
        out.append(f"| {n} | {len(rows)} | {fmt(statistics.median(vals))} | {statistics.median(vals)/60:.1f} | "
                   f"{fmt(latest[1])} | {fmt(mx[1])} | {rel(latest[0]['path'], repo)} | {rel(mx[0]['path'], repo)} |")
    out.append("\n### Trend: median seconds per round (n in brackets)\n")
    out.append("| step | R1-2 | R3 | R4/5 |")
    out.append("|---|---|---|---|")
    for n in CURRENT_STEPS:
        cells = []
        for rnd in ("R1-2", "R3", "R4/5"):
            v = [d for r, d, _ in by_step.get(n, []) if round_of(r["run_id"]) == rnd]
            cells.append(f"{fmt(statistics.median(v))} [{len(v)}]" if v else "-")
        out.append(f"| {n} | " + " | ".join(cells) + " |")
    out.append("\n### Gate runs with the current seven-step gate or a test-release step, R4/5 (time order)\n")
    out.append("| manifest | rev | " + " | ".join(CURRENT_STEPS) + " | total min | failed steps |")
    out.append("|---|---|" + "---|" * len(CURRENT_STEPS) + "---|---|")
    for r in runs:
        if round_of(r["run_id"]) != "R4/5":
            continue
        d = {s.get("name"): s for s in r["steps"]}
        if "test-release" not in d:
            continue
        cells = [fmt(d[n]["duration_s"]) if n in d else "-" for n in CURRENT_STEPS]
        tot = sum(float(s.get("duration_s") or 0) for s in r["steps"])
        failed = [s.get("name") for s in r["steps"] if s.get("exit_code") not in (0, None)]
        out.append(f"| {rel(r['path'], repo)} | {r['rev'][:8]} | " + " | ".join(cells)
                   + f" | {tot/60:.1f} | {','.join(failed) or '-'} |")
    per_day = Counter()
    for r in runs:
        rid = re.sub(r"^[a-z]+-", "", r["run_id"])
        if any(s.get("name") == "test-release" for s in r["steps"]) and rid[:8] in ("20261201", "20261202", "20261203", "20261204"):
            per_day[rid[:8]] += 1
    out.append("\nGate manifests with a test-release step per UTC day: "
               + ", ".join(f"{k}: {v}" for k, v in sorted(per_day.items())) + "\n")


def ctest_logs(evidence, runs, repo):
    """Return list of ctest log dicts with run metadata (gate or ad-hoc)."""
    gate_logs = {}
    for r in runs:
        for s in r["steps"]:
            if str(s.get("name", "")).startswith(("test-", "core-test")) and s.get("log"):
                gate_logs[os.path.normcase(os.path.join(repo, s["log"]))] = (r, s.get("name"))
    logs = []
    for path in glob.glob(os.path.join(evidence, "**", "*.log"), recursive=True):
        key = os.path.normcase(os.path.abspath(path))
        try:
            with open(path, encoding="utf-8", errors="replace") as fh:
                head = fh.read()
        except OSError:
            continue
        if "Total Test time (real)" not in head:
            continue
        p = parse_ctest(path)
        if not p:
            continue
        if key in gate_logs:
            r, step = gate_logs[key]
            p.update(kind="gate", run=r, step=step, order=re.sub(r"^[a-z]+-", "", r["run_id"]), rev=r["rev"])
        else:
            rev = ""
            rf = os.path.join(os.path.dirname(path), "source-revision.txt")
            if os.path.exists(rf):
                with open(rf, encoding="utf-8", errors="replace") as fh:
                    parts = fh.read().split()
                    rev = parts[0] if parts else ""
            p.update(kind="ad-hoc", run=None, step=None,
                     order=datetime.fromtimestamp(os.path.getmtime(path), timezone.utc).strftime("%Y%m%dT%H%M%SZ"), rev=rev)
        logs.append(p)
    logs.sort(key=lambda p: (p["order"], p["path"]))
    return logs


def test_section(logs, repo, out):
    full_rel = [p for p in logs if p["kind"] == "gate" and p["step"] == "test-release" and len(p["tests"]) >= FULL_SUITE_MIN]
    core = [p for p in logs if p["kind"] == "gate" and str(p["step"]).startswith("core-test") and p["tests"]]
    out.append("### Full-suite size and time over gates (test-release, >= 500 tests)\n")
    out.append("| log | tests | failed | serial sum s | real s | parallelism |")
    out.append("|---|---|---|---|---|---|")
    for p in full_rel:
        ssum = sum(t["sec"] for t in p["tests"])
        nf = sum(1 for t in p["tests"] if t["status"] != "Passed")
        out.append(f"| {rel(p['path'], repo)} | {len(p['tests'])} | {nf} | {fmt(ssum)} | {fmt(p['total'] or 0)} | "
                   f"{(ssum / p['total']) if p['total'] else 0:.2f} |")
    for label, group in (("Release (test-release)", full_rel), ("core (core-test*)", core)):
        if not group:
            out.append(f"\nNo {label} log found.\n")
            continue
        p = group[-1]
        ssum = sum(t["sec"] for t in p["tests"])
        out.append(f"\n### Top 30 slowest tests, {label}: {rel(p['path'], repo)}\n")
        out.append(f"Tests {len(p['tests'])}; serial sum {fmt(ssum)} s ({ssum/60:.1f} min); real {fmt(p['total'] or 0)} s "
                   f"({(p['total'] or 0)/60:.1f} min); parallelism {(ssum / p['total']) if p['total'] else 0:.2f}.\n")
        out.append("| rank | test | status | s | share of serial sum |")
        out.append("|---|---|---|---|---|")
        top = sorted(p["tests"], key=lambda t: -t["sec"])[:30]
        for i, t in enumerate(top, 1):
            out.append(f"| {i} | {t['name']} | {t['status']} | {fmt(t['sec'])} | {100*t['sec']/ssum:.1f}% |")
        top30 = sum(t["sec"] for t in top)
        out.append(f"\nTop 30 sum {fmt(top30)} s = {100*top30/ssum:.1f}% of the serial sum.\n")
        if label.startswith("Release"):
            buckets = Counter()
            for t in p["tests"]:
                b = "<1 s" if t["sec"] < 1 else "1-10 s" if t["sec"] < 10 else "10-60 s" if t["sec"] < 60 else ">=60 s"
                buckets[b] += 1
            out.append("Duration buckets: " + ", ".join(f"{k}: {buckets[k]}" for k in ("<1 s", "1-10 s", "10-60 s", ">=60 s")) + "\n")
            prefixes = defaultdict(float)
            for t in p["tests"]:
                prefixes[t["name"].split(".")[0] if "." in t["name"] else "test_* (Qt)"] += t["sec"]
            out.append("Serial seconds by name prefix: " + ", ".join(
                f"{k} {fmt(v)}" for k, v in sorted(prefixes.items(), key=lambda kv: -kv[1])[:10]) + "\n")
    return full_rel


def serial_tests(tests_root):
    files = glob.glob(os.path.join(tests_root, "**", "CMakeLists.txt"), recursive=True) + \
        glob.glob(os.path.join(tests_root, "**", "*.cmake"), recursive=True)
    exact, patterns = {}, []
    for f in sorted(files):
        with open(f, encoding="utf-8", errors="replace") as fh:
            text = fh.read()
        loops = {m.group(1): m.group(2).split() for m in
                 re.finditer(r"foreach\s*\(\s*(\w+)\s+IN\s+ITEMS\s+([^)]*)\)", text)}
        for m in re.finditer(r"set_tests_properties\s*\(([^)]*?)\bPROPERTIES\b([^)]*)\)", text, re.S):
            if "RUN_SERIAL" not in m.group(2):
                continue
            for name in m.group(1).split():
                v = re.fullmatch(r"\$\{(\w+)\}", name)
                if v and v.group(1) in loops:
                    for item in loops[v.group(1)]:
                        exact[item] = f
                elif "${" in name:
                    patterns.append((re.compile("^" + re.sub(r"\\\$\\\{\w+\\\}", r"\\w+", re.escape(name)) + "$"), f))
                else:
                    exact[name] = f
    return exact, patterns


def serial_section(full_rel, tests_root, repo_tests_label, out):
    exact, patterns = serial_tests(tests_root)
    p = full_rel[-1] if full_rel else None
    times = {t["name"]: t["sec"] for t in p["tests"]} if p else {}
    rows = {}
    for n, f in exact.items():
        rows[n] = (f, times.get(n))
    for rx, f in patterns:
        for n in times:
            if rx.match(n) and n not in rows:
                rows[n] = (f, times[n])
    present = {n: v for n, v in rows.items() if v[1] is not None}
    total = sum(v[1] for v in present.values())
    out.append(f"### RUN_SERIAL tests ({len(rows)} names declared; {len(present)} in the latest full log "
               f"{p and os.path.basename(os.path.dirname(p['path']))})\n")
    out.append(f"Summed serial time {fmt(total)} s ({total/60:.1f} min) of real "
               f"{fmt(p['total'] if p else 0)} s. RUN_SERIAL tests run alone, so this sum is a lower bound on the "
               "wall time they add to the parallel suite.\n")
    out.append("| test | s | declared in |")
    out.append("|---|---|---|")
    for n, (f, s) in sorted(present.items(), key=lambda kv: -kv[1][1])[:40]:
        out.append(f"| {n} | {fmt(s)} | {os.path.relpath(f, os.path.dirname(tests_root)).replace(os.sep, '/')} |")
    missing = sorted(n for n, v in rows.items() if v[1] is None)
    out.append(f"\nDeclared but not in that log ({len(missing)}): {', '.join(missing) or 'none'}\n")
    return total, present


def changed_files(git_dir, a, b, cache={}):
    if (a, b) in cache:
        return cache[(a, b)]
    try:
        res = subprocess.run(["git", "-C", git_dir, "diff", "--name-only", a, b], capture_output=True, text=True, timeout=60)
        files = res.stdout.split() if res.returncode == 0 else None
    except (OSError, subprocess.SubprocessError):
        files = None
    cache[(a, b)] = files
    return files


def flaky_section(logs, repo, git_dir, out):
    out.append("### Flaky candidates\n")
    out.append("Tier A: failed then passed on the same source revision. Tier B: failed in a gate and passed in the next "
               "gate of the same step, revisions differ, and no changed path contains the test's base name. "
               "Candidates only, not confirmed flaky.\n")
    out.append("| tier | test | failing log | passing log | rev fail | rev pass | status when failing |")
    out.append("|---|---|---|---|---|---|---|")
    rows = []
    by_rev = defaultdict(list)
    for p in logs:
        if p["rev"]:
            by_rev[p["rev"]].append(p)
    for rev, group in by_rev.items():
        group.sort(key=lambda p: p["order"])
        for i, p in enumerate(group):
            failed = {t["name"]: t["status"] for t in p["tests"] if t["status"] != "Passed"}
            for q in group[i + 1:]:
                passed = {t["name"] for t in q["tests"] if t["status"] == "Passed"}
                for n in sorted(failed):
                    if n in passed:
                        rows.append(("A", n, p, q, failed[n]))
    gates = defaultdict(list)
    for p in logs:
        if p["kind"] == "gate" and len(p["tests"]) >= 50:
            gates[p["step"]].append(p)
    for step, group in gates.items():
        group.sort(key=lambda p: p["order"])
        for p, q in zip(group, group[1:]):
            if not p["rev"] or not q["rev"] or p["rev"] == q["rev"]:
                continue
            failed = {t["name"]: t["status"] for t in p["tests"] if t["status"] != "Passed"}
            passed = {t["name"] for t in q["tests"] if t["status"] == "Passed"}
            cand = [n for n in failed if n in passed]
            if not cand:
                continue
            files = changed_files(git_dir, p["rev"], q["rev"])
            for n in sorted(cand):
                base = n.split(".")[-1]
                base = base[5:] if base.startswith("test_") else base
                if files is None:
                    continue
                if not any(base in f for f in files):
                    rows.append(("B", n, p, q, failed[n]))
    seen = set()
    for tier, n, p, q, st in rows:
        k = (tier, n, p["path"], q["path"])
        if k in seen:
            continue
        seen.add(k)
        out.append(f"| {tier} | {n} | {rel(p['path'], repo)} | {rel(q['path'], repo)} | {p['rev'][:8]} | {q['rev'][:8]} | {st} |")
    cnt = Counter(n for _, n, *_ in rows)
    out.append(f"\nDistinct candidate tests: {len(cnt)}; rows: {len(seen)}.\n")
    allfail = Counter()
    for p in logs:
        if p["kind"] == "gate":
            for t in p["tests"]:
                if t["status"] != "Passed":
                    allfail[t["name"]] += 1
    out.append("Tests failing in the most gate logs: " + ", ".join(f"{n} ({c})" for n, c in allfail.most_common(12)) + "\n")


def ts(s):
    return datetime.fromisoformat(s.replace("Z", "+00:00"))


def ci_section(ci_json, jobs_dir, fail_dir, out):
    with open(ci_json, encoding="utf-8") as fh:
        runs = json.load(fh)
    runs.sort(key=lambda r: r["createdAt"])
    out.append(f"### CI windows-ci: {len(runs)} runs, {runs[0]['createdAt']} .. {runs[-1]['createdAt']} "
               f"(ids {runs[0]['databaseId']} .. {runs[-1]['databaseId']})\n")
    last100 = runs[-100:]
    for label, group in (("last 100", last100), ("all fetched", runs)):
        c = Counter(r["conclusion"] or r["status"] for r in group)
        out.append(f"- Conclusions, {label}: " + ", ".join(f"{k} {v}" for k, v in sorted(c.items())))
    sup, cancelled_minutes = 0, 0.0
    canc = [r for r in runs if r["conclusion"] == "cancelled"]
    for r in canc:
        later = [x for x in runs if x["headBranch"] == r["headBranch"] and x["createdAt"] > r["createdAt"]
                 and ts(x["createdAt"]) <= ts(r["updatedAt"])]
        if later:
            sup += 1
        cancelled_minutes += max(0.0, (ts(r["updatedAt"]) - ts(r["startedAt"])).total_seconds() / 60)
    out.append(f"- Cancelled {len(canc)}, of which superseded by a newer run on the same branch created before the "
               f"cancel: {sup}. Summed created-to-cancel queue span of cancelled runs: {cancelled_minutes:.0f} min. This is "
               "queue time, not runner time: with cancel-in-progress false only queued runs are replaced (a sample "
               "of 8 cancelled runs had 0 jobs).")
    by_day = defaultdict(Counter)
    for r in runs:
        by_day[r["createdAt"][:10]][r["conclusion"] or r["status"]] += 1
    out.append("\n| UTC day | runs | success | failure | cancelled |")
    out.append("|---|---|---|---|---|")
    for d, c in sorted(by_day.items()):
        out.append(f"| {d} | {sum(c.values())} | {c['success']} | {c['failure']} | {c['cancelled']} |")
    # red streaks
    done = [r for r in runs if r["conclusion"] in ("success", "failure")]
    streak, best = [], []
    for r in done:
        if r["conclusion"] == "failure":
            streak.append(r)
            if len(streak) > len(best):
                best = list(streak)
        else:
            streak = []
    if best:
        end = next((r for r in done if r["createdAt"] > best[-1]["createdAt"]), None)
        hrs = ((ts(end["createdAt"]) if end else ts(best[-1]["updatedAt"])) - ts(best[0]["createdAt"])).total_seconds() / 3600
        out.append(f"\nLongest red streak: {len(best)} consecutive completed failures, run {best[0]['databaseId']} "
                   f"({best[0]['createdAt']}) to {best[-1]['databaseId']}; next success {end['databaseId'] if end else 'none'} "
                   f"after {hrs:.1f} h.\n")
    if jobs_dir and os.path.isdir(jobs_dir):
        jobt = defaultdict(list)
        steps_t = defaultdict(list)
        for f in sorted(glob.glob(os.path.join(jobs_dir, "*.json"))):
            rid = os.path.basename(f)[:-5]
            with open(f, encoding="utf-8") as fh:
                jobs = json.load(fh).get("jobs", [])
            for j in jobs:
                if not j.get("completedAt") or j["completedAt"].startswith("0001"):
                    continue
                d = (ts(j["completedAt"]) - ts(j["startedAt"])).total_seconds() / 60
                if d > 5:
                    jobt[j["name"]].append((d, rid, j["conclusion"]))
                for s in j.get("steps", []):
                    if s.get("completedAt") and s.get("startedAt") and not s["completedAt"].startswith("0001") \
                            and s.get("conclusion") == "success":
                        sd = (ts(s["completedAt"]) - ts(s["startedAt"])).total_seconds() / 60
                        steps_t[(j["name"], s["name"])].append((sd, rid))
        out.append("| job (runs > 5 min, fetched job JSON) | n | median min | max min (run) | latest min (run) |")
        out.append("|---|---|---|---|---|")
        for name, v in sorted(jobt.items()):
            mx = max(v)
            out.append(f"| {name} | {len(v)} | {statistics.median(x[0] for x in v):.1f} | {mx[0]:.1f} ({mx[1]}) | {v[-1][0]:.1f} ({v[-1][1]}) |")
        out.append("\n| job / step (successful step instances) | n | median min | max min (run) |")
        out.append("|---|---|---|---|")
        for (jn, sn), v in sorted(steps_t.items(), key=lambda kv: -statistics.median(x[0] for x in kv[1])):
            med = statistics.median(x[0] for x in v)
            if med < 0.5:
                continue
            mx = max(v)
            out.append(f"| {jn} / {sn} | {len(v)} | {med:.1f} | {mx[0]:.1f} ({mx[1]}) |")
    if fail_dir and os.path.isdir(fail_dir):
        out.append("\n| failed run | cause category | evidence (failed tests or first error) |")
        out.append("|---|---|---|")
        cats = Counter()
        for f in sorted(glob.glob(os.path.join(fail_dir, "*.log"))):
            rid = os.path.basename(f)[:-4]
            with open(f, encoding="utf-8", errors="replace") as fh:
                text = fh.read()
            tests = sorted(set(re.findall(r"\d+ - (\S+) \((\w+)\)", text)))
            if re.search(r"LNK1116|LNK1201|LNK1106|LNK1108|LNK1140|C1090|C2471|C1085|C1033", text):
                cat, ev = "infra: runner disk/PDB limits in Debug build", "LNK1116/LNK1201/C2471 (ilk/pdb cannot grow)"
                if tests:
                    ev += "; tests: " + ", ".join(f"{n}({s})" for n, s in tests)
            elif re.search(r"error C\d+", text):
                m = re.search(r"([\w/\\.:-]+\.cpp)\(\d+,\d+\): error (C\d+)", text)
                cat, ev = "compile error", (f"{os.path.basename(m.group(1))} {m.group(2)}" if m else "error C")
            elif "python.exe' failed" in text:
                cat, ev = "infra: Qt install action failed", "install-qt-action python exit 1"
            elif tests:
                cat, ev = "test failure", ", ".join(f"{n}({s})" for n, s in tests)
            else:
                cat, ev = "other", text.strip().splitlines()[0][:80] if text.strip() else "empty log"
            cats[cat] += 1
            out.append(f"| {rid} | {cat} | {ev} |")
        out.append("\nCause counts over the sampled failed runs: " + ", ".join(f"{k} {v}" for k, v in cats.most_common()) + "\n")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--evidence", required=True)
    ap.add_argument("--repo", required=True)
    ap.add_argument("--tests-root", required=True)
    ap.add_argument("--ci-json")
    ap.add_argument("--ci-jobs-dir")
    ap.add_argument("--ci-fail-dir")
    a = ap.parse_args()
    if not os.path.isdir(a.evidence):
        print(f"evidence directory missing: {a.evidence}", file=sys.stderr)
        return 2
    out = []
    runs = load_manifests(a.evidence)
    out.append(f"Input cut-off: {len(runs)} manifests, newest run id {runs[-1]['run_id'] if runs else '-'} "
               f"({runs[-1]['feature'] if runs else '-'}).\n")
    step_section(runs, a.repo, out)
    logs = ctest_logs(a.evidence, runs, a.repo)
    out.append(f"Ctest logs parsed: {len(logs)} ({sum(1 for p in logs if p['kind'] == 'gate')} gate, "
               f"{sum(1 for p in logs if p['kind'] == 'ad-hoc')} ad-hoc).\n")
    full_rel = test_section(logs, a.repo, out)
    serial_section(full_rel, os.path.abspath(a.tests_root), "tests", out)
    flaky_section(logs, a.repo, a.repo, out)
    if a.ci_json:
        ci_section(a.ci_json, a.ci_jobs_dir, a.ci_fail_dir, out)
    else:
        out.append("CI: not measured (no --ci-json given).")
    sys.stdout.write("\n".join(out) + "\n")
    return 0


if __name__ == "__main__":
    sys.exit(main())
