"""RP-167 process friction miner (research, doc-only).

Reads only local git objects of one origin/main revision: the commit log, the
ledger history (`git show <hash>:.autonomy/ledger.json` for every commit that
touches it) and replayed merges (`git merge-tree --write-tree`). No network.

Usage:
    python -I docs/lab/eng-support/tools/rp167_mine.py --rev <hash> --out docs/lab/eng-support/rp167-data.json
"""
import argparse
import json
import re
import statistics
import subprocess
import sys

LEDGER = ".autonomy/ledger.json"
RESEARCH_PREFIXES = ("docs(lab)", "docs(paper)", "paper:", "paper(", "specs(research)", "ledger(research)")
CAUSES = ["usage-limit interruption", "merge conflict", "golden moved", "test failure",
          "unticked checklists", "stale evidence after spec edit", "other"]
KEYWORDS = [
    ("usage-limit interruption", re.compile(r"usage limit|usage-limit|limit failure|hit the limit", re.I)),
    ("merge conflict", re.compile(r"conflict", re.I)),
    ("golden moved", re.compile(r"re-?pin|golden|pins? re-?locked", re.I)),
    ("test failure", re.compile(r"^fix\(|fail|flaky|regression case|rejected", re.I)),
    ("unticked checklists", re.compile(r"checklist", re.I)),
    ("stale evidence after spec edit", re.compile(r"stale|spec/plan changed|spec edit|byte-identical|amendment|addendum", re.I)),
]


def git(*args, ok=(0,)):
    p = subprocess.run(["git", *args], capture_output=True, text=True, encoding="utf-8", errors="replace")
    if p.returncode not in ok:
        sys.exit(f"git {' '.join(args)} failed: {p.stderr.strip()}")
    return p.returncode, p.stdout


def mg_ids(text):
    """MG ids named in text, with ranges such as MG-613..MG-617 or MG-613..617 expanded."""
    ids = set()
    for a, b in re.findall(r"MG-(\d+)\s*\.\.\s*(?:MG-)?(\d+)", text, re.I):
        a, b = int(a), int(b)
        if 0 < b - a <= 60:
            ids.update(range(a, b + 1))
    for n in re.findall(r"MG-(\d+)", text, re.I):
        ids.add(int(n))
    return {f"MG-{n:03d}" for n in ids}


def is_research(subject):
    s = subject.lower()
    return s.startswith(RESEARCH_PREFIXES)


def round_of(fid):
    n = int(fid[3:])
    if 302 <= n <= 581:
        return "R3"
    if 582 <= n <= 611:
        return "R4"
    if 612 <= n <= 643:
        return "R5"
    return "R1-2"


def pct(values, q):
    v = sorted(values)
    if not v:
        return None
    k = (len(v) - 1) * q
    lo, hi = int(k), min(int(k) + 1, len(v) - 1)
    return round(v[lo] + (v[hi] - v[lo]) * (k - lo), 2)


def hours(a, b):
    from datetime import datetime
    return round((datetime.fromisoformat(b) - datetime.fromisoformat(a)).total_seconds() / 3600, 2)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--rev", required=True)
    ap.add_argument("--out", required=True)
    a = ap.parse_args()
    rev = git("rev-parse", a.rev)[1].strip()

    # ---- commits
    _, out = git("log", rev, "--reverse", "--format=%H%x09%cI%x09%P%x09%s")
    commits = []
    for line in out.splitlines():
        h, t, parents, subj = line.split("\t", 3)
        commits.append({"h": h, "t": t, "p": parents.split(), "s": subj})
    eng = [c for c in commits if not is_research(c["s"])]
    period = {"first_commit_time": commits[0]["t"], "last_commit_time": commits[-1]["t"],
              "commits": len(commits), "engineering_commits": len(eng),
              "research_commits": len(commits) - len(eng)}

    # ---- ledger snapshots
    _, out = git("log", rev, "--reverse", "--format=%H %cI", "--", LEDGER)
    snaps, bad = [], []
    for line in out.splitlines():
        h, t = line.split(" ", 1)
        rc, body = git("show", f"{h}:{LEDGER}", ok=(0, 128))
        try:
            d = json.loads(body)
        except (json.JSONDecodeError, ValueError):
            bad.append(h[:10])
            continue
        feats = {}
        for f in d.get("features", []):
            run = (f.get("checks") or [{}])[0].get("run_id") if f.get("checks") else None
            feats[f["id"]] = (f.get("state"), f.get("attempts", 0), f.get("source_revision"), run)
        snaps.append((h, t, feats))
    final = {f["id"]: f for f in json.loads(git("show", f"{rev}:{LEDGER}")[1])["features"]}

    hist = {}
    for h, t, feats in snaps:
        for fid, (st, att, src, run) in feats.items():
            r = hist.setdefault(fid, {"first_seen": (h, t, st), "first_nonpending": None, "first_pass": None,
                                      "pass_records": [], "reopens": [], "attempt_rises": [], "prev": None})
            prev = r["prev"]
            if st != "pending" and r["first_nonpending"] is None:
                r["first_nonpending"] = (h, t)
            if st == "pass":
                if r["first_pass"] is None:
                    r["first_pass"] = (h, t)
                key = (src, run)
                if not r["pass_records"] or r["pass_records"][-1][2] != key or (prev and prev[0] != "pass"):
                    r["pass_records"].append((h[:10], t, key))
            if prev:
                if prev[0] == "pass" and st != "pass":
                    r["reopens"].append({"commit": h[:10], "time": t, "from": "pass", "to": st})
                if att > prev[1]:
                    r["attempt_rises"].append({"commit": h[:10], "time": t, "attempts": att})
            r["prev"] = (st, att, src, run)

    # ---- attempts
    dist = {}
    for f in final.values():
        dist[str(f["attempts"])] = dist.get(str(f["attempts"]), 0) + 1
    multi = []
    for fid, f in sorted(final.items()):
        if round_of(fid) != "R1-2" and f["attempts"] >= 2:
            r = hist.get(fid, {})
            multi.append({"id": fid, "round": round_of(fid), "attempts": f["attempts"], "state": f["state"],
                          "attempt_rises": r.get("attempt_rises", []),
                          "pass_records": [p[0] for p in r.get("pass_records", [])]})
    multi_r12 = sorted(fid for fid, f in final.items() if round_of(fid) == "R1-2" and f["attempts"] >= 2)

    # re-recorded while attempts stayed 1 (extra pass records) for R3-5
    rerecorded = sorted(fid for fid, r in hist.items() if round_of(fid) != "R1-2"
                        and len(r["pass_records"]) >= 2 and final[fid]["attempts"] < 2)

    # ---- batch events: ledger commits where >=3 features' attempts rose together
    rises = {}
    for fid, r in hist.items():
        for e in r["attempt_rises"]:
            if e["attempts"] >= 2:
                rises.setdefault(e["commit"], []).append(fid)
    batch_events = [{"commit": c, "ids": sorted(v)} for c, v in sorted(rises.items()) if len(v) >= 3]

    # ---- commits naming each MG id
    named = {}
    for c in commits:
        for fid in mg_ids(c["s"]):
            named.setdefault(fid, []).append(c)

    # ---- cause classification (R3-5 multi-attempt, re-recorded or reopened)
    targets = sorted({m["id"] for m in multi} | set(rerecorded) |
                     {fid for fid, r in hist.items() if r["reopens"] and round_of(fid) != "R1-2"})
    classified = []
    for fid in targets:
        f, r = final[fid], hist.get(fid, {})
        note_text = " ".join(str(n) for n in f.get("notes") or []) + " " + str(f.get("divergence") or "")
        fp = r.get("first_pass")
        if r.get("attempt_rises"):
            fp = (None, r["attempt_rises"][0]["time"])
        times = [p[1] for p in r.get("pass_records", [])] + [e["time"] for e in r.get("reopens", [])]
        last_t = max(times) if times else "9999"
        if f["state"] != "pass":
            last_t = "9999"
        window = [c for c in named.get(fid, []) if fp and fp[1] <= c["t"] <= last_t and not is_research(c["s"])]
        matches = []
        for cause, rx in KEYWORDS:
            if note_text.strip() and rx.search(note_text):
                matches.append((0, cause, "ledger note/divergence"))
        for cause, rx in KEYWORDS:
            for c in window:
                if rx.search(c["s"]):
                    matches.append((1, cause, c["h"][:10]))
                    break
        order = {c: i for i, c in enumerate(CAUSES)}
        matches.sort(key=lambda m: (m[0], order[m[1]]))
        primary = matches[0] if matches else (2, "other", None)
        secondary = sorted({m[1] for m in matches[1:] if m[1] != primary[1]}, key=order.get)
        # Root-cause rule: a Round 5 spec edit made by a checklist review is "unticked checklists".
        if primary[1] == "stale evidence after spec edit" and "unticked checklists" in secondary:
            secondary = sorted((set(secondary) - {"unticked checklists"}) | {primary[1]}, key=order.get)
            ref = next(m[2] for m in matches if m[1] == "unticked checklists")
            primary = (1, "unticked checklists", ref)
        classified.append({"id": fid, "round": round_of(fid), "attempts": f["attempts"],
                           "cause": primary[1], "reference": primary[2], "secondary": secondary,
                           "window_commits": [c["h"][:10] for c in window][:6],
                           "detail": (window[-1]["s"][:140] if window else "")})
    by_cause = {c: sorted(x["id"] for x in classified if x["cause"] == c) for c in CAUSES}

    # ---- durations
    _, out = git("log", rev, "--reverse", "--format=%x00%cI", "--name-only", "--", "specs/")
    spec_first = {}
    for block in out.split("\x00")[1:]:
        lines = [x for x in block.splitlines() if x.strip()]
        t = lines[0]
        for p in lines[1:]:
            parts = p.split("/")
            if len(parts) > 1:
                spec_first.setdefault(parts[1], t)
    rows = []
    for fid, f in sorted(final.items()):
        r = hist.get(fid)
        if not r or not r["first_pass"]:
            continue
        end_h, end = r["first_pass"]
        if r["first_seen"][2] == "pass":
            continue
        # Earliest available start that precedes the first pass (a started_utc
        # written at a later reopen is not the original start).
        sd = (f.get("spec_path") or "").split("/")[-1]
        cands = []
        if f.get("started_utc"):
            cands.append((f["started_utc"], "started_utc"))
        if r["first_nonpending"]:
            cands.append((r["first_nonpending"][1], "first non-pending ledger snapshot"))
        if sd in spec_first:
            cands.append((spec_first[sd], "first spec commit"))
        cands = [c for c in cands if hours(c[0], end) >= 0]
        if not cands:
            continue
        start, src = min(cands, key=lambda c: -hours(c[0], end))
        rows.append({"id": fid, "round": round_of(fid), "start": start, "start_source": src,
                     "end": end, "end_commit": end_h[:10], "hours": hours(start, end)})
    hrs = [x["hours"] for x in rows]
    by_round = {}
    for rd in ("R1-2", "R3", "R4", "R5"):
        v = [x["hours"] for x in rows if x["round"] == rd]
        if v:
            by_round[rd] = {"n": len(v), "median_hours": round(statistics.median(v), 2), "p90_hours": pct(v, 0.9)}
    r35 = [x["hours"] for x in rows if x["round"] != "R1-2"]
    if r35:
        by_round["R3-R5"] = {"n": len(r35), "median_hours": round(statistics.median(r35), 2), "p90_hours": pct(r35, 0.9)}
    chk = set(by_cause["unticked checklists"])
    for label, sel in (("R5 second gate (checklists)", lambda x: x["id"] in chk),
                       ("R5 one gate", lambda x: x["id"] not in chk)):
        v = [x["hours"] for x in rows if x["round"] == "R5" and sel(x)]
        if v:
            by_round[label] = {"n": len(v), "median_hours": round(statistics.median(v), 2), "p90_hours": pct(v, 0.9)}
    src_count = {}
    for x in rows:
        src_count[x["start_source"]] = src_count.get(x["start_source"], 0) + 1
    durations = {"rows": rows, "n": len(rows), "median_hours": round(statistics.median(hrs), 2) if hrs else None,
                 "p90_hours": pct(hrs, 0.9), "by_round": by_round, "start_sources": src_count,
                 "longest": sorted(rows, key=lambda x: -x["hours"])[:8]}

    reopens = sorted(({"id": fid, **e} for fid, r in hist.items() for e in r["reopens"]),
                     key=lambda x: (x["time"], x["id"]))

    # ---- merge replay
    merges = [c for c in commits if len(c["p"]) == 2]
    files, conflicted = {}, []
    for c in merges:
        rc, out = git("merge-tree", "--write-tree", "--name-only", "--no-messages", c["p"][0], c["p"][1], ok=(0, 1))
        if rc == 1:
            paths = sorted(set(x for x in out.splitlines()[1:] if x.strip()))
            conflicted.append({"commit": c["h"][:10], "subject": c["s"][:90], "files": paths})
            for p in paths:
                files.setdefault(p, []).append(c["h"][:10])
    def area(p):
        if p.startswith(".autonomy/"):
            return "ledger and evidence (.autonomy)"
        if p.startswith("docs/lab/engineering/reports/") or p.startswith("docs/lab/engineering/rounds/"):
            return "generated reports (feature-evidence, owner-review)"
        if p in ("docs/research/sources.json", "docs/research/source-register.md") or p.endswith("research-review.md"):
            return "shared append-only registers"
        if p.startswith("docs/"):
            return "docs"
        if p.startswith("tests/fixtures/") or ".expected." in p or "golden" in p.lower():
            return "goldens and fixtures"
        if p.startswith("tests/"):
            return "tests (code and CMake lists)"
        if p.startswith("src/") or p.startswith("include/"):
            return "product source"
        if p.startswith("specs/"):
            return "specs"
        if p.endswith("CMakeLists.txt") or p.startswith("cmake"):
            return "CMake"
        return "other"
    areas = {}
    for p, hs in files.items():
        areas.setdefault(area(p), set()).update(hs)
    reg = {"docs/research/sources.json", "docs/research/source-register.md"}
    only_reg = [c["commit"] for c in conflicted if set(c["files"]) <= reg]
    main_into = [c["commit"] for c in conflicted if re.search(
        r"main into|merge branch 'main'|merge main\b|merge remote-tracking branch 'origin/main'", c["subject"], re.I)]
    conflicts = {"merges_replayed": len(merges), "merges_conflicted": len(conflicted),
                 "conflicted_only_on_source_registers": {"count": len(only_reg), "examples": only_reg[:4]},
                 "conflicted_main_into_branch": {"count": len(main_into), "examples": main_into[:4]},
                 "files": sorted(({"path": p, "merges": len(h), "examples": h[:4]} for p, h in files.items()),
                                 key=lambda x: (-x["merges"], x["path"]))[:25],
                 "areas": sorted(({"area": k, "merges": len(v), "examples": sorted(v)[:3]} for k, v in areas.items()),
                                 key=lambda x: (-x["merges"], x["area"])),
                 "conflicted_merges": conflicted}

    # ---- commit classes (engineering commits only)
    first_merge = {}
    for c in commits:
        if len(c["p"]) == 2 or c["s"].lower().startswith("merge"):
            for fid in mg_ids(c["s"]):
                first_merge.setdefault(fid, c["t"])
    classes = {
        "merge commits (2 parents)": lambda c: len(c["p"]) == 2,
        "main merged into a feature branch": lambda c: re.search(
            r"merge:? (origin/)?main into|merge branch 'main'|merge remote-tracking branch 'origin/main'|merge main\b", c["s"], re.I),
        "re-pin of goldens or pins": lambda c: re.search(r"re-?pin|pins? re-?locked|golden", c["s"], re.I),
        "re-gate or re-record": lambda c: re.search(r"re-?gate|re-?record", c["s"], re.I),
        "revert": lambda c: re.match(r"revert", c["s"], re.I),
        "checklist review fix commits": lambda c: re.search(r"checklist review|close checklist", c["s"], re.I),
        "CI fix commits": lambda c: re.match(r"fix\(ci\)|ci:|fix\(tests\)", c["s"], re.I),
        "ledger bookkeeping commits": lambda c: re.match(r"chore\(ledger\)|ledger:", c["s"], re.I),
        "WIP commits": lambda c: re.search(r"\bwip\b", c["s"], re.I),
    }
    commit_classes = {}
    for name, fn in classes.items():
        hit = [c for c in eng if fn(c)]
        commit_classes[name] = {"count": len(hit), "examples": [c["h"][:10] for c in hit[-4:]]}
    fam = []
    for c in eng:
        m = re.match(r"fix\((MG-\d+)\)", c["s"], re.I)
        if m:
            fid = f"MG-{int(m.group(1)[3:]):03d}"
            if fid in first_merge and c["t"] > first_merge[fid] and len(c["p"]) == 1:
                fam.append({"commit": c["h"][:10], "id": fid, "subject": c["s"][:90]})
    commit_classes["fix(MG-X) after the merge of MG-X"] = {"count": len(fam), "examples": [x["commit"] for x in fam[-4:]],
                                                           "rows": fam}

    # ---- lessons (CLAUDE.md commits that added each lesson)
    lessons = {}
    for key, needle in [("checklists before gate", "Review checklists before implement"),
                        ("resumable agents", "Interrupted agents must be resumable"),
                        ("warm build slots", "Warm build slots"),
                        ("skip debug tests", "Gates skip the Debug tests")]:
        _, o = git("log", rev, "--format=%h %cI", "-S", needle, "--", "CLAUDE.md")
        ls = o.splitlines()
        lessons[key] = ls[-1] if ls else None

    # ---- gates: distinct run ids in the final ledger
    runs = {}
    for f in final.values():
        for ch in f.get("checks") or []:
            if ch.get("run_id") and ch.get("log", "").startswith(".autonomy/evidence/"):
                runs.setdefault(ch["run_id"], set()).add(f["id"])
    gates = {"distinct_run_ids_in_final_ledger": len(runs),
             "largest": sorted(({"run_id": k, "features": len(v)} for k, v in runs.items()),
                               key=lambda x: (-x["features"], x["run_id"]))[:5]}

    data = {"revision": rev, "period": period, "ledger_snapshots": len(snaps), "ledger_snapshots_unparsed": bad,
            "attempts": {"distribution": dict(sorted(dist.items())), "multi_attempt_r3_r5": multi,
                         "multi_attempt_r1_r2": multi_r12, "rerecorded_with_attempts_1": rerecorded},
            "second_gate": {"by_cause": by_cause, "features": classified, "batch_events": batch_events},
            "durations": durations, "reopens": reopens, "conflicts": conflicts,
            "commit_classes": commit_classes, "lessons": lessons, "gates": gates}
    with open(a.out, "w", encoding="utf-8", newline="\n") as fh:
        json.dump(data, fh, indent=1, sort_keys=True)
        fh.write("\n")
    print(f"wrote {a.out}: {len(snaps)} snapshots, {len(classified)} classified, {len(conflicted)}/{len(merges)} merges conflicted")


if __name__ == "__main__":
    main()
