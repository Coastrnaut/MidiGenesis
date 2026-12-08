old: tests/scripts/test_baseline_tool.py assertions: 7 new: tests/scripts/test_baseline_tool.cmake
guard: old=if(Python3_FOUND) new=none (cmake -P needs no interpreter guard; recorded guard change, T2)

Counting rule (research R6): one site per assert call, one for the class skip and one per test for the set-up copy in
setUp (line 24 runs once for each of the two tests: `24.1` for test_unchanged_copy_passes, `24.2` for
test_changed_song_hash_and_metric_detected; a failed copy is an error of that test in unittest). Subject: the
baseline_tool `check` program (MG_BASELINE_TOOL, MG_BASELINE_TOOL_PROGRAM) on a copied baseline and fixture set.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 18 | skipUnless(TOOL, "MG_BASELINE_TOOL not set") | skip | BLT-001 | equivalent |
| 24.1 | shutil.copy of the baseline and fixtures (test_unchanged_copy_passes set-up) | setup | BLT-002 | equivalent |
| 35 | assertEqual(r.returncode, 0) on the unchanged copy | unchanged | BLT-003 | exact |
| 24.2 | shutil.copy of the baseline and fixtures (test_changed_song_hash_and_metric_detected set-up) | setup | BLT-004 | equivalent |
| 44 | assertEqual(r.returncode, 1) on the changed copy | changed | BLT-005 | exact |
| 45 | assertIn("DIFF songs[3].midi_sha256", r.stdout) | changed | BLT-006 | exact |
| 46 | assertIn(f"DIFF songs[5].metrics.{mid}", r.stdout) | changed | BLT-007 | exact |

Equivalent rows: the skip prints `skipped: MG_BASELINE_TOOL not set` and exits 0 (unittest printed `OK (skipped=2)`,
exit 0; case base-3 and skip-inv-1); a missing source document fails the run with a named FAIL line instead of a
unittest error (case setup-inv-1). The changed copy is written with string(JSON SET) instead of json.dumps(indent=1):
the tool parses JSON, so the layout of the written file is not part of the assertion (base cases show the same verdict).
