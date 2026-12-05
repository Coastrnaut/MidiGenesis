# Tasks: Checks batch: round 4 and 5 doc checks (panel reference, A/B guides, journeys, accessibility gate)

**Input**: Design documents from `specs/855-mg-855-checks-batch-round-4-and-5-doc-checks-panel-refe/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/cli.md, quickstart.md

**Tests**: required (test-first). Each subcommand's planted cases are written and seen failing (subcommand missing or
stubbed: `unknown subcommand`, exit 2) before the port, run through the binary directly until the switch commit; the CTest names stay those of the Python registrations.

Phases 3-7 each port one check and serve US1 (live verdict) and US2 (planted defects) for that check; Phase 8 is US3.

## Phase 1: Setup

- [x] T001 Record `ctest --preset windows-msvc-release -N` names before the switch in .autonomy/evidence/MG-855/ctest-names-before.txt
- [x] T002 Run the five Python checks, their self-tests and tests/scripts/test_panel_reference.py on the current tree and record exit codes and summary lines (baseline) in .autonomy/evidence/MG-855/summary.md

## Phase 2: Foundational

- [x] T003 Create tools/repo_check/checks/ab_protocol_text.h: `re.M` section scanner and section replace, table rows, pin parser, case-insensitive word-list search with Python word boundaries, line-wise `re.sub` helper
- [x] T004 Draft tests/repo_check/batches/r6-279.cmake with the ten registrations (names and pass expressions of plan §Registrations; TIMEOUT 120 for the A/B tests); the file lands in the T023/T024 switch commit, because a registration beside the still-present Python one would duplicate the CTest name; until then the planted cases run through `mg_repo_check <sub> --self-test` directly

## Phase 3: panel-reference (US1, US2)

- [x] T005 [US2] Write the planted roots of the former harness (synthetic 10-item catalogue and its rendered reference; the clean root and the 15 defect cases, `--write` refusal with args) and the non-planted cases (anchor rule, content strings, determinism, LF) in tools/repo_check/checks/panel_reference.cpp; see them fail before the port
- [x] T006 [US1] Port catalogue load and validation, render, check and `--write` to tools/repo_check/checks/panel_reference.cpp (same `DEFECT` lines and summary; exit 1 on defects)
- [x] T007 [US1] Build and run `mg_repo_check panel-reference` and `--self-test` on the current tree: `panel reference: 146 entries, 8 groups, 0 defects`, `panel reference selftest: all 15 defects detected`; `--write` on a copy reproduces docs/lab/engineering/rounds/round4/panel-reference.md byte for byte

## Phase 4: prompt-kit-ab (US1, US2)

- [x] T008 [US2] Write the 12 mutations (in-memory self-test and `--plant DIR` roots) in tools/repo_check/checks/prompt_kit_ab.cpp; see them fail before the port
- [x] T009 [US1] Port the MG-625 protocol rules (status, briefs, arms, providers, seeds, metrics, stop rules, claims, results, pins) to tools/repo_check/checks/prompt_kit_ab.cpp with the same `defect:` lines and summary
- [x] T010 [US1] Build and run `mg_repo_check prompt-kit-ab` and `--self-test`: summary with 16 metrics and 4 pinned prompts, 0 defects; `self-test: 12/12 mutations detected`

## Phase 5: songwriter-guide-ab (US1, US2)

- [x] T011 [US2] Write the 16 mutations (in-memory self-test and `--plant DIR` roots) in tools/repo_check/checks/songwriter_guide_ab.cpp; see them fail before the port
- [x] T012 [US1] Port the MG-628 rules (guide guard metrics, owner-capped runs, two pin sources) to tools/repo_check/checks/songwriter_guide_ab.cpp
- [x] T013 [US1] Build and run `mg_repo_check songwriter-guide-ab` and `--self-test`: summary with 17 metrics, 7 pinned prompts, 4 capped runs, 0 defects; `self-test: 16/16 mutations detected`

## Phase 6: round4-journeys (US1, US2)

- [x] T014 [US2] Write the 5 planted cases, the write round trip and the valid-record case (self-test and `--plant DIR` roots) in tools/repo_check/checks/round4_journeys.cpp; see them fail before the port
- [x] T015 [US1] Port render, check, `--write`, `--record`, `--doc` and the unreadable-record exit 2 to tools/repo_check/checks/round4_journeys.cpp
- [x] T016 [US1] Build and run `mg_repo_check round4-journeys` and `--self-test`: `round4 scripted journeys: OK journeys=8 runs=3`, `round4 scripted journeys selftest: all 5 defects detected`; `--write` on a copy reproduces docs/lab/engineering/rounds/round4/scripted-journeys.md byte for byte

## Phase 7: round4-accessibility-gate (US1, US2)

- [x] T017 [US2] Write the 6 mutations (self-test on a temp copy and `--plant DIR` roots) in tools/repo_check/checks/round4_accessibility_gate.cpp; see them fail before the port
- [x] T018 [US1] Port surfaces, automated rows, owner rows and the claim rule (private copy of the MG-540 patterns) to tools/repo_check/checks/round4_accessibility_gate.cpp
- [x] T019 [US1] Build and run `mg_repo_check round4-accessibility-gate` and `--self-test`: `round4 accessibility gate: OK surfaces=18`, `round4 accessibility gate selftest: all 6 defects detected`

## Phase 8: Parity, switch and deletion (US3)

- [x] T020 [US3] Write .autonomy/evidence/MG-855/parity_run.py (evidence only): old and new on the current tree and on every planted root (own copy per side; scripts without `--root` run as a copy in `<root>/scripts/`), `--write` outputs compared by sha256, self-test exits; writes .autonomy/evidence/MG-855/parity.md and tests/repo_check/parity/r6-279.json
- [x] T021 [US3] Run the parity runner with planted roots under out/mg855/ in the slot; every case equal; no user home path in the outputs
- [x] T022 [US3] Confirm governance.r6_repo_check_batch_parity fails while the replaced files still exist (red), with the parity record in place
- [x] T023 [US3] In one commit: delete scripts/panel_reference.py, scripts/prompt_kit_ab_check.py, scripts/songwriter_guide_ab_check.py, scripts/round4_journeys_report.py, scripts/round4_accessibility_gate_check.py and tests/scripts/test_panel_reference.py
- [x] T024 [US3] In the same commit: remove the old registrations from tests/governance/CMakeLists.txt, tests/round5_prompt_kit.cmake and tests/round5_songwriter_guide.cmake (one pointer comment each) so the r6-279.cmake registrations are the only ones
- [x] T025 [US3] Re-run `cmake --preset windows-msvc`; record the after list in .autonomy/evidence/MG-855/ctest-names-after.txt and the (empty) diff in .autonomy/evidence/MG-855/ctest-names.diff

## Phase 9: Polish and evidence

- [x] T026 Test-count check: `ctest --preset windows-msvc-release -N -R "<section regex>"` lists the 9 named tests (11 with the two `_negative` tests the unanchored regex also matches); log in .autonomy/evidence/MG-855/count-check.txt
- [x] T027 Run the named tests in windows-msvc-release (below-normal, -j 8); log .autonomy/evidence/MG-855/named-tests.log
- [x] T028 Core-release build and tests: skipped (B6, gate covers); noted in .autonomy/evidence/MG-855/summary.md
- [x] T029 Portability scan of the new sources (no windows.h, Win32, COM, cmd, powershell, socket, process start) in .autonomy/evidence/MG-855/portability.log
- [x] T030 Merge main, Release build, full Release ctest (-j 8, below-normal); log .autonomy/evidence/MG-855/full-release-ctest.log
- [x] T031 Write .autonomy/evidence/MG-855/summary.md (commands, exit codes, log sha256, revision); `git ls-files` shows none of the six files; scan evidence for user home paths
- [x] T032 Checklist count 0 (`grep -c "\- \[ \]" checklists/*.md`), final report (P9)

## Dependencies

- Phase 1 → Phase 2 → Phases 3-7 (independent of each other; disjoint files) → Phase 8 → Phase 9.
- T022 needs T020/T021; T023 and T024 are one commit.

## Parallel opportunities

- T005/T008/T011/T014/T017 touch disjoint files and could run in parallel ([P] not marked: one agent, one build tree).

## Implementation strategy

MVP: Phase 3 (the panel reference, the generator with the byte-for-byte rule). Then the four smaller checks, then the
switch.
