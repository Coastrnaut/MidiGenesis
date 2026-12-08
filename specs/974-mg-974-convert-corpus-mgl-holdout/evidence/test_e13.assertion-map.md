old: tests/r6/e13/test_e13.py assertions: 20 new: tests/r6/e13/e13_check.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND) (tests/r6/experiments.cmake, included inside the Python3_FOUND block of tests/governance/CMakeLists.txt; registered with mg_r7_converted_test on the mg_core_tests runner; TIMEOUT 300 and PASS_REGULAR_EXPRESSION "r6_e13: OK" kept; the M7 oracle properties of tests/evidence/entries/m7 stay attached to the name)

Counting rule: one site per `c.expect(` call (20 sites); the per-class check inside the loop over F.EXPECTED (line 30)
is counted once. Subject: the registered E13 run by the repository runner `python -I scripts/experiments/run_experiment.py
E13 --root ROOT [--dev-bin DIR]` (frozen with freeze.py) on a planted root holding the real E13 entry and a synthetic
recorded corpus (e13_corpus_fixture.cpp, the port of e13_fixture.py), as before; since MG-947 the entry is migrated
(the step list scripts/experiments/e13/analysis.py plus `mg_evidence entry analyze --entry E13`). Two rows changed
meaning with that migration and are `equivalent`: the call list now also holds the loader's `studio corpus census` and
`studio corpus read` calls, and a run without binaries ends `not_run` naming mg_evidence (the old Python analysis
needed no binary). Like `EP.Checks`, every check runs; "r6_e13: OK" only when all pass.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 23 | "AC1 support": exit 0 and outcome "support" (new also requires the planted root to freeze, naming the freeze message) | primary | E13-001 | equivalent |
| 30 | "AC1 {key}: {got} != planted": calls, with_result, cap_stops, refusals, malformed, usage_incomplete per class (loop) | primary | E13-002 | exact |
| 31 | "AC1 no extra or missing class" | primary | E13-003 | exact |
| 33 | "AC1 pooled primary": cap_stops, n_calls_with_result and estimate within 1e-6 | primary | E13-004 | exact |
| 35 | "FR-005 no interval and no p": mde starts with not_applicable, no interval, no p_raw | primary | E13-005 | exact |
| 37 | "AC1 stop-reason table" for (claude, call:-) | primary | E13-006 | exact |
| 39 | "recorded figures labelled with model and date": every label starts with "recorded " | primary | E13-007 | exact |
| 42 | "RT-C12-1 from the loader census": claude verdict "upheld" | secondary | E13-008 | exact |
| 44 | "FR-003 cost table from recorded metadata": local call:sub wall_ms_total 6006, claude call:- usd_recorded 0.08 | secondary | E13-009 | exact |
| 46 | "AC4 classes under 5 calls listed in too_few": stage:qwen with 1 call | secondary | E13-010 | exact |
| 49 | "AC2 audit export completeness": ran, 6 calls, provider 1.0, millis round(5/6, 6) | secondary | E13-011 | exact |
| 51 | "FR-007 the audit arm writes no file": no audit-calls.jsonl | secondary | E13-012 | exact |
| 52 | "paper comparison stated as not made" | secondary | E13-013 | exact |
| 54 | "studio CLI is the only product call": one call, args audit export (now: exactly the calls corpus census, corpus read, audit export, since the migrated E13 reads the loader through the studio CLI) | secondary | E13-014 | equivalent |
| 56 | "FR-008 no request id, transcript or plan text in the result": no req_, PLANTED, MGL 1 | secondary | E13-015 | exact |
| 61 | "AC3 absent sources -> not_estimable with coverage": 3 entries present false | outcomes | E13-016 | exact |
| 67 | "AC5 no call results -> null" | outcomes | E13-017 | exact |
| 72 | "paper figure differs": outcome "contrary" with the one cap_hits difference (paper 1, census 2) | outcomes | E13-018 | exact |
| 77 | "matching paper figures keep support" | outcomes | E13-019 | exact |
| 81 | "no binaries": outcome "support" with audit_export.ran false (now: outcome "not_run" naming mg_evidence, since the migrated analysis needs the mg_evidence binary) | nobin | E13-020 | equivalent |
