# Tasks: every plan repair turn keeps its codes and rejected text (MG-1980)

**Beside a tick**: "gate 32" is run 20261230T231236Z at cd0451833d (C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4), tests no. 434, 5212, 6038 and 6039 Passed. "night B3" is the independent reader's yes in C:/GIT/MidiGenesis-tmp/closeout/reads-nightB3.md, block 2 (kept as reads-nightB3-fixed-1230.md, sha256 fd8a6bc80f), read at cd0451833d. Ticked by hand from that report on 2026-12-30.

**Input**: specs/1980-mg-1980-mgl-plan-and-diagnostics-system-persist-part-3/ (plan.md, spec.md, research.md, data-model.md, contracts/rejected-turns.md)

**Tests**: requested by the ledger acceptance (`ai.repair_turn_record`).

**Feature CTest regex**: `^(ai\.repair_turn_record|core\.refused_plan|test_refused_plan_archive|core\.r6_studio_song_flow)$`;
touched areas: the orchestration and CLI studio suites (`core\.llm_song_plan.*`, `core\.r6_studio_song.*`) and
`ctest --preset agent-ninja-product` (tests/ and CMake change).

**Planted faults** (run once each, record the failing case in research.md, revert):
- F1: the rejected turn is written only when the repair also fails → case repaired fails (0 turns instead of 1).
- F2: the rejected text hash is stored under `rejected.localOnlyDraft` instead of top-level `localOnlyDraft` →
  `test_refused_plan_archive` repair-turn case fails (the text survives the archive).
- F3: the reader gives every turn the codes of the last turn → case refused fails (turn 1 codes wrong).

## Phase 1: Setup

- [X] T001 (independent reader: C:/GIT/MidiGenesis-tmp/closeout/reads-494-c.md, sha256 5179fc3407; gate 38, no. 6063 Passed) [P] Create tests/core_standalone/repair_turn_record_check.cpp skeleton with a scripted mock provider (replies
  queued in order, `mock = true`, no network) and an in-memory song workspace, as tests/core_standalone/refused_plan_check.cpp does;
  register `ai.repair_turn_record` in tests/refused_plan.cmake (mg_core, PASS_REGULAR_EXPRESSION "repair_turn_record_check: OK",
  TIMEOUT 300) and add its honesty entry to tests/r6/end_user_paths/honesty-reasons.json
  Note in place of the honesty entry (from C:/GIT/MidiGenesis-tmp/closeout/reads-nightB3.md, sha256 fd8a6bc80f, read at cd0451833d; box left open for a re-read): No honesty entry is needed: governance.r6_test_honesty passes without one.

## Phase 2: Foundational

- [x] T002 (gate 32; night B3) Add `struct PlanRejectedTurn { int turn; std::vector<std::string> codes; int droppedCodes; std::string text, textHash; std::string availability; }`
  ("availability: present | not_in_copy | no_plan") and `std::vector<PlanRejectedTurn> rejectedTurns` ("in turn order")
  to `PlanAttemptView` in include/midigenesis/orchestration/llm_song_plan.h

## Phase 3: User Story 1 - repaired attempt (P1) MVP

**Independent test**: cases repaired, reopen, provider_fails_on_repair, old_events

- [x] T003 (gate 32; night B3) [US1] Give `recordRequest` in src/orchestration/llm_song_plan.cpp an optional rejected turn (turn, codes,
  dropped count, text); when present write `rejected` {turn, codes (at most kMaxLlmPlanReasons), codes_dropped when > 0,
  no_plan when the text is empty} and top-level `localOnlyDraft` = `ws::contentHash(ws::BlobKind::Draft, text)`, and put
  the Draft blob in the same transaction as the event
- [x] T004 (gate 32; night B3) [US1] In the repair branch (~line 910) pass turn `ask.turn`, the codes of `check.reasons` and `check.sentMgl`
  to that `recordRequest` call; `llmPlanRepairRequest` and the digest are unchanged
- [x] T005 (gate 32; night B3) [US1] In the attempt view reader (~line 1160, `kLlmPlanRequestEvent` branch) read `rejected` into a
  `PlanRejectedTurn`, the text from the Draft blob named by `localOnlyDraft` (`not_in_copy` when missing, `no_plan`
  when flagged); events without `rejected` add nothing
- [x] T006 (gate 32; night B3) [US1] Cases repaired (reply 1 fails with two codes, reply 2 passes: 1 turn, codes in order, byte-equal text),
  reopen (close and reopen the workspace: same turn), provider_fails_on_repair (repair send fails: turn 1 still recorded),
  old_events (a hand-written old request event without the keys: 0 turns, view otherwise equal) in
  tests/core_standalone/repair_turn_record_check.cpp; also assert the recorded repair request digest equals `llmPlanRepairRequest` +
  `llmPlanRequestDigest` computed directly in the test from the same payload (the record changes no request)

## Phase 4: User Story 2 - refused attempt (P1)

**Independent test**: cases refused, no_plan, many_codes

- [x] T007 (gate 32; night B3) [US2] In the reader's `kLlmPlanResultEvent` branch, when the stored status is Refused, append the final turn
  from that event alone (turn = number of requests so far, codes = its reason codes, text from its `localOnlyDraft`
  blob, `not_in_copy` when missing) after the request-event turns, without a second blob; later person repairs
  (`kLlmPlanRepairEvent`, MG-624) change `refusedMgl` as today but never this turn
- [x] T008 (gate 32; night B3) [US2] Cases refused (two failing replies: turns 1 and 2, each with its own codes and text), no_plan (reply 1 is
  prose only: turn 1 has codes and `no_plan`), many_codes (more codes than kMaxLlmPlanReasons: limit kept, dropped count
  recorded), person_repair (after a person's local repair of the refused plan, the final model turn keeps the model's
  text and codes) in tests/core_standalone/repair_turn_record_check.cpp

## Phase 5: User Story 3 - local-only text (P2)

**Independent test**: `test_refused_plan_archive` repair-turn case

- [x] T009 (gate 32; night B3) [US3] Add a case to tests/workspace_qt/test_refused_plan_archive.cpp: an attempt with a rejected repair turn,
  exported to a portable archive with default options; the archive holds no rejected text blob, the reopened view shows the
  turn with codes, hash and `not_in_copy`; a local backup keeps the text

## Phase 6: Polish

- [x] T010 (gate 32; night B3) [P] Add `rejected_turns` (turn, codes, text_sha256, text availability; never the text) to `planJson` in
  src/cli/studio/studio_song.cpp, only when non-empty, and a case in tests/cli/studio/song/song_flow_check.cpp (`flow`
  mode) that a repaired mock attempt lists it (test `core.r6_studio_song_flow`)
- [ ] T011 Run planted faults F1-F3, record and revert
- [x] T012 (gate 32; night B3) Run the feature regex and touched-area tests through the test token

## Dependencies

T001-T002 first; US1 (T003-T006) before US2 (T007-T008, same reader); US3 (T009) and T010 after US1; T011-T012 last.

## Implementation strategy

US1 is the MVP (the ledger's failure case); US2 completes the list; US3 proves the privacy rule.
