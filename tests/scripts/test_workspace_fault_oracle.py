#!/usr/bin/env python3
"""MG-338: independent all-or-nothing oracle for the atomic revision commit (fault injection at each statement).

Runs tests/tools/workspace_fault_fixture (C++, mg_workspace_qt). The fixture builds identical workspaces
(deterministic ids and clock) and, for every statement k = 1..N of ONE approval commit (score, plan, constraints,
locks and envelope blobs, revision, parent, branch head, approve decision, proposal approval, event), makes
statement k fail through the adapter's test-only statement hook - once before it executes and once after it
executed - and closes the store. This script opens every resulting database read-only with Python's own sqlite3
module (a different SQLite build than Qt's) and, without any project code, computes a canonical content digest of
every table (rows sorted; columns ending in "_at" and durability.verified events - written at open with a random id -
excluded), then checks:
  - the clean run differs from the baseline exactly by the expected commit artefacts (new revision with an attached
    plan and its parent, head moved, one approve decision linking base/result/proposal, proposal approved, one event);
  - every faulted database equals exactly the baseline ("before") or exactly the clean run ("after"), never a mix;
  - every before-phase fault leaves "before" and reports failure; every run reporting success is "after";
  - only the after-phase fault at the final COMMIT may be "after" while reporting failure (conservative);
  - integrity_check and foreign_key_check pass on every database.
Usage: python -I tests/scripts/test_workspace_fault_oracle.py <fixture-exe> <work-dir> [--program NAME]
Prints "workspace_fault_oracle: OK ..." and exits 0, or prints FAIL lines and exits 1. Offline; test-time only.
"""
import hashlib
import json
import sqlite3
import subprocess
import sys
from pathlib import Path

TABLES = ["workspace", "blobs", "branches", "revisions", "revision_parents", "sessions", "tasks", "task_dependencies",
          "attempts", "candidates", "proposals", "decisions", "events", "checkpoints", "audit", "view_preferences",
          "schema_migrations"]


def snapshot(db):
    con = sqlite3.connect(f"file:{Path(db).as_posix()}?mode=ro", uri=True)
    try:
        problems = []
        if con.execute("PRAGMA integrity_check").fetchone()[0] != "ok":
            problems.append("integrity_check")
        if con.execute("PRAGMA foreign_key_check").fetchall():
            problems.append("foreign_key_check")
        state = {}
        for t in TABLES:
            cols = [r[1] for r in con.execute(f"PRAGMA table_info({t})") if not r[1].endswith("_at")]
            where = " WHERE kind <> 'durability.verified'" if t == "events" else ""
            cols_sql = ", ".join(c for c in cols if not (t == "events" and c == "seq"))
            rows = con.execute(f"SELECT {cols_sql} FROM {t}{where}").fetchall()
            state[t] = sorted(repr(r) for r in rows)
        return state, problems, con
    except Exception:
        con.close()
        raise


def digest(state):
    return hashlib.sha256(json.dumps(state, sort_keys=True).encode("utf-8")).hexdigest()


def take_program(argv):
    """Removes `--program NAME` from argv (in place) and returns [NAME], or [] without it (runner program name)."""
    if "--program" not in argv:
        return []
    i = argv.index("--program")
    name = argv[i + 1:i + 2]
    del argv[i:i + 2]
    return name


def main() -> int:
    program = take_program(sys.argv)
    exe, work = sys.argv[1], Path(sys.argv[2])
    run = subprocess.run([exe, *program, str(work)], capture_output=True, text=True, timeout=600)
    if run.returncode != 0:
        print(f"FAIL fixture exited {run.returncode}: {run.stderr.strip()}")
        return 1
    plan = json.loads(run.stdout.strip().splitlines()[-1])
    fails = []

    def check(cond, msg):
        if not cond:
            fails.append(msg)

    before, p0, c0 = snapshot(plan["baseline"])
    after, p1, c1 = snapshot(plan["clean"])
    check(not p0 and not p1, f"baseline/clean integrity {p0} {p1}")
    n = plan["statements"]
    check(n >= 10, f"too few statements observed: {n}")
    check(plan["sql"] and plan["sql"][-1] == "COMMIT", "last statement of the commit is not COMMIT")

    # The clean run's delta is exactly one approval commit.
    def added(t):
        return sorted(set(after[t]) - set(before[t]))
    check(len(added("revisions")) == 1 and "'attached'" in added("revisions")[0], "one new revision with an attached plan")
    check(len(added("revision_parents")) == 1, "one new parent edge")
    check(len(added("decisions")) == 1 and "'approve'" in added("decisions")[0], "one approve decision")
    check(len(added("events")) == 1 and "revision.committed" in added("events")[0], "one commit event")
    check(any("'approved'" in r for r in after["proposals"]) and not any("'approved'" in r for r in before["proposals"]),
          "proposal moved to approved")
    check(after["branches"] != before["branches"], "branch head moved")
    new_kinds = {r.split(", ")[1] for r in added("blobs")}
    check({"'plan'", "'score'", "'envelope'"} <= new_kinds, f"new blobs {sorted(new_kinds)}")
    rev = c1.execute("SELECT id FROM revisions ORDER BY sequence DESC LIMIT 1").fetchone()[0]
    dec = c1.execute("SELECT base_revision, result_revision, proposal_id, actor FROM decisions").fetchone()
    head = c1.execute("SELECT head_revision FROM branches WHERE name = 'main'").fetchone()[0]
    check(dec[1] == rev and head == rev and dec[3] == "user" and dec[2] is not None, f"decision/head links {dec} {head} {rev}")
    c0.close()
    c1.close()
    d_before, d_after = digest(before), digest(after)
    check(d_before != d_after, "baseline equals clean run")

    counts = {"before": 0, "after": 0}
    uncertain = []
    for r in plan["runs"]:
        st, probs, con = snapshot(r["path"])
        con.close()
        d = digest(st)
        tag = f"k={r['k']} {r['phase']} ({plan['sql'][r['k'] - 1][:40]})"
        check(not probs, f"{tag}: {probs}")
        if d == d_before:
            counts["before"] += 1
            check(not r["ok"], f"{tag}: reported success but the file is in the before state")
        elif d == d_after:
            counts["after"] += 1
            if not r["ok"]:
                uncertain.append(tag)
                check(r["phase"] == "after" and r["k"] == n, f"{tag}: after state with failure outside COMMIT")
        else:
            diff = [t for t in TABLES if st[t] != before[t] and st[t] != after[t]]
            check(False, f"{tag}: PARTIAL state (tables {diff})")
        if r["phase"] == "before":
            check(d == d_before and not r["ok"] and r["error"] == "ws.store.io", f"{tag}: before-phase fault not clean")
    check(len(plan["runs"]) == 2 * n, "matrix size")
    for f in fails:
        print("FAIL", f)
    if fails:
        return 1
    print(f"workspace_fault_oracle: OK (python sqlite {sqlite3.sqlite_version}; {n} statements, {2 * n} faults: "
          f"{counts['before']} before, {counts['after']} after, {len(uncertain)} after-with-failure at COMMIT; 0 partial)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
