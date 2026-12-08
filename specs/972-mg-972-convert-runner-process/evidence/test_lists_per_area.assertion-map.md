old: tests/r6/process/test_test_lists_per_area.py assertions: 11 new: tests/r6/process/test_lists_per_area.cmake
guard: old=if(Python3_FOUND) new=if(Python3_FOUND)

Subject: the tests/ layout and the CTest list. Every self.assert* call is one assertion; the two skipTest calls are
skip conditions kept as the `snapshot case skipped: <reason>` line with exit 0 (no SKIP_REGULAR_EXPRESSION before or
after). Lines 67-69 share TL-003, one check per planted problem in a loop. `ctest -N` plain listing replaces
`--show-only=json-v1` (same names).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 49 | `self.assertEqual(problems(TESTS), [])` | lists | TL-001 | exact |
| 52 | `self.assertGreaterEqual(len(list(TESTS.glob("*/CMakeLists.txt"))), 5)` | lists | TL-002 | exact |
| 67 | `self.assertIn("add_test in top-level CMakeLists.txt line 4", got)` | lists | TL-003 | exact |
| 68 | `self.assertIn("included list missing: tests/gone/CMakeLists.txt", got)` | lists | TL-003 | exact |
| 69 | `self.assertIn("per-area list not included: tests/orphan/CMakeLists.txt", got)` | lists | TL-003 | exact |
| 70 | `self.assertEqual(len(got), 3)` | lists | TL-004 | exact |
| 77 | `self.assertTrue(SNAPSHOT.is_file(), "snapshot of the pre-split test names is missing")` | lists | TL-005 | exact |
| 81 | `self.assertGreater(len(names), 1000)` | lists | TL-006 | exact |
| 82 | `self.assertEqual(len(names), len(set(names)))` | lists | TL-007 | exact |
| 89 | `self.assertEqual(r.returncode, 0, r.stderr)` | lists | TL-008 | exact |
| 94 | `self.assertEqual(missing, [], f"{len(missing)} test(s) of the snapshot are no longer registered")` | lists | TL-009 | exact |
