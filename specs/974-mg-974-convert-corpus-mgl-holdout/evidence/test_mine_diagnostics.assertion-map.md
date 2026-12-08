old: tests/r6/mgl/taxonomy/test_mine_diagnostics.py assertions: 38 new: tests/r6/mgl/taxonomy/mine_diagnostics_check.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND) (tests/governance/CMakeLists.txt, same block; registered with mg_r7_converted_test on the mg_core_tests runner; TIMEOUT 300 kept; still no pass pattern, judged by exit code)

Counting rule: one site per `self.assert*` call (38 sites); the exit-code check inside `doc()` (line 45) is counted
once although every test calls it; a call inside a loop (59, 91) is counted once. Subject: the old test ran
scripts/experiments/corpus.py `taxonomy` in process (`L.main`, `L.load` for the loader record count) on the planted
fixture root (fixture.py); the new program runs `midigenesis_studio_core studio corpus taxonomy` and `studio corpus
read` (MG-913) as subprocesses on the port taxonomy_fixture.cpp (`--json` became `--json-out`). Rows whose exit code,
stdout text or refusal form changed with the move to the studio CLI are `equivalent`. Every check runs; exit 0 only
when all pass.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 45 | taxonomy run exit 0 (now: `studio corpus taxonomy` envelope ok and exit 0) | records | TX-001 | equivalent |
| 52 | loader_records == the loader's record count (now: `count` of the `studio corpus read` reply instead of iterating L.load) | records | TX-002 | equivalent |
| 53 | total == loader + 2 (the P1 rows) | records | TX-003 | exact |
| 54 | sum(by_class) == total | records | TX-004 | exact |
| 55 | by_class == {with_diagnostics: 4, without_diagnostics: 7, unreadable: 1} | records | TX-005 | exact |
| 56 | unreadable == ["stage:MG-642:fixture:S2"] | records | TX-006 | exact |
| 57 | uncoded_error_strings == 1 | records | TX-007 | exact |
| 59 | by_source, by_grade, by_provider each sum to total (loop) | records | TX-008 | exact |
| 60 | "unbindable:status_failed" in by_grade | records | TX-009 | exact |
| 61 | by_grade["unbindable:status_failed"].with_diagnostics == 1 | records | TX-010 | exact |
| 66 | role_gate first == {claude: 1} | turns | TX-011 | exact |
| 67 | role_gate repair == {local: 1} | turns | TX-012 | exact |
| 68 | role_gate (removed, kept, no_next_turn) == (1, 0, 1) | turns | TX-013 | exact |
| 69 | role_gate (removal_rate, n_removal) == (1.0, 1) | turns | TX-014 | exact |
| 71 | unexpected_token (first, repair) == ({}, {local: 1}) | turns | TX-015 | exact |
| 72 | unexpected_token removal_rate is None | turns | TX-016 | exact |
| 73 | unexpected_token n_removal == 0 | turns | TX-017 | exact |
| 75 | duplicate_name (repair, occurrences, no_next_turn) == ({local: 3}, 3, 3) | turns | TX-018 | exact |
| 76 | gen.bad_range not a code (a bracketed tag is message text) | turns | TX-019 | exact |
| 77 | bench.real.invalid_plan not a code (a wrapper prefix) | turns | TX-020 | exact |
| 78 | lint.names.duplicate not a code (rulesRun names) | turns | TX-021 | exact |
| 83 | role_gate (stage, production, family) == (lint, track_item, lint.range) | registry | TX-022 | exact |
| 85 | unexpected_token family == mgl.parse | registry | TX-023 | exact |
| 87 | every code is in registry.json | registry | TX-024 | exact |
| 89 | unregistered codes == ["lint.zz.not_registered"] | registry | TX-025 | exact |
| 91 | no stage/production/severity/family on the unregistered code (loop) | registry | TX-026 | exact |
| 92 | unregistered removed == 1 | registry | TX-027 | exact |
| 93 | lint.zz not in families | registry | TX-028 | exact |
| 95 | the markdown lists `lint.zz.not_registered` after "## Unregistered codes" (now: the text after the first heading, not split()[1]) | registry | TX-029 | equivalent |
| 102 | second root run exit 0 (now: envelope ok and exit 0) | determinism | TX-030 | equivalent |
| 103 | t.json and t.md byte-identical across two roots (new also requires t.json non-empty) | determinism | TX-031 | equivalent |
| 104 | t.json equals the committed taxonomy.json (message now names the C++ `--write` mode) | determinism | TX-032 | equivalent |
| 107 | `--check` (code, stdout) == (0, "taxonomy: equal") (now: exit 0, outcome "equal", differing_files []) | determinism | TX-033 | equivalent |
| 110 | `--check` after a change exits 1 (now: outcome "differs") | determinism | TX-034 | equivalent |
| 111 | stdout holds "differs" (now: differing_files == ["t.md"]) | determinism | TX-035 | equivalent |
| 116 | missing listed source refused with exit 2 (now: envelope not ok, exit 5) | refusal | TX-036 | equivalent |
| 117 | stderr holds "refused" (now: error code starts with studio.validation.corpus) | refusal | TX-037 | equivalent |
| 118 | the out folder is not created (now: the folder is made first and must stay empty) | refusal | TX-038 | equivalent |
