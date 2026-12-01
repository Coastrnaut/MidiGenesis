"""MG-319: execute the workspace schema DDL in an independent SQLite engine (Python's sqlite3, test-time oracle only).

Applies src/workspace/schema/0001_initial.sql and 0002_provider_budget.sql (MG-485) to an in-memory database with foreign keys enforced, loads the valid seed
fixture, then proves the negative fixtures fail (orphan references, bounds, enums, typed-id prefixes, STRICT types,
RESTRICT deletes) and that the migration fixtures behave (empty -> v1, re-apply refused, pinned hash).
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
DDL2 = ROOT / "src" / "workspace" / "schema" / "0002_provider_budget.sql"
FIX = ROOT / "tests" / "fixtures" / "workspace" / "schema"
SCHEMA_CPP = ROOT / "src" / "workspace" / "schema.cpp"
REQUIRED = ["schema_migrations", "workspace", "blobs", "revisions", "revision_parents", "branches", "sessions", "tasks",
            "task_dependencies", "attempts", "candidates", "proposals", "decisions", "events", "checkpoints", "audit",
            "view_preferences", "provider_budgets", "provider_attempts"]


def ddl_text():
    return DDL.read_bytes().decode("utf-8").replace("\r\n", "\n")


def ddl2_text():
    return DDL2.read_bytes().decode("utf-8").replace("\r\n", "\n")


def fresh():
    con = sqlite3.connect(":memory:", isolation_level=None)
    con.execute("PRAGMA foreign_keys=ON")
    con.executescript("BEGIN;" + ddl_text() + ddl2_text() + "COMMIT;")
    return con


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
        self.assertEqual(con.execute("PRAGMA user_version").fetchone()[0], 2)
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

    def test_pinned_hash_matches(self):
        digest = hashlib.sha256(ddl_text().encode("utf-8")).hexdigest()
        self.assertEqual(digest, "6706ef98b7844d57cd31a75254febf5a2344b06051caeb210bef46cede570e89",
                         "0001_initial.sql changed: add a new migration instead of editing a released one")
        self.assertIn(f'"{digest}"', SCHEMA_CPP.read_text(encoding="utf-8"),
                      "0001_initial.sql changed: add a new migration instead of editing a released one")
        digest2 = hashlib.sha256(ddl2_text().encode("utf-8")).hexdigest()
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
