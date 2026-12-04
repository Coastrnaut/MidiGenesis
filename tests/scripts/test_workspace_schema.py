"""MG-319: execute the workspace schema DDL in an independent SQLite engine (Python's sqlite3, test-time oracle only).

Applies src/workspace/schema/0001_initial.sql and 0002_provider_budget.sql (MG-485) to an in-memory database with foreign keys enforced, loads the valid seed
fixture, then proves the negative fixtures fail (orphan references, bounds, enums, typed-id prefixes, STRICT types,
RESTRICT deletes) and that the migration fixtures behave (empty -> v1, re-apply refused, pinned hash). MG-340: applies
migration 0005 (request_journal) on top of v1 and checks version, indexing, constraints and its pinned hash.
Never touches the network; Python's sqlite3 is not a runtime dependency of MidiGenesis.
"""
import hashlib
import re
import sqlite3
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
DDL = ROOT / "src" / "workspace" / "schema" / "0001_initial.sql"
DDL5 = ROOT / "src" / "workspace" / "schema" / "0005_request_journal.sql"
DDL2 = ROOT / "src" / "workspace" / "schema" / "0002_provider_budget.sql"
DDL3 = ROOT / "src" / "workspace" / "schema" / "0003_provider_audit.sql"  # MG-490
DDL4 = ROOT / "src" / "workspace" / "schema" / "0004_provider_transcripts.sql"  # MG-491
DDL6 = ROOT / "src" / "workspace" / "schema" / "0006_request_journal_provider_link.sql"  # MG-340/MG-485 link
DDL7 = ROOT / "src" / "workspace" / "schema" / "0007_history_indexes.sql"  # MG-546 history lookup indexes
DDL8 = ROOT / "src" / "workspace" / "schema" / "0008_prompt_history.sql"  # MG-450 prompt history
DDL9 = ROOT / "src" / "workspace" / "schema" / "0009_revision_engine_version.sql"  # engine version per revision (item 8)
DDL10 = ROOT / "src" / "workspace" / "schema" / "0010_revision_build_provenance.sql"  # build provenance per revision (MG-645)
FIX = ROOT / "tests" / "fixtures" / "workspace" / "schema"
SCHEMA_CPP = ROOT / "src" / "workspace" / "schema.cpp"
REQUIRED = ["schema_migrations", "workspace", "blobs", "revisions", "revision_parents", "branches", "sessions", "tasks",
            "task_dependencies", "attempts", "candidates", "proposals", "decisions", "events", "checkpoints", "audit",
            "view_preferences", "provider_budgets", "provider_attempts", "provider_audit", "transcript_settings",
            "provider_transcripts"]


def ddl_text():
    return DDL.read_bytes().decode("utf-8").replace("\r\n", "\n")


def ddl2_text():
    return DDL2.read_bytes().decode("utf-8").replace("\r\n", "\n")


def ddl3_text():
    return DDL3.read_bytes().decode("utf-8").replace("\r\n", "\n")


def fresh():
    con = sqlite3.connect(":memory:", isolation_level=None)
    con.execute("PRAGMA foreign_keys=ON")
    con.executescript("BEGIN;" + ddl_text() + ddl2_text() + ddl3_text() + ddl4_text() + "COMMIT;")
    return con


def ddl4_text():
    return DDL4.read_bytes().decode("utf-8").replace("\r\n", "\n")


BDG = "bdg_0190163d-8694-739b-aea5-966c26f8ad9{}"
PAT = "pat_0190163d-8694-739b-aea5-966c26f8ad9{}"
TS = "2026-11-30T00:00:00.000Z"


def budget_row(n, kind="session", parent=None, label="s", role=None, limit=0):
    return ("INSERT INTO provider_budgets VALUES (?, ?, ?, ?, ?, ?, 0, 0, 0, 'USD', ?)",
            (BDG.format(n), kind, parent, label, role, limit, TS))


def attempt_row(n, session=1, state="reserved", dispatched=0, usage_known=0, inp=None, role_budget=None):
    return ("INSERT INTO provider_attempts VALUES (?, ?, ?, 'r', 'prof', 'm', ?, ?, 10, 10, NULL, ?, ?, NULL, NULL, 0, '', ?, ?)",
            (PAT.format(n), BDG.format(session), role_budget, state, dispatched, usage_known, inp, TS, TS))


def seeded():
    con = fresh()
    con.executescript("BEGIN;" + (FIX / "v1_seed.sql").read_text(encoding="utf-8") + "COMMIT;")
    return con


def negative_cases():
    """Each case: '-- case: <name> | <expected error substring>' followed by statements until the next case."""
    text = (FIX / "v1_negative.sql").read_text(encoding="utf-8")
    cases = []
    for block in re.split(r"(?m)^-- case: ", text)[1:]:
        head, _, body = block.partition("\n")
        name, _, expect = head.partition("|")
        cases.append((name.strip(), expect.strip(), body.strip()))
    return cases


class SchemaOracle(unittest.TestCase):
    def test_sqlite_supports_strict(self):
        self.assertGreaterEqual(tuple(int(x) for x in sqlite3.sqlite_version.split(".")), (3, 37, 0))

    def test_tables_versions_and_ids(self):
        con = fresh()
        names = {r[0] for r in con.execute("select name from sqlite_master where type='table'")}
        self.assertTrue(set(REQUIRED) <= names, set(REQUIRED) - names)
        self.assertEqual(con.execute("PRAGMA user_version").fetchone()[0], 4)
        self.assertEqual(con.execute("PRAGMA application_id").fetchone()[0], 1296520011)
        for (sql,) in con.execute("select sql from sqlite_master where type='table'"):
            self.assertIn("STRICT", sql.upper())

    def test_every_foreign_key_is_indexed(self):
        con = fresh()
        tables = [r[0] for r in con.execute("select name from sqlite_master where type='table'")]
        for t in tables:
            idx_first = set()
            for _, iname, *_ in con.execute(f"PRAGMA index_list('{t}')"):
                cols = [r[2] for r in con.execute(f"PRAGMA index_info('{iname}')")]
                if cols:
                    idx_first.add(cols[0])
            pk = [r[1] for r in sorted(con.execute(f"PRAGMA table_info('{t}')"), key=lambda r: r[5]) if r[5] > 0]
            for fk in con.execute(f"PRAGMA foreign_key_list('{t}')"):
                col = fk[3]
                self.assertTrue(col in idx_first or (pk and pk[0] == col), f"{t}.{col} has no index")
                self.assertEqual(fk[6], "RESTRICT", f"{t}.{col} must be ON DELETE RESTRICT")

    def test_seed_is_valid(self):
        con = seeded()
        self.assertEqual(con.execute("PRAGMA foreign_key_check").fetchall(), [])
        self.assertEqual(con.execute("PRAGMA integrity_check").fetchone()[0], "ok")
        self.assertEqual(con.execute("select count(*) from revisions").fetchone()[0], 2)

    def test_negative_cases_fail(self):
        cases = negative_cases()
        self.assertGreaterEqual(len(cases), 12)
        for name, expect, body in cases:
            with self.subTest(case=name):
                con = seeded()
                with self.assertRaises(sqlite3.DatabaseError) as cm:
                    con.executescript("BEGIN;" + body + "\nCOMMIT;")
                self.assertIn(expect.lower(), str(cm.exception).lower(), name)

    def test_migration_fixtures(self):
        # Empty database (version 0) -> v1.
        con = sqlite3.connect(":memory:", isolation_level=None)
        self.assertEqual(con.execute("PRAGMA user_version").fetchone()[0], 0)
        con.executescript("BEGIN;" + ddl_text() + "COMMIT;")
        self.assertEqual(con.execute("PRAGMA user_version").fetchone()[0], 1)
        # Re-applying the same migration is refused (tables exist) and leaves the database unchanged.
        with self.assertRaises(sqlite3.DatabaseError):
            con.executescript("BEGIN;" + ddl_text() + "COMMIT;")
        con.execute("ROLLBACK") if con.in_transaction else None
        self.assertEqual(con.execute("PRAGMA user_version").fetchone()[0], 1)
        # A failed migration (fixture with a broken statement at the end) rolls back completely.
        broken = ddl_text() + "\nCREATE TABLE broken (x TEXT) STRICT; INSERT INTO broken VALUES (1, 2);\n"
        con2 = sqlite3.connect(":memory:", isolation_level=None)
        with self.assertRaises(sqlite3.DatabaseError):
            con2.executescript("BEGIN;" + broken + "COMMIT;")
        if con2.in_transaction:
            con2.execute("ROLLBACK")
        self.assertEqual(con2.execute("select count(*) from sqlite_master").fetchone()[0], 0)
        self.assertEqual(con2.execute("PRAGMA user_version").fetchone()[0], 0)

    def test_migration_0005_request_journal(self):
        ddl5 = DDL5.read_bytes().decode("utf-8").replace("\r\n", "\n")
        self.assertIn(f'"{hashlib.sha256(ddl5.encode("utf-8")).hexdigest()}"', SCHEMA_CPP.read_text(encoding="utf-8"),
                      "0005_request_journal.sql changed: add a new migration instead of editing a released one")
        self.assertNotIn("PRAGMA foreign_keys", ddl5)
        self.assertNotIn("application_id", ddl5)
        con = seeded()
        con.executescript("BEGIN;" + ddl5 + "COMMIT;")
        self.assertEqual(con.execute("PRAGMA user_version").fetchone()[0], 5)
        sql = con.execute("select sql from sqlite_master where name='request_journal'").fetchone()[0]
        self.assertIn("STRICT", sql.upper())
        idx = {r[1] for r in con.execute("PRAGMA index_list('request_journal')")}
        self.assertIn("request_journal_retry", idx)
        for fk in con.execute("PRAGMA foreign_key_list('request_journal')"):
            self.assertEqual((fk[2], fk[6]), ("attempts", "RESTRICT"))
        # Valid row for a fresh attempt on the seeded task.
        task = con.execute("select id from tasks limit 1").fetchone()[0]
        att = "att_" + "0" * 8 + "-0000-7000-8000-" + "0" * 12
        ts = "2026-11-30T00:00:00.000Z"
        con.execute("insert into attempts (id, task_id, dispatch_state, reserved_budget_micros, usage_known, created_at, updated_at) "
                    "values (?, ?, 'intent', 10, 0, ?, ?)", (att, task, ts, ts))
        con.execute("insert into request_journal (attempt_id, billable, request_digest, created_at, updated_at) values (?, 1, ?, ?, ?)",
                    (att, "a" * 64, ts, ts))
        self.assertEqual(con.execute("select response_state from request_journal").fetchone()[0], "none")
        bad = [("digest", "insert into request_journal (attempt_id, billable, request_digest, created_at, updated_at) "
                          "values (?, 1, 'XYZ', ?, ?)", (att, ts, ts)),
               ("orphan", "insert into request_journal (attempt_id, billable, request_digest, created_at, updated_at) "
                          "values ('att_missing', 1, ?, ?, ?)", ("b" * 64, ts, ts)),
               ("self-retry", "update request_journal set retry_of = attempt_id", ()),
               ("state", "update request_journal set response_state = 'partial'", ()),
               ("resolution", "update request_journal set resolution = 'maybe'", ()),
               ("billable", "update request_journal set billable = 2", ())]
        for name, stmt, args in bad:
            with self.subTest(case=name):
                with self.assertRaises(sqlite3.DatabaseError):
                    con.execute(stmt, args)
        self.assertEqual(con.execute("PRAGMA foreign_key_check").fetchall(), [])

    def test_migration_0006_request_journal_provider_link(self):
        ddl5 = DDL5.read_bytes().decode("utf-8").replace("\r\n", "\n")
        ddl6 = DDL6.read_bytes().decode("utf-8").replace("\r\n", "\n")
        self.assertIn(f'"{hashlib.sha256(ddl6.encode("utf-8")).hexdigest()}"', SCHEMA_CPP.read_text(encoding="utf-8"),
                      "0006_request_journal_provider_link.sql changed: add a new migration instead of editing a released one")
        self.assertNotIn("PRAGMA foreign_keys", ddl6)
        con = seeded()
        con.executescript("BEGIN;" + ddl5 + ddl6 + "COMMIT;")
        self.assertEqual(con.execute("PRAGMA user_version").fetchone()[0], 6)
        fks = {(fk[3], fk[2], fk[6]) for fk in con.execute("PRAGMA foreign_key_list('request_journal')")}
        self.assertIn(("provider_attempt_id", "provider_attempts", "RESTRICT"), fks)
        idx = {r[1]: r[2] for r in con.execute("PRAGMA index_list('request_journal')")}
        self.assertEqual(idx.get("request_journal_provider_attempt"), 1)
        task = con.execute("select id from tasks limit 1").fetchone()[0]
        att = "att_" + "0" * 8 + "-0000-7000-8000-" + "0" * 12
        ts = "2026-11-30T00:00:00.000Z"
        con.execute("insert into attempts (id, task_id, dispatch_state, reserved_budget_micros, usage_known, created_at, updated_at) "
                    "values (?, ?, 'intent', 0, 0, ?, ?)", (att, task, ts, ts))
        con.execute("insert into request_journal (attempt_id, billable, request_digest, created_at, updated_at) values (?, 1, ?, ?, ?)",
                    (att, "a" * 64, ts, ts))
        self.assertIsNone(con.execute("select provider_attempt_id from request_journal").fetchone()[0])
        with self.assertRaises(sqlite3.DatabaseError):
            con.execute("update request_journal set provider_attempt_id = 'pat_missing'")
        self.assertEqual(con.execute("PRAGMA foreign_key_check").fetchall(), [])

    def test_migration_0007_history_indexes(self):
        # MG-546: additive indexes; an existing schema-6 database upgrades in place with every row unchanged, and the
        # four lookups that scanned or sorted a growing table now search an index without a temporary sort.
        ddl5 = DDL5.read_bytes().decode("utf-8").replace("\r\n", "\n")
        ddl6 = DDL6.read_bytes().decode("utf-8").replace("\r\n", "\n")
        ddl7 = DDL7.read_bytes().decode("utf-8").replace("\r\n", "\n")
        self.assertIn(f'"{hashlib.sha256(ddl7.encode("utf-8")).hexdigest()}"', SCHEMA_CPP.read_text(encoding="utf-8"),
                      "0007_history_indexes.sql changed: add a new migration instead of editing a released one")
        for word in ("DROP ", "DELETE ", "UPDATE ", "ALTER ", "VACUUM"):
            self.assertNotIn(word, ddl7.upper().replace("-- ", "#"), f"0007 must be additive ({word.strip()})")
        con = seeded()
        con.executescript("BEGIN;" + ddl5 + ddl6 + "COMMIT;")
        tables = [r[0] for r in con.execute("select name from sqlite_master where type = 'table' and name not like 'sqlite_%'")]
        before = {t: con.execute(f"select count(*) from {t}").fetchone()[0] for t in tables}
        con.executescript("BEGIN;" + ddl7 + "COMMIT;")
        self.assertEqual(con.execute("PRAGMA user_version").fetchone()[0], 7)
        self.assertEqual({t: con.execute(f"select count(*) from {t}").fetchone()[0] for t in tables}, before)
        plans = {
            "SELECT id FROM checkpoints WHERE branch_id = ? ORDER BY created_at DESC, rowid DESC LIMIT 1": "checkpoints_branch_created",
            "SELECT payload FROM events WHERE kind = ? ORDER BY seq DESC LIMIT 1": "events_kind",
            "SELECT id FROM proposals WHERE status = ? ORDER BY rowid LIMIT ?": "proposals_status",
            "SELECT id FROM decisions ORDER BY created_at DESC, rowid DESC LIMIT ?": "decisions_created",
        }
        for sql, index in plans.items():
            detail = " | ".join(r[3] for r in con.execute("EXPLAIN QUERY PLAN " + sql, ("x",) * sql.count("?")))
            self.assertIn(index, detail, sql)
            self.assertNotIn("TEMP B-TREE", detail, sql)
        self.assertEqual(con.execute("PRAGMA foreign_key_check").fetchall(), [])

    def test_migration_0008_prompt_history(self):
        # MG-450: one additive table; an existing schema-7 database upgrades in place with every row unchanged; erased
        # entries must have empty text; sources are restricted; references are enforced.
        ddl = [p.read_bytes().decode("utf-8").replace(chr(13) + chr(10), chr(10)) for p in (DDL5, DDL6, DDL7, DDL8)]
        ddl8 = ddl[3]
        self.assertIn(f'"{hashlib.sha256(ddl8.encode("utf-8")).hexdigest()}"', SCHEMA_CPP.read_text(encoding="utf-8"),
                      "0008_prompt_history.sql changed: add a new migration instead of editing a released one")
        for word in ("DROP ", "DELETE ", "UPDATE ", "ALTER ", "VACUUM"):
            self.assertNotIn(word, chr(10).join(x for x in ddl8.splitlines() if not x.startswith("--")).upper().replace("ON DELETE", ""), f"0008 must be additive ({word.strip()})")
        con = seeded()
        con.executescript("BEGIN;" + ddl[0] + ddl[1] + ddl[2] + "COMMIT;")
        tables = [r[0] for r in con.execute("select name from sqlite_master where type = 'table' and name not like 'sqlite_%'")]
        before = {t: con.execute(f"select count(*) from {t}").fetchone()[0] for t in tables}
        con.executescript("BEGIN;" + ddl8 + "COMMIT;")
        self.assertEqual(con.execute("PRAGMA user_version").fetchone()[0], 8)
        self.assertEqual({t: con.execute(f"select count(*) from {t}").fetchone()[0] for t in tables}, before)
        branch = con.execute("select id from branches limit 1").fetchone()[0]
        revision = con.execute("select id from revisions limit 1").fetchone()[0]
        ins = "INSERT INTO prompt_history (branch_id, revision_id, source, prompt_text, brief_json, created_at, erased_at) VALUES (?, ?, ?, ?, ?, ?, ?)"
        con.execute(ins, (branch, revision, "plan", "warm ballad", "{}", TS, None))
        con.execute(ins, (branch, revision, "quick_start", "", "", TS, TS))
        for bad in [(branch, revision, "agent", "x", "{}", TS, None),          # unknown source
                    (branch, revision, "plan", "x", "{}", TS, TS),             # erased but text kept
                    ("brn_missing", revision, "plan", "x", "{}", TS, None),   # missing branch
                    (branch, revision, "plan", "x" * 16385, "{}", TS, None)]:  # text over 16 KiB
            with self.assertRaises(sqlite3.DatabaseError):
                con.execute(ins, bad)
        self.assertEqual(con.execute("select count(*) from prompt_history").fetchone()[0], 2)
        self.assertEqual(con.execute("PRAGMA foreign_key_check").fetchall(), [])

    def test_migration_0010_revision_build_provenance(self):
        # MG-645 (R6-003): three bounded columns with default 'unknown' on revisions; an existing schema-9 database
        # upgrades in place, every existing revision keeps its row and reads 'unknown'; new values are 1..64 bytes.
        ddl = [p.read_bytes().decode("utf-8").replace(chr(13) + chr(10), chr(10)) for p in (DDL5, DDL6, DDL7, DDL8, DDL9, DDL10)]
        ddl10 = ddl[5]
        self.assertIn(f'"{hashlib.sha256(ddl10.encode("utf-8")).hexdigest()}"', SCHEMA_CPP.read_text(encoding="utf-8"),
                      "0010_revision_build_provenance.sql changed: add a new migration instead of editing a released one")
        body = chr(10).join(x for x in ddl10.splitlines() if not x.startswith("--")).upper()
        for word in ("DROP ", "DELETE ", "UPDATE ", "CREATE ", "VACUUM"):
            self.assertNotIn(word, body, f"0010 must be additive ({word.strip()})")
        con = seeded()
        con.executescript("BEGIN;" + "".join(ddl[:5]) + "COMMIT;")
        tables = [r[0] for r in con.execute("select name from sqlite_master where type = 'table' and name not like 'sqlite_%'")]
        before = {t: con.execute(f"select count(*) from {t}").fetchone()[0] for t in tables}
        rows_before = con.execute("select * from revisions order by sequence").fetchall()
        con.executescript("BEGIN;" + ddl10 + "COMMIT;")
        self.assertEqual(con.execute("PRAGMA user_version").fetchone()[0], 10)
        self.assertEqual({t: con.execute(f"select count(*) from {t}").fetchone()[0] for t in tables}, before)
        self.assertEqual([r[:-3] for r in con.execute("select * from revisions order by sequence").fetchall()], rows_before)
        self.assertEqual(con.execute("select count(*) from revisions where build_compiler = 'unknown' and build_fp_mode = 'unknown' "
                                     "and build_type = 'unknown'").fetchone()[0], len(rows_before))
        rid = con.execute("select id from revisions order by sequence limit 1").fetchone()[0]
        con.execute("update revisions set build_compiler = ?, build_fp_mode = ?, build_type = ? where id = ?",
                    ("MSVC 19.50.35717.0", "precise", "Release", rid))
        for col in ("build_compiler", "build_fp_mode", "build_type"):
            for bad in ("", "e" * 65, None):
                with self.assertRaises(sqlite3.DatabaseError):
                    con.execute(f"update revisions set {col} = ? where id = ?", (bad, rid))
        self.assertEqual(con.execute("select build_compiler, build_fp_mode, build_type from revisions where id = ?", (rid,)).fetchone(),
                         ("MSVC 19.50.35717.0", "precise", "Release"))
        self.assertEqual(con.execute("PRAGMA foreign_key_check").fetchall(), [])

    def test_migration_0009_revision_engine_version(self):
        # Research mismatch item 8 (C19-R1): one nullable bounded column on revisions; an existing schema-8 database
        # upgrades in place, every existing revision keeps its row and reads as unknown (NULL); new values are 1..64 bytes.
        ddl = [p.read_bytes().decode("utf-8").replace(chr(13) + chr(10), chr(10)) for p in (DDL5, DDL6, DDL7, DDL8, DDL9)]
        ddl9 = ddl[4]
        self.assertIn(f'"{hashlib.sha256(ddl9.encode("utf-8")).hexdigest()}"', SCHEMA_CPP.read_text(encoding="utf-8"),
                      "0009_revision_engine_version.sql changed: add a new migration instead of editing a released one")
        body = chr(10).join(x for x in ddl9.splitlines() if not x.startswith("--")).upper()
        for word in ("DROP ", "DELETE ", "UPDATE ", "CREATE ", "VACUUM"):
            self.assertNotIn(word, body, f"0009 must be additive ({word.strip()})")
        con = seeded()
        con.executescript("BEGIN;" + ddl[0] + ddl[1] + ddl[2] + ddl[3] + "COMMIT;")
        tables = [r[0] for r in con.execute("select name from sqlite_master where type = 'table' and name not like 'sqlite_%'")]
        before = {t: con.execute(f"select count(*) from {t}").fetchone()[0] for t in tables}
        rows_before = con.execute("select * from revisions order by sequence").fetchall()
        con.executescript("BEGIN;" + ddl9 + "COMMIT;")
        self.assertEqual(con.execute("PRAGMA user_version").fetchone()[0], 9)
        self.assertEqual({t: con.execute(f"select count(*) from {t}").fetchone()[0] for t in tables}, before)
        self.assertEqual([r[:-1] for r in con.execute("select * from revisions order by sequence").fetchall()], rows_before)
        self.assertEqual(con.execute("select count(*) from revisions where engine_version is not null").fetchone()[0], 0)
        rid = con.execute("select id from revisions order by sequence limit 1").fetchone()[0]
        con.execute("update revisions set engine_version = ? where id = ?", ("midigenesis 1.0.0", rid))
        for bad in ("", "e" * 65):
            with self.assertRaises(sqlite3.DatabaseError):
                con.execute("update revisions set engine_version = ? where id = ?", (bad, rid))
        self.assertEqual(con.execute("select engine_version from revisions where id = ?", (rid,)).fetchone()[0], "midigenesis 1.0.0")
        self.assertEqual(con.execute("PRAGMA foreign_key_check").fetchall(), [])

    def test_pinned_hash_matches(self):
        digest = hashlib.sha256(ddl_text().encode("utf-8")).hexdigest()
        self.assertEqual(digest, "6706ef98b7844d57cd31a75254febf5a2344b06051caeb210bef46cede570e89",
                         "0001_initial.sql changed: add a new migration instead of editing a released one")
        self.assertIn(f'"{digest}"', SCHEMA_CPP.read_text(encoding="utf-8"),
                      "0001_initial.sql changed: add a new migration instead of editing a released one")
        digest4 = hashlib.sha256(ddl4_text().encode("utf-8")).hexdigest()
        self.assertIn(f'"{digest4}"', SCHEMA_CPP.read_text(encoding="utf-8"),
                      "0004_provider_transcripts.sql changed: add a new migration instead of editing a released one")
        digest3 = hashlib.sha256(ddl3_text().encode("utf-8")).hexdigest()
        self.assertEqual(digest3, "6f45545a3a5176c0101f5c9083a0e4a8046c6b16442ab16ef5e3b20514184bc9")
        self.assertIn(f'"{digest3}"', SCHEMA_CPP.read_text(encoding="utf-8"),
                      "0003_provider_audit.sql changed: add a new migration instead of editing a released one")
        digest2 = hashlib.sha256(ddl2_text().encode("utf-8")).hexdigest()
        self.assertEqual(digest2, "5aa27547ec9131a28f991029f591281ea94aff7c0631701848e95282fcb34595")
        self.assertIn(f'"{digest2}"', SCHEMA_CPP.read_text(encoding="utf-8"),
                      "0002_provider_budget.sql changed: add a new migration instead of editing a released one")

    def test_v1_upgrades_to_v2(self):
        con = sqlite3.connect(":memory:", isolation_level=None)
        con.execute("PRAGMA foreign_keys=ON")
        con.executescript("BEGIN;" + ddl_text() + "COMMIT;")
        con.executescript("BEGIN;" + (FIX / "v1_seed.sql").read_text(encoding="utf-8") + "COMMIT;")
        self.assertEqual(con.execute("PRAGMA user_version").fetchone()[0], 1)
        con.executescript("BEGIN;" + ddl2_text() + "COMMIT;")
        self.assertEqual(con.execute("PRAGMA user_version").fetchone()[0], 2)
        self.assertEqual(con.execute("select count(*) from revisions").fetchone()[0], 2)  # v1 data kept
        self.assertEqual(con.execute("PRAGMA foreign_key_check").fetchall(), [])

    def test_v2_upgrades_to_v3(self):
        con = sqlite3.connect(":memory:", isolation_level=None)
        con.execute("PRAGMA foreign_keys=ON")
        con.executescript("BEGIN;" + ddl_text() + ddl2_text() + "COMMIT;")
        self.assertEqual(con.execute("PRAGMA user_version").fetchone()[0], 2)
        con.executescript("BEGIN;" + ddl3_text() + "COMMIT;")
        self.assertEqual(con.execute("PRAGMA user_version").fetchone()[0], 3)
        con.executescript("BEGIN;" + ddl4_text() + "COMMIT;")
        self.assertEqual(con.execute("PRAGMA user_version").fetchone()[0], 4)

    def test_transcript_constraints(self):
        con = fresh()
        h = "a" * 64
        con.execute("INSERT INTO provider_audit (session_label, role, provider_profile, provider_name, provider_kind, mock, model, "
                    "request_id, schema_hash, request_hash, response_hash, tools, stop_reason, outcome, failure_kind, failure_code, "
                    "http_status, usage_known, created_at) VALUES ('s', 'r', 'p', 'm', 'offline', 1, 'm', '', ?, ?, ?, '[]', '', "
                    "'completed', '', '', 0, 0, ?)", (h, h, h, TS))
        later = "2026-12-30T00:00:00.000Z"
        ins = "INSERT INTO provider_transcripts (audit_seq, scheme, ciphertext, ciphertext_sha256, plaintext_bytes, created_at, expires_at) VALUES (?, ?, ?, ?, ?, ?, ?)"
        con.execute(ins, (1, "dpapi-user-v1", b"\x01\x02", h, 10, TS, later))
        bad = {
            "second transcript for one audit row": (1, "dpapi-user-v1", b"\x01", h, 1, TS, later),
            "orphan audit row": (9, "dpapi-user-v1", b"\x01", h, 1, TS, later),
            "unknown scheme": (1, "plain", b"\x01", h, 1, TS, later),
            "empty ciphertext": (1, "dpapi-user-v1", b"", h, 1, TS, later),
            "expiry not after creation": (1, "dpapi-user-v1", b"\x01", h, 1, TS, TS),
            "plaintext too large": (1, "dpapi-user-v1", b"\x01", h, 1048577, TS, later),
        }
        for name, row in bad.items():
            with self.subTest(case=name):
                with self.assertRaises(sqlite3.DatabaseError):
                    con.execute(ins, row)
        for days in (0, 366):
            with self.assertRaises(sqlite3.DatabaseError):
                con.execute("INSERT INTO transcript_settings VALUES (1, 1, ?, ?)", (days, TS))
        con.execute("INSERT INTO transcript_settings VALUES (1, 0, 30, ?)", (TS,))
        with self.assertRaises(sqlite3.DatabaseError):  # singleton
            con.execute("INSERT INTO transcript_settings VALUES (2, 0, 30, ?)", (TS,))
        with self.assertRaises(sqlite3.DatabaseError):  # RESTRICT: an audit row with a transcript cannot be deleted
            con.execute("DELETE FROM provider_audit WHERE seq = 1")

    def test_provider_audit_constraints(self):
        con = seeded()
        blob = con.execute("SELECT hash FROM blobs LIMIT 1").fetchone()[0]
        rev = con.execute("SELECT id FROM revisions LIMIT 1").fetchone()[0]
        h = "a" * 64
        cols = ("session_label, role, provider_profile, provider_name, provider_kind, mock, model, request_id, schema_hash, "
                "request_hash, response_hash, tools, stop_reason, outcome, failure_kind, failure_code, http_status, usage_known, "
                "input_tokens, output_tokens, result_hash, revision_id, created_at, linked_at")

        def row(**kw):
            base = dict(session_label="s", role="r", provider_profile="p", provider_name="mock", provider_kind="offline", mock=1,
                        model="m", request_id="", schema_hash=h, request_hash=h, response_hash=h, tools="[]", stop_reason="",
                        outcome="completed", failure_kind="", failure_code="", http_status=0, usage_known=0, input_tokens=None,
                        output_tokens=None, result_hash=None, revision_id=None, created_at=TS, linked_at=None)
            base.update(kw)
            return base

        def insert(r):
            con.execute(f"INSERT INTO provider_audit ({cols}) VALUES ({', '.join('?' * 24)})", tuple(r[c.strip()] for c in cols.split(",")))

        insert(row())
        insert(row(result_hash=blob, revision_id=rev, linked_at=TS))
        insert(row(outcome="refused", response_hash=None, failure_code="budget.persistent_refused"))
        bad = {
            "completed without response": row(response_hash=None),
            "failed with response": row(outcome="failed"),
            "bad outcome": row(outcome="sent"),
            "link without time": row(result_hash=blob),
            "revision without result": row(revision_id=rev),
            "orphan result": row(result_hash="b" * 64, linked_at=TS),
            "uppercase hash": row(request_hash="A" * 64),
            "usage without flag": row(input_tokens=3),
            "status out of range": row(http_status=1000),
        }
        for name, r in bad.items():
            with self.subTest(case=name):
                with self.assertRaises(sqlite3.DatabaseError):
                    insert(r)
        with self.assertRaises(sqlite3.DatabaseError):  # RESTRICT: a linked result blob cannot be deleted
            con.execute("DELETE FROM blobs WHERE hash = ?", (blob,))

    def test_provider_budget_constraints(self):
        def run(con, *rows):
            con.execute("BEGIN")
            try:
                for sql, args in rows:
                    con.execute(sql, args)
                con.execute("COMMIT")
            except sqlite3.DatabaseError:
                con.execute("ROLLBACK")
                raise

        con = fresh()
        run(con, budget_row(1), budget_row(2, "role", BDG.format(1), "s", "arranger", 3), attempt_row(1),
            attempt_row(2, state="completed", dispatched=1, usage_known=1, inp=5, role_budget=BDG.format(2)))
        self.assertEqual(con.execute("PRAGMA foreign_key_check").fetchall(), [])
        bad = {
            "duplicate session label": [budget_row(3)],
            "duplicate role budget": [budget_row(3, "role", BDG.format(1), "s", "arranger")],
            "role without parent": [budget_row(3, "role", None, "s", "x")],
            "session with role": [budget_row(3, "session", None, "t", "x")],
            "negative limit": [budget_row(3, label="u", limit=-1)],
            "orphan attempt": [attempt_row(3, session=9)],
            "bad state": [attempt_row(3, state="sent")],
            "dispatched flag": [attempt_row(3, state="dispatched", dispatched=0)],
            "usage without flag": [attempt_row(3, usage_known=0, inp=7)],
            "bad prefix": [("INSERT INTO provider_budgets VALUES (?, 'session', NULL, 'v', NULL, 0, 0, 0, 0, 'USD', ?)",
                            ("brn_0190163d-8694-739b-aea5-966c26f8ad91", TS))],
        }
        for name, rows in bad.items():
            with self.subTest(case=name):
                with self.assertRaises(sqlite3.DatabaseError):
                    run(con, *rows)
        with self.assertRaises(sqlite3.DatabaseError):  # RESTRICT: a budget with attempts cannot be deleted
            con.execute("DELETE FROM provider_budgets WHERE id = ?", (BDG.format(1),))


if __name__ == "__main__":
    r = unittest.main(exit=False, verbosity=1).result
    ok = r.wasSuccessful()
    print("workspace_schema_oracle: OK" if ok else "workspace_schema_oracle: FAIL")
    sys.exit(0 if ok else 1)
