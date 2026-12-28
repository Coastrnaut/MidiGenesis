# Tasks: A cap never changes what is sent before the cap point (MG-1350)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cap-prefix.md

**Test regex (targeted run)**: `^(backlog\.cap_0064\.ac01_check_capped_run_equal_uncapped_pref|evidence\.r7_skeleton|governance\.(interface_index|r6_test_honesty|cmake_script_policy|r7_evidence_no_qt))$`

Build target: `mg_evidence` only. Spec ahead: a later build agent implements; nothing here is done yet.

## Phase 1: Setup

- [x] T001 ~~Write RESUME.md (stage, open tasks) in specs/1350-mg-1350-privacy-provider-experiment-runner-mg-evidence-system-guard/RESUME.md~~ (not needed, waived by the lead 2026-12-25, reversible: a work-in-progress aid that was never written, and no other task needs the file)

## Phase 2: Foundational

- [X] T002 (2026-12-24: built in slot-5 build2 rc 0; cap_0064 Passed in testA2; damaged-line cases in the test) Create tools/evidence/cap_prefix.cpp with a header comment citing MG-1350 and contracts/cap-prefix.md, the `capPrefixCommand()` factory (name `cap-prefix`, schema `mg.evidence.cap_prefix/1`, value options `capped`, `uncapped`, usage `--capped FILE --uncapped FILE [--json]`), and a checkpoint reader: split on LF, refuse a missing final line break or a non-object line with exit 7 `evidence.cap_prefix.damaged` naming the file base name and line number (no regular expressions; research R6)
- [X] T003 (2026-12-24: `cap-prefix` runs from the built mg_evidence, testA2) Append `Command capPrefixCommand();  // MG-1350 (cap_prefix.cpp)` to tools/evidence/commands.h and `all.push_back(capPrefixCommand());` to the list in tools/evidence/commands.cpp (shared lists, append only)
- [X] T004 (2026-12-24: cap_prefix.cpp.obj compiled in build1/build2) Append `cap_prefix.cpp  # MG-1350: cap-prefix (capped run equals the uncapped prefix)` to the mg_evidence_lib sources in tools/evidence/CMakeLists.txt (shared list, append only)

## Phase 3: User Story 1 - prove a capped run is a prefix of the uncapped run (P1)

**Goal**: pass on an equal prefix, fail on the first differing position.
**Independent test**: `backlog.cap_0064.ac01_check_capped_run_equal_uncapped_pref` cases 1-4 and the cap-at-first-request case.

- [X] T005 [US1] (2026-12-24: cap_0064 Passed; plant capcode-any-stop red) In tools/evidence/cap_prefix.cpp build the run model per data-model.md: settings map (exactly one `settings` line, first), ordered dispatches `(key, request_hash)` with "key non-empty, digest 64 lowercase hex", and the cap point = 1-based dispatch position of the first `failed` line with `before_sending: true` whose code starts with `budget.` or `keyring.` or equals `real.prompt_over_price_limit` or `gen.cap_exceeded` (research R3)
- [X] T006 [US1] (2026-12-24: cap_0064 Passed; plant ac01-digest-ignored red) In tools/evidence/cap_prefix.cpp compare positions `1..prefix` (prefix = cap point - 1): fail exit 5 `evidence.cap_prefix.differs` at the first differing key or digest (report position, both keys and digests); fail exit 5 `evidence.cap_prefix.longer` when the uncapped run has fewer than `prefix` dispatches or its own cap point is at or before `prefix`; otherwise pass exit 0 with cap point, cap code, prefix, uncapped dispatch count and the `mock` label from settings
- [X] T007 [US1] (2026-12-24: cap_0064 Passed, testA2) In tools/evidence/cap_prefix.cpp write the text report lines and the `--json` object (schema `mg.evidence.cap_prefix/1`, fields of data-model.md, canonical order via canonjson.h); base names only, never a path, prompt, response or request id (FR-007)
- [X] T008 [US1] (2026-12-24: `cap prefix: OK`, cap_0064 Passed in 2.05 s, testA2) Create tests/evidence/cap_prefix/cap_prefix.cmake (first line `cmake_minimum_required(VERSION 3.25)`, args `-DEXE -DWORK`) that writes planted fullsong checkpoints in the client's line format (settings with `mock: "yes"`, dispatch, answer, failed) and checks: equal pair passes (cap point 4, prefix 3); digest changed at position 2 fails `differs` position 2 (the AC-1 planted fault); key changed at position 2 fails `differs`; capped longer than uncapped fails `longer`; uncapped own cap at position 2 fails `longer`; cap at the first request passes with prefix 0; a generated pair of 1,000 dispatches each that passes (plan performance goal, bounded by the test TIMEOUT); prints `cap prefix: OK` only when every case met
- [X] T009 [US1] (2026-12-24: test #3939 listed and Passed, testA2) Register `backlog.cap_0064.ac01_check_capped_run_equal_uncapped_pref` in tests/evidence/CMakeLists.txt (`COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DWORK=${CMAKE_BINARY_DIR}/evidence/cap_0064_prefix" -P .../cap_prefix/cap_prefix.cmake`, LABELS evidence, TIMEOUT 300, PASS_REGULAR_EXPRESSION "cap prefix: OK"), with a comment line naming MG-1350 (CAP-0064)

## Phase 4: User Story 2 - refuse a pair that cannot prove anything (P1)

**Goal**: every invalid pair is refused before any comparison, nothing written.
**Independent test**: the same test's refusal cases.

- [X] T010 [US2] (2026-12-24: refusal cases in cap_0064 Passed, testA2) In tools/evidence/cap_prefix.cpp run `refusedPath` (refusals.h) on both paths before reading (exit 7 `evidence.refused.*`); map unreadable files to exit 3 `evidence.io.read`
- [X] T011 [US2] (2026-12-24: cap_0064 Passed; plant cell-seed-ignored red) In tools/evidence/cap_prefix.cpp refuse in contract order: `unsupported` (no settings line, a settings line without the fullsong `windows` and `variant` fields, or any `loop_dispatch` line), `resumed` (a `paused` line, two settings lines, a key dispatched twice), `cell_mismatch` (settings differ after removing `event`, `song_cap_usd`, `budget_profile_sha256`; report the differing field names only), `no_cap_point` (capped run has no cap point)
- [X] T012 [US2] (2026-12-24: cap_0064 Passed, testA2) Extend tests/evidence/cap_prefix/cap_prefix.cmake with refusal cases: no cap point, seed differs (`cell_mismatch`), damaged line, missing final line break, paused run (`resumed`), no settings line (`unsupported`), a `loop_dispatch` checkpoint (`unsupported`), a capped run ending on an unanswered dispatch (`no_cap_point`), a path with an `r6-holdout` component (`evidence.refused.*`, file never created); assert exit codes and that the work folder gains no new file from the command

## Phase 5: Polish

- [X] T013 (2026-12-24: built mg_evidence, cap_0064 Passed; interface_index flags only mg.spend_tariff/1 (MG-1336), none for cap_prefix; cmake_script_policy Passed; honesty defects are unbuilt programs only, none for this test) Build `--target mg_evidence` through the build token, run the targeted regex above through the test token; run the interface-index check in check mode (expect 0 defects: no mg_evidence commands or `mg.evidence.*` schemas are indexed) and `mg_repo_check test-honesty` (expect OK); run `mg_repo_check cmake-script-policy` (expect OK)
- [X] T014 (2026-12-24: speckit-converge run, converged, converge.md; no RESUME.md exists) Run `/speckit-converge`, tick finished tasks, update RESUME.md, commit

## Dependencies

T001 → T002 → T003, T004 → US1 (T005 → T006 → T007 → T008 → T009) → US2 (T010, T011 → T012) → T013 → T014.
US2 shares the file with US1, so they run in order.

## Parallel opportunities

T003 and T004 touch different files and can run together; T008 (test script) can be drafted beside T005-T007.

## Implementation strategy

MVP is US1 (the AC-1 proof). US2 makes it safe against wrong inputs and is required before merge.

## Gate 4c review (2026-12-25)

- T001: RESUME.md was never written (T014 notes none exists). A work-in-progress aid; the lead waived it later the same day (see T001).
