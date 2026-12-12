# Assertion map: tests/scripts/test_workspace_sqlite_oracle.py -> tests/scripts/test_workspace_sqlite_oracle_native.cpp

Every `check(` call of the Python oracle maps to one native check id WSO-<old line> (MG-1083h FR-001). Extra native ids:
WSO-ARGS (usage), WSO-056 (fixture exit, the Python `FAIL fixture exited` path), WSO-059 (fixture JSON line present),
WSO-061 (read-only open). Loop checks (WSO-085, 092, 094, 096, 109, 111) run once per row, as in Python; the native run
on the dev fixture performs 87 checks.

| Old line | Python check | Native id | Kind | Note |
|---|---|---|---|---|
| 68 | `check(one("PRAGMA journal_mode") == "wal", "journal_mode is not wal")` | WSO-068 | exact | same condition and message |
| 69 | `check(one("PRAGMA application_id") == 1296520011, "application_id mismatch")` | WSO-069 | exact | same condition and message |
| 72 | `check([f.name for f in files] == [d.name for d in DDLS], f"migration files {[f.name for f ` | WSO-072 | pinned-constant | the pinned list in the oracle is versions 1..10 with 64-hex hashes; drift of src/workspace/schema is caught by WSO-074 and WSO-080 (FR-008) |
| 74 | `check(one("PRAGMA user_version") == expected_migrations[-1][0], "user_version is not the h` | WSO-074 | pinned-constant | user_version equals the highest pinned version |
| 75 | `check(one("PRAGMA integrity_check") == "ok", "integrity_check failed")` | WSO-075 | exact | same condition and message |
| 76 | `check(con.execute("PRAGMA foreign_key_check").fetchall() == [], "foreign_key_check reporte` | WSO-076 | exact | same condition and message |
| 78 | `check(TABLES <= tables, f"missing tables {sorted(TABLES - tables)}")` | WSO-078 | exact | same 24-table constant set |
| 80 | `check(rec == expected_migrations, f"schema_migrations {rec} != {expected_migrations}")` | WSO-080 | pinned-constant | recorded rows equal the ten hand-pinned (version, sha256) constants instead of hashes computed from src/workspace/schema at run time |
| 85 | `check(name == h and len(data) == size, f"blob {h} does not match its content address")` | WSO-085 | exact | same condition and message |
| 88 | `check(seqs == list(range(1, len(seqs) + 1)), f"sequences not 1..n: {seqs}")` | WSO-088 | exact | same condition and message |
| 89 | `check(len(revs) == expected["revisions"], f"revisions {len(revs)} != {expected['revisions'` | WSO-089 | exact | same condition and message |
| 92 | `check(kinds.get(env) == "envelope", f"revision {rid} envelope blob missing or wrong kind")` | WSO-092 | exact | same condition and message |
| 94 | `check(envelope.get("schema") == "mg.revision.envelope/1", f"revision {rid} envelope schema` | WSO-094 | exact | same condition and message |
| 96 | `check(kinds.get(envelope.get(part)) == part, f"revision {rid} component {part} missing")` | WSO-096 | exact | same condition and message |
| 101 | `check(merges == expected["mergeParents"], f"merge revisions {merges}")` | WSO-101 | exact | same condition and message |
| 104 | `check(len(branches) == expected["branches"], f"branches {len(branches)}")` | WSO-104 | exact | same condition and message |
| 109 | `check(seq_of[nxt] < seq_of[cur], f"branch {name}: parent sequence not lower")` | WSO-109 | exact | same condition and message |
| 111 | `check(seq_of.get(cur) == 1, f"branch {name} does not reach the initial revision")` | WSO-111 | exact | same condition and message |
| 112 | `check(one("SELECT count(*) FROM checkpoints") == expected["checkpoints"], "checkpoint coun` | WSO-112 | exact | same condition and message |
| 114 | `check(draft == [("draft",)], "checkpoint draft blob missing")` | WSO-114 | exact | same condition and message |
| 118 | `check(len(dur) >= 1, "no durability.verified event recorded")` | WSO-118 | exact | same condition and message |
| 121 | `check(set(rec) == {"actor", "class", "engine", "foreign_keys", "journal_mode", "synchronou` | WSO-121 | exact | same condition and message |
| 123 | `check(rec.get("journal_mode") == one("PRAGMA journal_mode"), "recorded journal mode differ` | WSO-123 | exact | same condition and message |
| 124 | `check(rec.get("class") == "durable" and rec.get("synchronous") in (2, 3) and rec.get("fore` | WSO-124 | exact | same condition and message |
| 126 | `check(re.fullmatch(r"\d+\.\d+\.\d+", str(rec.get("engine"))) is not None, "engine version ` | WSO-126 | exact | same condition and message |
| 127 | `check(all(str(work) not in p and "workspace.sqlite" not in p for p in dur), "durability re` | WSO-127 | exact | same condition and message |
