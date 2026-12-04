"""RP-170 golden and fixture churn study.

Read-only mining of git history: counts re-pins of golden, oracle and hash fixture
files, their triggers, size, branch share and timing. Stdlib only; run with
`python -I`. Output is deterministic (sorted keys, no run timestamps).

Usage: python -I docs/lab/eng-support/tools/rp170_golden_churn.py [--ref origin/main]
       [--limit 2000] [--out out/rp170/golden-churn.json]
"""
from __future__ import annotations

import argparse
import json
import re
import statistics
import subprocess
import sys
from collections import Counter, defaultdict

SEP = "\x1e@@RP170@@"
HEX = re.compile(r"\b[0-9a-fA-F]{16,}\b")
MG = re.compile(r"\bMG-(\d{3})\b", re.I)
REPIN_MSG = re.compile(
    r"re-?pin|moved pins|pins moved|"
    r"goldens?\b(?:\W+\w+){0,6}?\W+(?:refresh|regenerat|update|re-check)|"
    r"(?:refresh|regenerat|update|re-check)\w*(?:\W+\w+){0,6}?\W+goldens?\b",
    re.I,
)
GATE_FAIL = re.compile(
    r"failed gate|gate failed|gate (?:was )?red|re-gated?\b|second gate|failing gate|\bred on\b", re.I
)
GATE_EXCLUDE = re.compile(r"gate failure reasons|evaluate\.gate|hard gate|gate-failing song", re.I)


def git(*args: str) -> str:
    r = subprocess.run(["git", *args], capture_output=True, text=True, encoding="utf-8", errors="replace")
    if r.returncode != 0:
        sys.stderr.write(r.stderr)
        raise SystemExit(2)
    return r.stdout


def fixture_class(path: str) -> str | None:
    name = path.rsplit("/", 1)[-1]
    if path.startswith("tests/fixtures/"):
        return "fixtures_dir"
    if "oracle" in name and name.endswith(".json"):
        return "oracle_json"
    if "sha256" in name.lower():
        return "sha256"
    if re.search(r"(^|/)regression/library_[^/]*\.txt$", path):
        return "regression_library"
    if name == "corpus.json":
        return "corpus_json"
    return None


def is_product(path: str) -> bool:
    name = path.rsplit("/", 1)[-1]
    return path.startswith("src/") or name == "CMakeLists.txt" or name.endswith(".cmake") or name == "CMakePresets.json"


def subsystem(path: str) -> str:
    parts = path.split("/")
    if parts[0] == "src" and len(parts) > 2:
        return "src/" + parts[1]
    if parts[0] in ("src",):
        return "src"
    if path.endswith("CMakeLists.txt") or path.endswith(".cmake"):
        return "cmake"
    return parts[0]


def round_of(n: int) -> str:
    if n <= 301:
        return "R1-2"
    if n <= 581:
        return "R3"
    if n <= 611:
        return "R4"
    return "R5"


def load_commits(ref: str, limit: int):
    raw = git("log", ref, f"-n{limit}", "--topo-order", "--numstat", "-M", "--date=iso-strict",
              f"--format={SEP}%H%x1f%P%x1f%ad%x1f%s%x1f%b%x1d")
    status_raw = git("log", ref, f"-n{limit}", "--topo-order", "--name-status", "-M",
                     f"--format={SEP}%H")
    status: dict[str, dict[str, str]] = {}
    for block in status_raw.split(SEP)[1:]:
        lines = block.strip("\n").split("\n")
        sha = lines[0].strip()
        m = {}
        for ln in lines[1:]:
            if not ln.strip():
                continue
            f = ln.split("\t")
            code = f[0][0]
            m[f[-1]] = code
        status[sha] = m
    commits = []
    for block in raw.split(SEP)[1:]:
        head, _, rest = block.partition("\x1d")
        sha, parents, date, subj, body = head.split("\x1f", 4)
        files = []
        for ln in rest.strip("\n").split("\n"):
            if not ln.strip():
                continue
            a, d, p = ln.split("\t", 2)
            if " => " in p:  # rename notation
                p = re.sub(r"\{([^{}]*) => ([^{}]*)\}", r"\2", p)
                p = p.split(" => ")[-1]
                p = p.replace("//", "/")
            files.append({
                "path": p,
                "added": int(a) if a.isdigit() else 0,
                "deleted": int(d) if d.isdigit() else 0,
                "status": status.get(sha, {}).get(p, "M"),
            })
        commits.append({"sha": sha, "parents": parents.split(), "date": date, "subject": subj,
                        "body": body.strip(), "files": files})
    return commits  # newest first, topo order


COMMENT = re.compile(r"^\s*(//|#|/\*|\*)|^\s*$")


def hash_pin_tests(ref: str, limit: int) -> dict[tuple[str, str], dict]:
    """(sha, path) -> {pinned, strict, lines} for test source diffs (outside fixture classes) in which at
    least one line changes only in a hex literal of 16+ digits. strict: every non-comment changed line is
    such a pair (the spec's "diff only changes hex hashes")."""
    raw = git("log", ref, f"-n{limit}", "--no-merges", "-U0", "--format=" + SEP + "%H", "-p",
              "--", "tests/")
    out: dict[tuple[str, str], dict] = {}
    for block in raw.split(SEP)[1:]:
        lines = block.split("\n")
        sha = lines[0].strip()
        state = {"path": None, "minus": [], "plus": []}

        def flush():
            path, minus, plus = state["path"], state["minus"], state["plus"]
            if not path or fixture_class(path) is not None:
                return
            pool = Counter(HEX.sub("#", x) for x in plus if HEX.search(x))
            pinned = 0
            for x in minus:
                if HEX.search(x):
                    k = HEX.sub("#", x)
                    if pool[k] > 0 and x not in plus:
                        pool[k] -= 1
                        pinned += 1
            if pinned:
                m = [x for x in minus if not COMMENT.search(x)]
                pl = [x for x in plus if not COMMENT.search(x)]
                strict = len(m) == len(pl) == pinned
                out[(sha, path)] = {"pinned": pinned, "strict": strict, "lines": len(minus) + len(plus)}

        for ln in lines[1:]:
            if ln.startswith("diff --git "):
                flush()
                state = {"path": ln.split(" b/", 1)[-1], "minus": [], "plus": []}
            elif ln.startswith("--- ") or ln.startswith("+++ ") or ln.startswith("@@"):
                if ln.startswith("+++ /dev/null") or ln.startswith("--- /dev/null"):
                    state["path"] = None
            elif ln.startswith("-"):
                state["minus"].append(ln[1:])
            elif ln.startswith("+"):
                state["plus"].append(ln[1:])
        flush()
    return out


def pct(vals, q):
    if not vals:
        return 0
    s = sorted(vals)
    k = max(0, min(len(s) - 1, int(round(q * (len(s) - 1)))))
    return s[k]


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--ref", default="origin/main")
    ap.add_argument("--limit", type=int, default=2000)
    ap.add_argument("--out")
    args = ap.parse_args()

    head = git("rev-parse", args.ref).strip()
    commits = load_commits(args.ref, args.limit)
    by_sha = {c["sha"]: c for c in commits}
    hashpins = hash_pin_tests(args.ref, args.limit)

    # Round labels: walk oldest -> newest, inherit nearest earlier MG id.
    cur = "R1-2"
    r35_first = None
    for c in reversed(commits):
        ids = [int(x) for x in MG.findall(c["subject"] + " " + c["body"])]
        if ids:
            cur = round_of(max(ids))
        c["round"] = cur
        if r35_first is None and cur != "R1-2" and len(c["parents"]) == 1:
            r35_first = c
    r35_order = {c["sha"]: i for i, c in enumerate(reversed(commits))}
    r35_start = r35_order[r35_first["sha"]] if r35_first else 0
    for c in commits:
        c["r35"] = r35_order[c["sha"]] >= r35_start

    # Feature branches: second parents of first-parent merges.
    fp = git("log", args.ref, f"-n{args.limit}", "--first-parent", "--format=%H %P").split("\n")
    first_parent_line = set()
    merges = []
    for ln in fp:
        if not ln.strip():
            continue
        parts = ln.split()
        first_parent_line.add(parts[0])
        if len(parts) >= 3:
            merges.append(parts)
    branch_of: dict[str, str] = {}
    branches = {}
    for sha, p1, p2, *_ in merges:
        members = [x for x in git("rev-list", p2, f"^{p1}").split() if x in by_sha]
        branches[sha] = members
        for m in members:
            branch_of.setdefault(m, sha)

    nonmerge = [c for c in commits if len(c["parents"]) == 1]
    order = {c["sha"]: i for i, c in enumerate(commits)}  # 0 = newest

    events = []
    renames = 0
    per_commit_events = defaultdict(list)
    for c in nonmerge:
        for f in c["files"]:
            if f["status"] == "R":
                if fixture_class(f["path"]):
                    renames += 1
                continue
            if f["status"] != "M":
                continue
            cls = fixture_class(f["path"])
            hp = hashpins.get((c["sha"], f["path"]))
            if cls is None and hp:
                cls = "hash_only_test" if hp["strict"] else "hash_pin_test"
            if cls is None:
                continue
            ev = {"sha": c["sha"], "path": f["path"], "class": cls,
                  "lines": f["added"] + f["deleted"], "r35": c["r35"]}
            events.append(ev)
            per_commit_events[c["sha"]].append(ev)

    def product_paths(c):
        return [f["path"] for f in c["files"] if is_product(f["path"])]

    separate = {}
    for sha, evs in per_commit_events.items():
        c = by_sha[sha]
        separate[sha] = not product_paths(c)

    # Trigger attribution.
    def nearest_product_commit(c):
        br = branch_of.get(c["sha"])
        idx = order[c["sha"]]
        if br:
            pool = [by_sha[m] for m in branches[br] if order[m] > idx]
        else:
            pool = [x for x in commits[idx + 1:] if x["sha"] in first_parent_line]
        pool.sort(key=lambda x: order[x["sha"]])
        for x in pool:
            if len(x["parents"]) == 1 and product_paths(x):
                return x
        return None

    triggers = Counter()
    trigger_commits = {}
    for sha in per_commit_events:
        c = by_sha[sha]
        src = c if not separate[sha] else nearest_product_commit(c)
        subs = sorted({subsystem(p) for p in product_paths(src)}) if src else ["unknown"]
        if len(subs) > 1 and "cmake" in subs:
            subs.remove("cmake")
        trigger_commits[sha] = src["sha"] if src else None
        if c["r35"]:
            for s in subs:
                triggers[s] += 1

    # Message re-pin commits.
    msg_repin = [c for c in nonmerge if REPIN_MSG.search(c["subject"] + "\n" + c["body"])]

    # Post-failed-gate.
    def gate_failed_text(c):
        t = GATE_EXCLUDE.sub("", c["subject"] + "\n" + c["body"])
        return bool(GATE_FAIL.search(t))

    repin_commit_shas = sorted(per_commit_events, key=lambda s: order[s])
    post_gate = []
    for sha in repin_commit_shas:
        c = by_sha[sha]
        if not c["r35"]:
            continue
        idx = order[sha]
        window = [c] + commits[idx + 1: idx + 6]
        if any(gate_failed_text(x) for x in window):
            post_gate.append(sha)
    lead_fix = [s for s in repin_commit_shas if separate[s] and by_sha[s]["r35"]
                and s in first_parent_line and s not in branch_of]

    # Per-file aggregation.
    pf = defaultdict(lambda: {"repins": 0, "repins_r35": 0, "separate": 0, "lines": []})
    for ev in events:
        d = pf[ev["path"]]
        d["class"] = ev["class"]
        d["repins"] += 1
        if ev["r35"]:
            d["repins_r35"] += 1
            d["lines"].append(ev["lines"])
            if separate[ev["sha"]]:
                d["separate"] += 1
    per_file = []
    for p, d in pf.items():
        per_file.append({"path": p, "class": d["class"], "repins": d["repins"], "repins_r35": d["repins_r35"],
                         "separate_r35": d["separate"], "lines_total_r35": sum(d["lines"]),
                         "lines_median_r35": statistics.median(d["lines"]) if d["lines"] else 0})
    per_file.sort(key=lambda x: (-x["repins_r35"], -x["repins"], x["path"]))

    r35_events = [e for e in events if e["r35"]]
    lines = [e["lines"] for e in r35_events]
    commit_lines = [sum(e["lines"] for e in per_commit_events[s]) for s in repin_commit_shas if by_sha[s]["r35"]]
    class_totals = Counter(e["class"] for e in r35_events)

    r35_merges = [m for m in branches if by_sha.get(m, {}).get("r35")]
    with_sep = [m for m in r35_merges if any(per_commit_events.get(x) and separate[x] for x in branches[m])]
    with_any = [m for m in r35_merges if any(per_commit_events.get(x) for x in branches[m])]

    r35_nonmerge = [c for c in nonmerge if c["r35"]]
    sep_r35 = [s for s in repin_commit_shas if separate[s] and by_sha[s]["r35"]]
    result = {
        "window": {
            "ref": args.ref, "head": head, "commits": len(commits), "nonmerge_commits": len(nonmerge),
            "first_date": commits[-1]["date"] if commits else None,
            "last_date": commits[0]["date"] if commits else None,
            "r35_first_sha": r35_first["sha"] if r35_first else None,
            "r35_first_date": r35_first["date"] if r35_first else None,
            "r35_nonmerge_commits": len(r35_nonmerge),
            "r35_merges": len(r35_merges),
        },
        "events": {"all": len(events), "r35": len(r35_events),
                   "co_changed_r35": sum(1 for e in r35_events if not separate[e["sha"]]),
                   "separate_r35": sum(1 for e in r35_events if separate[e["sha"]])},
        "fixture_renames_excluded": renames,
        "class_totals_r35": dict(sorted(class_totals.items())),
        "repin_commits": {"all": len(repin_commit_shas),
                          "r35": sum(1 for s in repin_commit_shas if by_sha[s]["r35"])},
        "separate_repin_commits": {"all": sum(1 for s in repin_commit_shas if separate[s]), "r35": len(sep_r35),
                                   "shas_r35": sep_r35},
        "message_repin_commits": {"all": len(msg_repin), "r35": sum(1 for c in msg_repin if c["r35"]),
                                  "shas_r35": [c["sha"] for c in msg_repin if c["r35"]]},
        "lines_per_repin_r35": {"median": statistics.median(lines) if lines else 0, "p90": pct(lines, 0.9),
                                "total": sum(lines),
                                "per_commit_median": statistics.median(commit_lines) if commit_lines else 0},
        "triggers_r35": dict(sorted(triggers.items(), key=lambda kv: (-kv[1], kv[0]))),
        "branches_r35": {"merged": len(r35_merges), "with_separate_repin": len(with_sep),
                         "with_any_repin": len(with_any),
                         "fraction_separate": round(len(with_sep) / len(r35_merges), 4) if r35_merges else 0,
                         "fraction_any": round(len(with_any) / len(r35_merges), 4) if r35_merges else 0},
        "post_failed_gate_r35": {"count": len(post_gate), "shas": post_gate},
        "lead_fix_on_main_r35": {"count": len(lead_fix), "shas": lead_fix},
        "hash_pin_test_diffs": {"all": len(hashpins), "strict": sum(1 for v in hashpins.values() if v["strict"]),
                                "pinned_lines": sum(v["pinned"] for v in hashpins.values())},
        "per_file": per_file,
        "separate_commit_details_r35": [
            {"sha": s, "subject": by_sha[s]["subject"][:160], "trigger_sha": trigger_commits[s],
             "files": sorted(e["path"] for e in per_commit_events[s])} for s in sep_r35],
    }
    text = json.dumps(result, indent=1, sort_keys=True, ensure_ascii=True) + "\n"
    if args.out:
        import os
        os.makedirs(os.path.dirname(args.out) or ".", exist_ok=True)
        with open(args.out, "w", encoding="utf-8", newline="\n") as fh:
            fh.write(text)
    else:
        sys.stdout.write(text)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
