"""MG-319: execute the workspace schema DDL in an independent SQLite engine (Python's sqlite3, test-time oracle only).

Applies src/workspace/schema/0001_initial.sql to an in-memory database with foreign keys enforced, loads the valid seed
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
FIX = ROOT / "tests" / "fixtures" / "workspace" / "schema"
SCHEMA_CPP = ROOT / "src" / "workspace" / "schema.cpp"
REQUIRED = ["schema_migrations", "workspace", "blobs", "revisions", "revision_parents", "branches", "sessions", "tasks",
            "task_dependencies", "attempts", "candidates", "proposals", "decisions", "events", "checkpoints", "audit",
            "view_preferences"]


def ddl_text():
    return DDL.read_bytes().decode("utf-8").replace("\r\n", "\n")


def fresh():
    con = sqlite3.connect(":memory:", isolation_level=None)
    con.execute("PRAGMA foreign_keys=ON")
    con.executescript("BEGIN;" + ddl_text() + "COMMIT;")
    return con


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
        self.assertEqual(con.execute("PRAGMA user_version").fetchone()[0], 1)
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

    def test_pinned_hash_matches(self):
        digest = hashlib.sha256(ddl_text().encode("utf-8")).hexdigest()
        self.assertIn(f'"{digest}"', SCHEMA_CPP.read_text(encoding="utf-8"),
                      "0001_initial.sql changed: add a new migration instead of editing a released one")


if __name__ == "__main__":
    r = unittest.main(exit=False, verbosity=1).result
    ok = r.wasSuccessful()
    print("workspace_schema_oracle: OK" if ok else "workspace_schema_oracle: FAIL")
    sys.exit(0 if ok else 1)
