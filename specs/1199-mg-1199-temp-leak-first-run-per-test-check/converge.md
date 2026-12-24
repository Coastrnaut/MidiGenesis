# Outside converge: MG-1199 (temp_leak judges first runs from per-test roots)
Date: 2026-12-24. Commit: fc642405e1 (gate 2, MG-1807 run 20261224T082002Z). Batch: batch-02 (outside reader, decision 446, dialogue A, A3; group-brief 5b).
Outcome: gaps (17)
The first-run check, stamp runner, per-test roots, reset marker and self-test are built, and the entry point is CTest. But
`governance.temp_leak` and `governance.temp_leak_selftest` carry the `full` label (tests/gate_scope.cmake:71-72), so neither
ran in gate 2; `governance.temp_leak_extended` is not registered in the gated build; the subject list (13 default, 5 extended)
no longer matches FR-007's 17, and SC-001 timing was never measured (T018 open).

Entry point for every row: this is a test-harness feature, so the product entry is CTest (`ctest --preset ...`) at the
configure step that registers the subjects and checks: tests/governance/CMakeLists.txt:594 (`governance.temp_leak`),
:599 (`governance.temp_leak_extended`), :605 (`governance.temp_leak_selftest`), :677-775 (subject preparation, deferred
through `cmake_language(DEFER ...)` at :773), and tests/cmake/MidiGenesisParamTests.cmake:70-105 (subject lists and
`mg_test_stamp_command`). Gate results are from gate2-results-02.tsv; a test absent from it did not run in the gate.

| Item | (a) Caller from a product entry point | (b) Gate test (labels, result) | (c) Promise texts, checked by | Gap |
|---|---|---|---|---|
| FR-001 | CTest -> MidiGenesisParamTests.cmake:84-104 `mg_test_stamp_command` wraps the subject in tests/cmake/mg_test_stamp_run.cmake (stamp :42, exit pass-through :68-72, pass judgement :74-94); CMakeLists.txt:716-737 sets TEMP/TMP/TMPDIR to `<build>/test-temp/lNN` | governance.temp_leak (full,governance,tier_fast,tier_gate): not in gate. Subjects themselves e.g. core.mcp_standalone (tier_gate) Passed, so the wrapper passes output and exit code through | stamp-runner header text (mg_test_stamp_run.cmake:2-15); no gate test checks the stamp contents | Root is `test-temp/lNN`, not `test-temp/<subject name>`; no gate test of the stamp |
| FR-002 | CTest -> governance.r8_test_temp_reset (fixture mg_test_temp) -> tests/governance/repo_structure/test_families.cmake:153 writes invocation.start; CMakeLists.txt:747 adds FIXTURES_REQUIRED mg_test_temp to each subject | governance.r8_test_temp_reset (full,governance,tier_fast,tier_gate): Passed. It runs the reset; no assertion that the subjects' roots are emptied | "test temp reset: invocation marker ..." (test_families.cmake:154); not checked by a gate test | The emptied-root claim is not asserted in a gate test |
| FR-003 | CTest -> CMakeLists.txt:711 DEPENDS on each subject -> temp_leak.cmake:75 reads invocation.start, :168-196 judges a complete current stamp without re-run | governance.temp_leak: not in gate (full) | "temp_leak: N tests; first-run X, re-run Y" (temp_leak.cmake:272); checked only by governance.temp_leak_selftest (temp_leak_selftest.cmake:84), not in gate | Check not in gate |
| FR-004 | temp_leak.cmake:263-267 re-runs subjects without a current stamp in the private folder | governance.temp_leak: not in gate | "temp_leak: re-run tests; entries ..." (temp_leak.cmake:263); selftest stale case (temp_leak_selftest.cmake:84-86), not in gate | Check not in gate |
| FR-005 | temp_leak.cmake:271 writes `<WORK>/leftovers.txt` (WORK = `<build>/temp_leak`), :278 fails naming the count | governance.temp_leak_selftest (full,...): not in gate; assertion temp_leak_selftest.cmake:59 | "temp_leak: FAILED (N leftovers, listed in ...)" (temp_leak.cmake:278); checked by the selftest :59, not in gate | Self-test not in gate |
| FR-006 | temp_leak.cmake:196 "[FAIL] <name>: cannot judge ...", :275 FATAL_ERROR | governance.temp_leak_selftest: not in gate; no selftest case found for a failed subject | "cannot judge (ran in this invocation and failed: exit N)" (temp_leak.cmake:196); not checked | No test of "cannot judge"; not in gate |
| FR-007 | MidiGenesisParamTests.cmake:70-73: 13 default subjects (6 of the 17 named are gone from the build, two repo_check shards added) | none in gate | none | List differs from FR-007's 17 with no amendment for the default list (amendment 001 covers only the extended list) |
| FR-008 | CMakeLists.txt:599-602 registers governance.temp_leak_extended over MG_TEMP_LEAK_EXTENDED_SUBJECTS (5, per amendment 001); tests/tiers.cmake:231 tier entry | governance.temp_leak_extended: not registered in ctest-fc64-names.tsv, not in gate (opt-in extended tier by design) | OD-R8-15 row in evidence/od-r8-15-rows.md; DISPOSITION is AUDIT-02380 CONDITIONAL, not MG-1199 | Not in gate; DISPOSITION differs from FR-008 text |
| FR-009 | CMakeLists.txt:605-610 -> temp_leak_selftest.cmake cases 1-3 (:56-86), PASS "temp_leak_selftest: OK" (:114) | governance.temp_leak_selftest (full,governance,tier_fast,tier_gate): not in gate | "temp_leak_selftest: OK (leaked file and leaked child process fail ...)" (:114); the test's own pass expression | Not in gate |
| FR-010 | evidence/old-new-verdicts.txt (recorded once, at implement time) | none in gate | none | Evidence only, no gate test |
| FR-011 | CMakeLists.txt:705-706 RESOURCE_LOCK temp_leak_<subject> on subject and check | none asserts it | none | No gate test |
| FR-012 | temp_leak.cmake:39-41 MG_KEEP_TEMP skip; CMakeLists.txt:745 MG_LEDGER_GIT_CACHE=0; temp_leak.cmake:259 cache exception | governance.temp_leak: not in gate | "temp_leak: skipped (MG_KEEP_TEMP=1 ...)" (temp_leak.cmake:40); not checked | Not in gate |
| FR-013 | Subjects keep their registered commands (stamp runner prefix only, MidiGenesisParamTests.cmake:103-104); timeouts 1800/7200 on the checks only | subjects Passed in gate (e.g. cli.r6_journeys, mcp.end_to_end) | none | None |
| SC-001 | needs governance.temp_leak timing from gate manifests (task T018) | governance.temp_leak did not run in gate 2, so no time to read | none | Not measured; check not in the gate |
| SC-002 | temp_leak_selftest.cmake cases 1-3 | governance.temp_leak_selftest: not in gate | as FR-009 | Not in gate |
| SC-003 | `ctest -R "^governance\.temp_leak$"` path: temp_leak.cmake re-run path (:263) | governance.temp_leak: not in gate; evidence/filtered-runs.txt only | none | Not in gate; count is now 13, not 17 |
| SC-004 | MidiGenesisParamTests.cmake:70-76 (13 + 5) | none | none | Counts differ (13/5, not 17/1; extended count amended by 001, default count not) |
| SC-005 | evidence/old-new-verdicts.txt | none in gate | none | Evidence only |
| SC-006 | governance.r8_extended_tier and build.tier* | governance.r8_extended_tier (governance,tier_fast,tier_gate) Passed; build.tiers_labels, build.tiers_t1_t6, build.tiers_t7_t13, build.tiers_real, build.tier_gate (tier_fast,tier_gate) Passed | none | None for the tier checks; the test-list delta claim is not checked by a gate test |

## Gaps
- FR-001: per-test root is `test-temp/lNN`, not `test-temp/<subject name>`; no gate test of the stamp file.
- FR-002: no gate assertion that the subjects' roots are emptied.
- FR-003, FR-004, FR-012: governance.temp_leak is labelled `full` and did not run in gate 2.
- FR-005, FR-009, SC-002: governance.temp_leak_selftest is labelled `full` and did not run in gate 2.
- FR-006: no test covers the "cannot judge" path.
- FR-007, SC-004: default list is 13 subjects, not 17, with no amendment.
- FR-008: governance.temp_leak_extended is not in the gated build; DISPOSITION is AUDIT-02380, not MG-1199.
- FR-010, SC-005: old/new agreement is evidence only, not a gate test.
- FR-011: RESOURCE_LOCKs not asserted by any test.
- SC-001: timing never read from a gate (check not in the gate; T018 open).
- SC-003: alone-run claim only in evidence; count now 13.
