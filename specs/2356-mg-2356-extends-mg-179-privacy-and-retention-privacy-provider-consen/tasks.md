# Tasks: MG-2356 Privacy notice tied to the current policy, the rights condition and the sent song parts

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/notice-checks.md

## Phase 1: Setup

- [X] T001 Declare `importedMaterial` (bool, default false), `noticeStaleIds` and `noticeDisclosureGaps` in include/midigenesis/ai/privacy_summary.h per contracts/notice-checks.md

## Phase 2: User Story 2 - rights line (P1)

**Independent test**: the notice for imported material carries `send_rights`; own-song notices are unchanged.

- [X] T002 [US2] Add the `send_rights` line (sent=false) right after `score_context`, only when importedMaterial and the provider sends, in src/ai/consent/privacy_summary.cpp

## Phase 3: User Story 1 - staleness (P1)

**Independent test**: changing one input makes the old notice stale with that line's id.

- [X] T003 [US1] Implement `noticeStaleIds` (by id: text or sent flag differs, missing, extra; "retention_facts" when facts, source or date differ) in src/ai/consent/privacy_summary.cpp

## Phase 4: User Story 3 - disclosure (P1)

**Independent test**: every sent summary part is named by the notice; a planted gap is reported.

- [X] T004 [US3] Implement `noticeDisclosureGaps` over `summaryContextFields` with the research.md map (tempo, meter, key, sections, chords, "per track"; title -> `title` line starting "Sent:") in src/ai/consent/privacy_summary.cpp

## Phase 5: Tests and registration

- [X] T005 Write tests/ai/privacy/mg2356_notice_check.cpp with modes ac01 (11 inputs flipped, planted stale notice), ac02 (4 provider kinds byte-identical without the flag; offline without the line; planted notice missing the line) and ac03 (songs with and without chords and title; planted composition line without chords)
- [X] T006 Register `backlog.mg2356.ac01..ac03` in tests/privacy_provider_r7.cmake (PASS_REGULAR_EXPRESSION "mg2356_notice_check acNN: OK", TIMEOUT 300)
- [X] T007 Add three sorted rows to tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [X] T008 Re-configure, build mg_core_tests through the token, run `^backlog\.mg2356\.ac0[123]$` and the existing notice tests

## Dependencies

T001 -> T002..T004 (same file, sequential) -> T005 -> T006..T008. MVP: US1 (T001, T003).

## Phase 6: Convergence

- [X] T009 Name the `recipient_header` stale id (recipient or leaves-computer differs) in contracts/notice-checks.md and assert it for the remote and destination flips in tests/ai/privacy/mg2356_notice_check.cpp per Clarifications Q1 (unrequested)

## Phase 7: Convergence

- [X] T010 Name the `recipient_header` id in the noticeStaleIds declaration comment in include/midigenesis/ai/privacy_summary.h per FR-001 (partial)
