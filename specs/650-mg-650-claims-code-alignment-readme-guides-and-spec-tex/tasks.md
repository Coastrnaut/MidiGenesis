# Tasks: MG-650 Claims-code alignment: README, guides and spec text

**Input**: Design documents from `specs/650-mg-650-claims-code-alignment-readme-guides-and-spec-tex/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/claims-docs-checks.md, quickstart.md
**Tests**: required (test-first). Each check is written and run red against the old text before the doc edit it guards.
**Kind**: research-only: no native build; core-release build and tests skipped (B6, the lead's gate covers them).

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [ ] T001 Create the folder tests/r6/claims_docs/ with fixtures/ and the script skeleton tests/r6/claims_docs/check_claims_docs.py (argparse subcommands readme-status, loopback, engines, spec215, evidence; `--root`; exit codes 0/1/2 per contracts/claims-docs-checks.md; stdlib only)
- [ ] T002 Create tests/r6/claims_docs/claims_docs.cmake with the four add_test lines (`python -I`, PASS_REGULAR_EXPRESSION from the contract, TIMEOUT 60) and include it once from tests/CMakeLists.txt inside the `if(Python3_EXECUTABLE)` docs block after round5_research.cmake

## Phase 2: Foundational

- [ ] T003 Add the shared self-test harness to tests/r6/claims_docs/check_claims_docs.py: copy named files into a temp dir, apply a planted mutation, re-run the check with overrides as a child process (`python -I`), require exit 1 and the expected error code; print `self-test N/N planted rejected` or `ERROR SELFTEST: planted case <id> accepted`

## Phase 3: User Story 1 - README round status (P1) MVP

**Goal**: README status matches the ledger round name and record count. **Independent test**: `governance.r6_readme_status`.

- [ ] T004 [US1] Implement `readme-status` in tests/r6/claims_docs/check_claims_docs.py: markers `<!--status:round-->Round N`, `<!--status:records-->N` (RS3 when missing), expected round = max `round<N>` ledger key (1 when none, RS1), records = len(features) (RS2), per-round breakdown `<n> Round <K>` inside the Status section (RS5), no "still being implemented" Round 4 row (RS6)
- [ ] T005 [P] [US1] Add fixtures tests/r6/claims_docs/fixtures/readme_status_round4_unmarked.txt (the old README status paragraph, verbatim) and tests/r6/claims_docs/fixtures/readme_status_stale_count.txt (marked, Round 5, count 610)
- [ ] T006 [US1] Add planted cases RS1 (Round 4), RS2 (610), RS3 (markers removed), RS4 (ledger plus `round6` and one record), RS5 (breakdown wrong), RS7 (ledger without round keys: expected Round 1, reports RS1) and both fixtures to the readme-status self-test; run `python -I tests/r6/claims_docs/check_claims_docs.py readme-status` and record it red on the current README (RS3) in .autonomy/evidence/MG-650/logs/red-readme-status.log
- [ ] T007 [US1] Update README.md Status paragraph (markers, Round 5 complete, 643 records with the breakdown, Round 6 planned) and the "Still being implemented" row of the not-done table; run readme-status green

## Phase 4: User Story 2 - README loopback wording (P1)

**Goal**: the README network sentence names only the triggers the policy allows. **Independent test**: `docs.r6_readme_loopback_wording`.

- [ ] T008 [US2] Implement `loopback` in tests/r6/claims_docs/check_claims_docs.py: extract `probeAllowed` from src/qt/local_detect.cpp, classify cases (false = never, true = always, else after_acceptance), enum set from `probeTriggerName` (LW4 when unclassifiable or unstated), phrase table from plan §(2) (LW3, LW5), stale phrase (LW1), "no outbound connection" (LW2)
- [ ] T009 [US2] Add planted cases (stale sentence restored, "no outbound connection" removed, PlainLaunch returns true, new trigger AutoStart, AiSettingsOpened phrase removed); run loopback red on the current README in .autonomy/evidence/MG-650/logs/red-loopback.log
- [ ] T010 [US2] Rewrite the network sentence in README.md (lines 12-15) per plan §(2); run loopback green

## Phase 5: User Story 3 - Engines determinism scope (P2)

**Goal**: engines.md scopes byte-identical MIDI to the same build. **Independent test**: `docs.r6_engines_determinism_scope`.

- [ ] T011 [US3] Implement `engines` in tests/r6/claims_docs/check_claims_docs.py: count src/generators/*.cpp files with floating-point library calls; section `## Determinism, seeds and reproduction`; ED1 unscoped "platform-independent", ED2 "byte-identical" bullet without "same build", "compiler" and "flags", ED3 "E01" or "mismatch item 16" missing
- [ ] T012 [US3] Add planted cases (original bullets restored ED1, byte-identical unscoped ED2, E01 removed, item 16 removed); run engines red on the current guide in .autonomy/evidence/MG-650/logs/red-engines.log
- [ ] T013 [US3] Edit docs/guides/engines.md determinism bullets per plan §(3); run engines green

## Phase 6: User Story 4 - Spec 215 soft-tempo amendment (P2)

**Goal**: spec 215 carries the soft-range amendment with a7b6f391. **Independent test**: `docs.r6_spec215_soft_tempo`.

- [ ] T014 [US4] Implement `spec215` in tests/r6/claims_docs/check_claims_docs.py: SA1 amendment file specs/215-mg-215-genre-specialist/amendments/001.md exists, SA2 `a7b6f391`, SA3/SA4 thresholds equal `kSoftRangeFullDeviation`/`kSoftRangeWarnDeviation` from include/midigenesis/generators/song.h (as percent or decimal), SA5 original spec.md tempo text present, SA6 "soft"
- [ ] T015 [US4] Add planted cases (commit removed, 25% -> 30%, 10% -> 15%, original spec line rewritten, amendment deleted); run spec215 red (SA1) in .autonomy/evidence/MG-650/logs/red-spec215.log
- [ ] T016 [US4] Write specs/215-mg-215-genre-specialist/amendments/001.md per plan §(4) (spec.md stays byte-identical); run spec215 green

## Phase 7: Polish and evidence

- [ ] T017 Run `cmake --preset windows-msvc` (configure only) and the count check `ctest --preset windows-msvc-release -N -R "^(governance\.r6_readme_status|docs\.r6_readme_loopback_wording|docs\.r6_engines_determinism_scope|docs\.r6_spec215_soft_tempo)"` = Total Tests: 4; log to .autonomy/evidence/MG-650/ctest-count.log
- [ ] T018 Run the four named tests in windows-msvc-release (below-normal, -j 8) and `ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 8`; logs in .autonomy/evidence/MG-650/
- [ ] T019 Write .autonomy/evidence/MG-650/claims-docs-check.json with `python -I tests/r6/claims_docs/check_claims_docs.py evidence --out ...` (command, exit code, log sha256, duration in seconds, revision; each check under 10 s per SC-005)
- [ ] T020 Confirm `grep -c "\- \[ \]" specs/650-mg-650-claims-code-alignment-readme-guides-and-spec-tex/checklists/*.md` prints 0 per file; core-release build/tests reported "skipped (B6, gate covers)"; confirm the diff touches no src/, include/ or product CMake file and docs/lab/paper/ is unchanged (FR-011, FR-013, FR-014)
- [ ] T021 Merge main (committed at once), re-run the Release configure and the full Release ctest per the lead brief, then send the P9 final report

## Dependencies

- T001-T003 before every story. US1-US4 independent of each other (US1 and US2 both edit README.md: run T007 before T010 to avoid edit conflicts). Polish after all stories.
- Within a story: check + planted cases (red) before the doc edit (green).

## Parallel examples

- T005 (fixtures) with T004 (script). All check code shares one script file, so T004, T008, T011 and T014 run in sequence.

## Implementation strategy

MVP = US1 (README status check). Then US2, US3, US4, then evidence.
