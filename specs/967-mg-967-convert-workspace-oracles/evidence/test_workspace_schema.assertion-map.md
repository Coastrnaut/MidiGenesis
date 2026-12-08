old: tests/scripts/test_workspace_schema.py assertions: 93 new: tests/scripts/test_workspace_schema.cpp
guard: old=if(Python3_FOUND) new=if(MIDIGENESIS_BUILD_QT) and if(TARGET Qt6::Sql) (D1: moved to tests/qt/CMakeLists.txt; the core build lacks Qt and does not register the test; recorded guard change, T2)

Counting rule (research R6): one site per `self.assert*` call. New id SCH-<n> names old line <n>. Subject: the
workspace schema DDL src/workspace/schema/0001..0010*.sql (executed), the seed and negative fixtures under
tests/fixtures/workspace/schema, and the pinned hash constants of src/workspace/schema.cpp (read as text).
Engine (D1): Qt's SQLite engine through QSqlDatabase (QSQLITE, in-memory) instead of Python's sqlite3; statements are
split by a test-only splitter (self-check SCH-SPLIT on a planted script with a quoted and a commented semicolon) where
the old test used executescript. Set-up statements that raised in the old test (an error of that test) are checks
SCH-SETUP; a failed read-back query is SCH-QUERY; neither is an old assertion site.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 92 | `self.assertGreaterEqual(tuple(int(x) for x in sqlite3.sqlite_version.split(".")), (3, 37, 0))` | tables | SCH-092 | exact |
| 97 | `self.assertTrue(set(REQUIRED) <= names, set(REQUIRED) - names)` | tables | SCH-097 | exact |
| 98 | `self.assertEqual(con.execute("PRAGMA user_version").fetchone()[0], 4)` | tables | SCH-098 | exact |
| 99 | `self.assertEqual(con.execute("PRAGMA application_id").fetchone()[0], 1296520011)` | tables | SCH-099 | exact |
| 101 | `self.assertIn("STRICT", sql.upper())` | tables | SCH-101 | exact |
| 115 | `self.assertTrue(col in idx_first or (pk and pk[0] == col), f"{t}.{col} has no index")` | fkindex | SCH-115 | exact |
| 116 | `self.assertEqual(fk[6], "RESTRICT", f"{t}.{col} must be ON DELETE RESTRICT")` | fkindex | SCH-116 | exact |
| 120 | `self.assertEqual(con.execute("PRAGMA foreign_key_check").fetchall(), [])` | seed | SCH-120 | exact |
| 121 | `self.assertEqual(con.execute("PRAGMA integrity_check").fetchone()[0], "ok")` | seed | SCH-121 | exact |
| 122 | `self.assertEqual(con.execute("select count(*) from revisions").fetchone()[0], 2)` | seed | SCH-122 | exact |
| 126 | `self.assertGreaterEqual(len(cases), 12)` | negative | SCH-126 | exact |
| 130 | `with self.assertRaises(sqlite3.DatabaseError) as cm:` | negative | SCH-130 | exact |
| 132 | `self.assertIn(expect.lower(), str(cm.exception).lower(), name)` | negative | SCH-132 | exact |
| 137 | `self.assertEqual(con.execute("PRAGMA user_version").fetchone()[0], 0)` | fixtures | SCH-137 | exact |
| 139 | `self.assertEqual(con.execute("PRAGMA user_version").fetchone()[0], 1)` | fixtures | SCH-139 | exact |
| 141 | `with self.assertRaises(sqlite3.DatabaseError):` | fixtures | SCH-141 | exact |
| 144 | `self.assertEqual(con.execute("PRAGMA user_version").fetchone()[0], 1)` | fixtures | SCH-144 | exact |
| 148 | `with self.assertRaises(sqlite3.DatabaseError):` | fixtures | SCH-148 | exact |
| 152 | `self.assertEqual(con2.execute("select count(*) from sqlite_master").fetchone()[0], 0)` | fixtures | SCH-152 | exact |
| 153 | `self.assertEqual(con2.execute("PRAGMA user_version").fetchone()[0], 0)` | fixtures | SCH-153 | exact |
| 157 | `self.assertIn(f'"{hashlib.sha256(ddl5.encode("utf-8")).hexdigest()}"', SCHEMA_CPP.read_text(encoding="utf-8"),` | m0005 | SCH-157 | exact |
| 159 | `self.assertNotIn("PRAGMA foreign_keys", ddl5)` | m0005 | SCH-159 | exact |
| 160 | `self.assertNotIn("application_id", ddl5)` | m0005 | SCH-160 | exact |
| 163 | `self.assertEqual(con.execute("PRAGMA user_version").fetchone()[0], 5)` | m0005 | SCH-163 | exact |
| 165 | `self.assertIn("STRICT", sql.upper())` | m0005 | SCH-165 | exact |
| 167 | `self.assertIn("request_journal_retry", idx)` | m0005 | SCH-167 | exact |
| 169 | `self.assertEqual((fk[2], fk[6]), ("attempts", "RESTRICT"))` | m0005 | SCH-169 | exact |
| 178 | `self.assertEqual(con.execute("select response_state from request_journal").fetchone()[0], "none")` | m0005 | SCH-178 | exact |
| 189 | `with self.assertRaises(sqlite3.DatabaseError):` | m0005 | SCH-189 | exact |
| 191 | `self.assertEqual(con.execute("PRAGMA foreign_key_check").fetchall(), [])` | m0005 | SCH-191 | exact |
| 196 | `self.assertIn(f'"{hashlib.sha256(ddl6.encode("utf-8")).hexdigest()}"', SCHEMA_CPP.read_text(encoding="utf-8"),` | m0006 | SCH-196 | exact |
| 198 | `self.assertNotIn("PRAGMA foreign_keys", ddl6)` | m0006 | SCH-198 | exact |
| 201 | `self.assertEqual(con.execute("PRAGMA user_version").fetchone()[0], 6)` | m0006 | SCH-201 | exact |
| 203 | `self.assertIn(("provider_attempt_id", "provider_attempts", "RESTRICT"), fks)` | m0006 | SCH-203 | exact |
| 205 | `self.assertEqual(idx.get("request_journal_provider_attempt"), 1)` | m0006 | SCH-205 | exact |
| 213 | `self.assertIsNone(con.execute("select provider_attempt_id from request_journal").fetchone()[0])` | m0006 | SCH-213 | exact |
| 214 | `with self.assertRaises(sqlite3.DatabaseError):` | m0006 | SCH-214 | exact |
| 216 | `self.assertEqual(con.execute("PRAGMA foreign_key_check").fetchall(), [])` | m0006 | SCH-216 | exact |
| 224 | `self.assertIn(f'"{hashlib.sha256(ddl7.encode("utf-8")).hexdigest()}"', SCHEMA_CPP.read_text(encoding="utf-8"),` | m0007 | SCH-224 | exact |
| 227 | `self.assertNotIn(word, ddl7.upper().replace("-- ", "#"), f"0007 must be additive ({word.strip()})")` | m0007 | SCH-227 | exact |
| 233 | `self.assertEqual(con.execute("PRAGMA user_version").fetchone()[0], 7)` | m0007 | SCH-233 | exact |
| 234 | `self.assertEqual({t: con.execute(f"select count(*) from {t}").fetchone()[0] for t in tables}, before)` | m0007 | SCH-234 | exact |
| 243 | `self.assertIn(index, detail, sql)` | m0007 | SCH-243 | exact |
| 244 | `self.assertNotIn("TEMP B-TREE", detail, sql)` | m0007 | SCH-244 | exact |
| 245 | `self.assertEqual(con.execute("PRAGMA foreign_key_check").fetchall(), [])` | m0007 | SCH-245 | exact |
| 252 | `self.assertIn(f'"{hashlib.sha256(ddl8.encode("utf-8")).hexdigest()}"', SCHEMA_CPP.read_text(encoding="utf-8"),` | m0008 | SCH-252 | exact |
| 255 | `self.assertNotIn(word, chr(10).join(x for x in ddl8.splitlines() if not x.startswith("--")).upper().replace...` | m0008 | SCH-255 | exact |
| 261 | `self.assertEqual(con.execute("PRAGMA user_version").fetchone()[0], 8)` | m0008 | SCH-261 | exact |
| 262 | `self.assertEqual({t: con.execute(f"select count(*) from {t}").fetchone()[0] for t in tables}, before)` | m0008 | SCH-262 | exact |
| 272 | `with self.assertRaises(sqlite3.DatabaseError):` | m0008 | SCH-272 | exact |
| 274 | `self.assertEqual(con.execute("select count(*) from prompt_history").fetchone()[0], 2)` | m0008 | SCH-274 | exact |
| 275 | `self.assertEqual(con.execute("PRAGMA foreign_key_check").fetchall(), [])` | m0008 | SCH-275 | exact |
| 282 | `self.assertIn(f'"{hashlib.sha256(ddl10.encode("utf-8")).hexdigest()}"', SCHEMA_CPP.read_text(encoding="utf-...` | m0010 | SCH-282 | exact |
| 286 | `self.assertNotIn(word, body, f"0010 must be additive ({word.strip()})")` | m0010 | SCH-286 | exact |
| 293 | `self.assertEqual(con.execute("PRAGMA user_version").fetchone()[0], 10)` | m0010 | SCH-293 | exact |
| 294 | `self.assertEqual({t: con.execute(f"select count(*) from {t}").fetchone()[0] for t in tables}, before)` | m0010 | SCH-294 | exact |
| 295 | `self.assertEqual([r[:-3] for r in con.execute("select * from revisions order by sequence").fetchall()], row...` | m0010 | SCH-295 | exact |
| 296 | `self.assertEqual(con.execute("select count(*) from revisions where build_compiler = 'unknown' and build_fp_...` | m0010 | SCH-296 | exact |
| 303 | `with self.assertRaises(sqlite3.DatabaseError):` | m0010 | SCH-303 | exact |
| 305 | `self.assertEqual(con.execute("select build_compiler, build_fp_mode, build_type from revisions where id = ?"...` | m0010 | SCH-305 | exact |
| 307 | `self.assertEqual(con.execute("PRAGMA foreign_key_check").fetchall(), [])` | m0010 | SCH-307 | exact |
| 314 | `self.assertIn(f'"{hashlib.sha256(ddl9.encode("utf-8")).hexdigest()}"', SCHEMA_CPP.read_text(encoding="utf-8"),` | m0009 | SCH-314 | exact |
| 318 | `self.assertNotIn(word, body, f"0009 must be additive ({word.strip()})")` | m0009 | SCH-318 | exact |
| 325 | `self.assertEqual(con.execute("PRAGMA user_version").fetchone()[0], 9)` | m0009 | SCH-325 | exact |
| 326 | `self.assertEqual({t: con.execute(f"select count(*) from {t}").fetchone()[0] for t in tables}, before)` | m0009 | SCH-326 | exact |
| 327 | `self.assertEqual([r[:-1] for r in con.execute("select * from revisions order by sequence").fetchall()], row...` | m0009 | SCH-327 | exact |
| 328 | `self.assertEqual(con.execute("select count(*) from revisions where engine_version is not null").fetchone()[...` | m0009 | SCH-328 | exact |
| 332 | `with self.assertRaises(sqlite3.DatabaseError):` | m0009 | SCH-332 | exact |
| 334 | `self.assertEqual(con.execute("select engine_version from revisions where id = ?", (rid,)).fetchone()[0], "m...` | m0009 | SCH-334 | exact |
| 335 | `self.assertEqual(con.execute("PRAGMA foreign_key_check").fetchall(), [])` | m0009 | SCH-335 | exact |
| 339 | `self.assertEqual(digest, "6706ef98b7844d57cd31a75254febf5a2344b06051caeb210bef46cede570e89",` | pinned | SCH-339 | exact |
| 341 | `self.assertIn(f'"{digest}"', SCHEMA_CPP.read_text(encoding="utf-8"),` | pinned | SCH-341 | exact |
| 344 | `self.assertIn(f'"{digest4}"', SCHEMA_CPP.read_text(encoding="utf-8"),` | pinned | SCH-344 | exact |
| 347 | `self.assertEqual(digest3, "6f45545a3a5176c0101f5c9083a0e4a8046c6b16442ab16ef5e3b20514184bc9")` | pinned | SCH-347 | exact |
| 348 | `self.assertIn(f'"{digest3}"', SCHEMA_CPP.read_text(encoding="utf-8"),` | pinned | SCH-348 | exact |
| 351 | `self.assertEqual(digest2, "5aa27547ec9131a28f991029f591281ea94aff7c0631701848e95282fcb34595")` | pinned | SCH-351 | exact |
| 352 | `self.assertIn(f'"{digest2}"', SCHEMA_CPP.read_text(encoding="utf-8"),` | pinned | SCH-352 | exact |
| 360 | `self.assertEqual(con.execute("PRAGMA user_version").fetchone()[0], 1)` | v1v2 | SCH-360 | exact |
| 362 | `self.assertEqual(con.execute("PRAGMA user_version").fetchone()[0], 2)` | v1v2 | SCH-362 | exact |
| 363 | `self.assertEqual(con.execute("select count(*) from revisions").fetchone()[0], 2)  # v1 data kept` | v1v2 | SCH-363 | exact |
| 364 | `self.assertEqual(con.execute("PRAGMA foreign_key_check").fetchall(), [])` | v1v2 | SCH-364 | exact |
| 370 | `self.assertEqual(con.execute("PRAGMA user_version").fetchone()[0], 2)` | v2v3 | SCH-370 | exact |
| 372 | `self.assertEqual(con.execute("PRAGMA user_version").fetchone()[0], 3)` | v2v3 | SCH-372 | exact |
| 374 | `self.assertEqual(con.execute("PRAGMA user_version").fetchone()[0], 4)` | v2v3 | SCH-374 | exact |
| 396 | `with self.assertRaises(sqlite3.DatabaseError):` | transcript | SCH-396 | exact |
| 399 | `with self.assertRaises(sqlite3.DatabaseError):` | transcript | SCH-399 | exact |
| 402 | `with self.assertRaises(sqlite3.DatabaseError):  # singleton` | transcript | SCH-402 | exact |
| 404 | `with self.assertRaises(sqlite3.DatabaseError):  # RESTRICT: an audit row with a transcript cannot be deleted` | transcript | SCH-404 | exact |
| 443 | `with self.assertRaises(sqlite3.DatabaseError):` | audit | SCH-443 | exact |
| 445 | `with self.assertRaises(sqlite3.DatabaseError):  # RESTRICT: a linked result blob cannot be deleted` | audit | SCH-445 | exact |
| 462 | `self.assertEqual(con.execute("PRAGMA foreign_key_check").fetchall(), [])` | budget | SCH-462 | exact |
| 478 | `with self.assertRaises(sqlite3.DatabaseError):` | budget | SCH-478 | exact |
| 480 | `with self.assertRaises(sqlite3.DatabaseError):  # RESTRICT: a budget with attempts cannot be deleted` | budget | SCH-480 | exact |

Groups: `tables` holds the engine version check (line 92) with the table checks: no planted input can lower the SQLite
version, so its inverted case is the tables case (a STRICT keyword removed). Subtests (loops) are one site each, as in
the old file; the new loop runs the same rows. Every row is exact: the same SQL, the same constants, the same
comparison, on another binding of the same SQLite library family.
