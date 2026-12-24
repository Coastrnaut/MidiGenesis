#!/usr/bin/env python3
"""MG-323: independent oracle for the SQLite workspace adapter.

Runs tests/tools/workspace_sqlite_fixture (C++, writes a workspace through mg_workspace_qt), then opens the produced
file read-only with Python's own sqlite3 module (a different SQLite build than Qt's) and verifies, without any project
code: WAL journal mode, application_id, user_version, integrity_check, foreign_key_check, the MG-319 table set, the
recorded migration hash (SHA-256 of the LF-normalised DDL), every blob's content address
(SHA-256 of b"mgblob1 <kind> <size>\\0" + data), strictly increasing revision sequences, every branch head chain
reaching sequence 1 along first parents, the counts the fixture reported, and (MG-337) the recorded durability.verified
event against the journal mode this reader sees.

Usage: python -I tests/scripts/test_workspace_sqlite_oracle.py <fixture-exe> <work-dir> [--program NAME]
Prints "workspace_sqlite_oracle: OK ..." and exits 0, or prints FAIL lines and exits 1. Offline; test-time only.
"""
import hashlib
import json
import re
import sqlite3
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
DDLS = [ROOT / "src" / "workspace" / "schema" / "0001_initial.sql",
        ROOT / "src" / "workspace" / "schema" / "0002_provider_budget.sql",  # MG-485
        ROOT / "src" / "workspace" / "schema" / "0003_provider_audit.sql",  # MG-490
        ROOT / "src" / "workspace" / "schema" / "0004_provider_transcripts.sql",  # MG-491
        ROOT / "src" / "workspace" / "schema" / "0005_request_journal.sql",  # MG-340
        ROOT / "src" / "workspace" / "schema" / "0006_request_journal_provider_link.sql",  # MG-340/MG-485 link
        ROOT / "src" / "workspace" / "schema" / "0007_history_indexes.sql",  # MG-546 history lookup indexes
        ROOT / "src" / "workspace" / "schema" / "0008_prompt_history.sql",  # MG-450 prompt history
        ROOT / "src" / "workspace" / "schema" / "0009_revision_engine_version.sql",  # engine version per revision (item 8)
        ROOT / "src" / "workspace" / "schema" / "0010_revision_build_provenance.sql",  # build provenance per revision (MG-645)
        ROOT / "src" / "workspace" / "schema" / "0011_provider_audit_chain.sql",  # provider audit hash chain (MG-1718)
        ROOT / "src" / "workspace" / "schema" / "0012_provider_budget_guards.sql"]  # concurrent budget guards (MG-2529)
SCHEMA_DIR = ROOT / "src" / "workspace" / "schema"
TABLES = {"schema_migrations", "workspace", "blobs", "branches", "revisions", "revision_parents", "sessions", "tasks",
          "task_dependencies", "attempts", "candidates", "proposals", "decisions", "events", "checkpoints", "audit",
          "view_preferences", "provider_budgets", "provider_attempts", "provider_audit",
          "transcript_settings", "provider_transcripts", "request_journal", "prompt_history"}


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
    run = subprocess.run([exe, *program, str(work)], capture_output=True, text=True, timeout=120)
    if run.returncode != 0:
        print(f"FAIL fixture exited {run.returncode}: {run.stderr.strip()}")
        return 1
    expected = json.loads(run.stdout.strip().splitlines()[-1])
    db = work / "workspace.sqlite"
    con = sqlite3.connect(f"file:{db.as_posix()}?mode=ro", uri=True)
    fails = []

    def check(cond, msg):
        if not cond:
            fails.append(msg)

    one = lambda sql: con.execute(sql).fetchone()[0]
    check(one("PRAGMA journal_mode") == "wal", "journal_mode is not wal")
    check(one("PRAGMA application_id") == 1296520011, "application_id mismatch")
    # Every migration file NNNN_*.sql is recorded with the SHA-256 of its LF-normalised text; user_version = highest.
    files = sorted(SCHEMA_DIR.glob("[0-9][0-9][0-9][0-9]_*.sql"))
    check([f.name for f in files] == [d.name for d in DDLS], f"migration files {[f.name for f in files]} != DDLS")
    expected_migrations = [(int(f.name[:4]), hashlib.sha256(f.read_bytes().replace(b"\r\n", b"\n")).hexdigest()) for f in files]
    check(one("PRAGMA user_version") == expected_migrations[-1][0], "user_version is not the highest migration")
    check(one("PRAGMA integrity_check") == "ok", "integrity_check failed")
    check(con.execute("PRAGMA foreign_key_check").fetchall() == [], "foreign_key_check reported violations")
    tables = {r[0] for r in con.execute("SELECT name FROM sqlite_schema WHERE type = 'table'")}
    check(TABLES <= tables, f"missing tables {sorted(TABLES - tables)}")
    rec = con.execute("SELECT version, sha256 FROM schema_migrations ORDER BY version").fetchall()
    check(rec == expected_migrations, f"schema_migrations {rec} != {expected_migrations}")

    blobs = con.execute("SELECT hash, kind, size, data FROM blobs").fetchall()
    for h, kind, size, data in blobs:
        name = hashlib.sha256(f"mgblob1 {kind} {size}\0".encode("ascii") + bytes(data)).hexdigest()
        check(name == h and len(data) == size, f"blob {h} does not match its content address")
    revs = con.execute("SELECT id, sequence, envelope_hash FROM revisions ORDER BY sequence").fetchall()
    seqs = [r[1] for r in revs]
    check(seqs == list(range(1, len(seqs) + 1)), f"sequences not 1..n: {seqs}")
    check(len(revs) == expected["revisions"], f"revisions {len(revs)} != {expected['revisions']}")
    kinds = dict(con.execute("SELECT hash, kind FROM blobs").fetchall())
    for rid, _, env in revs:
        check(kinds.get(env) == "envelope", f"revision {rid} envelope blob missing or wrong kind")
        envelope = json.loads(bytes(con.execute("SELECT data FROM blobs WHERE hash = ?", (env,)).fetchone()[0]))
        check(envelope.get("schema") == "mg.revision.envelope/1", f"revision {rid} envelope schema")
        for part in ("score", "constraints", "locks"):
            check(kinds.get(envelope.get(part)) == part, f"revision {rid} component {part} missing")
    parents = {}
    for rid, ordinal, pid in con.execute("SELECT revision_id, ordinal, parent_id FROM revision_parents"):
        parents.setdefault(rid, {})[ordinal] = pid
    merges = sum(1 for p in parents.values() if len(p) > 1)
    check(merges == expected["mergeParents"], f"merge revisions {merges}")
    seq_of = {r[0]: r[1] for r in revs}
    branches = con.execute("SELECT name, head_revision FROM branches").fetchall()
    check(len(branches) == expected["branches"], f"branches {len(branches)}")
    for name, head in branches:
        cur, steps = head, 0
        while cur in parents and 0 in parents[cur] and steps < 1000:
            nxt = parents[cur][0]
            check(seq_of[nxt] < seq_of[cur], f"branch {name}: parent sequence not lower")
            cur, steps = nxt, steps + 1
        check(seq_of.get(cur) == 1, f"branch {name} does not reach the initial revision")
    check(one("SELECT count(*) FROM checkpoints") == expected["checkpoints"], "checkpoint count")
    draft = con.execute("SELECT b.kind FROM checkpoints c JOIN blobs b ON b.hash = c.draft_hash").fetchall()
    check(draft == [("draft",)], "checkpoint draft blob missing")
    # MG-337: the writable open recorded its effective durability modes; the persistent journal mode must equal what
    # this independent reader sees (synchronous and foreign_keys are per-connection settings, checked for value only).
    dur = [row[0] for row in con.execute("SELECT payload FROM events WHERE kind = 'durability.verified' ORDER BY seq")]
    check(len(dur) >= 1, "no durability.verified event recorded")
    if dur:
        rec = json.loads(dur[-1])
        check(set(rec) == {"actor", "class", "engine", "foreign_keys", "journal_mode", "synchronous", "warnings"},
              f"durability payload keys {sorted(rec)}")
        check(rec.get("journal_mode") == one("PRAGMA journal_mode"), "recorded journal mode differs from the file's")
        check(rec.get("class") == "durable" and rec.get("synchronous") in (2, 3) and rec.get("foreign_keys") is True,
              f"durability record {rec}")
        check(re.fullmatch(r"\d+\.\d+\.\d+", str(rec.get("engine"))) is not None, "engine version format")
        check(all(str(work) not in p and "workspace.sqlite" not in p for p in dur), "durability record contains a path")
    con.close()
    for f in fails:
        print("FAIL", f)
    if fails:
        return 1
    print(f"workspace_sqlite_oracle: OK (python sqlite {sqlite3.sqlite_version}; {len(revs)} revisions, {len(blobs)} blobs)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
