# Tasks: Studio sends journal their intent (MG-4610)

**Tests**: required (FR-007, SC-001..SC-003), written first and seen red. Scripted stand-in provider only. Boxes ticked by hand from
the implementer's own logs.

## Phase 1: Setup

- [ ] T001 List every studio path that sends to a provider for a session task (start at src/gui/variant_generation_panel.cpp:287 and
  the callers of `ProviderChainOptions::PersistentBudget` in src/gui/mainwindow.cpp:258-263, :2172); write the list here; if more than
  two paths, split FR-004 into a new id before coding (plan Complexity Tracking)

## Phase 2: Foundational

- [ ] T002 Test fixture in tests/workspace_qt/test_studio_journal_intent.cpp: a workspace song with one session task, the persistent
  budget layer over a scripted stand-in that records when it is called, and a journal reader

## Phase 3: User Story 1 - A task send is saved before it leaves (P1)

- [ ] T003 [US1] Test: when the stand-in is called, the journal already holds an intent for the task with the request's SHA-256 and the
  linked provider attempt, in state dispatched; see it red (FR-001, FR-003, SC-001)
- [ ] T004 [US1] Test: a store that refuses the intent save gives "nothing was sent", `ws.journal.persistence`, the stand-in not called,
  and the attempt released (FR-002)
- [ ] T005 [US1] Test (child process, as the MG-833 recovery tests do): kill after the stand-in received the request; reopen through the
  studio's own Document open (src/gui/document.cpp:1617-1634: journal recovery and the MG-833 ledger recovery), not a test-only
  recovery call; the request is listed uncertain with its task; the stand-in gets no second call (FR-005, SC-002)
- [ ] T014 [US1] Test per task send path of T001 (the variant job panel, src/gui/variant_generation_panel.cpp:287, included): the
  journal intent exists before the stand-in is called (FR-008); see each red
- [ ] T006 [US1] Test: a valid answer saved as a candidate leaves the attempt complete; an invalid one records its code and usage and no
  answer text (FR-004); and the edge cases: an adopted reservation (MG-494) links the intent to that attempt, a read-only song records
  nothing, two sends of one task make two intents (spec Edge Cases)
- [ ] T007 [US1] Add the optional journal binding (store opener, task id) to `PersistentBudgetProvider` in
  include/midigenesis/workspace/provider_budget.h and src/workspace/provider_budget.cpp; with it, `send` uses `recordLinkedIntent`,
  then `beginDispatch`, then `markDispatched`, releasing on any failure before the send (FR-001..FR-003)
- [ ] T008 [US1] Pass the binding through `ProviderChainOptions::PersistentBudget` (include/midigenesis/qt/provider_factory.h,
  src/qt/provider_factory.cpp) and set it in the task send paths of T001
- [ ] T009 [US1] Record `recordReceipt` where the task path saves the candidate and `recordFailure(code, usage)` for failed or invalid
  answers (FR-004)

## Phase 4: User Story 2 - The guide says what a verb send keeps (P2)

- [ ] T010 [US2] Add to docs/guides/ai-composer.md "What is saved and when" (:497-512) one row or sentence: an AI verb's request on
  the Claude API route keeps its budget reservation and dispatch mark (src/gui/ai_connection.cpp:349), on the Claude Code route one line
  in `calls.jsonl`, and not a journal entry; re-read both routes first (FR-006)

## Phase 5: Polish

- [ ] T011 Plant C:/GIT/MidiGenesis-tmp/spec-handover/planted-4610-no-intent.patch (`recordLinkedIntent` replaced by plain reserve):
  T003 turns red (SC-003). Also, each with its CTest log beside it: planted-4610-panel-no-binding.patch (the variant job panel sets no
  binding; its T014 test red), planted-4610-send-after-failed-save.patch (a refused intent save still forwards; T004 red),
  planted-4610-no-receipt.patch and planted-4610-text-in-failure.patch (T006 red), planted-4610-resend-on-reopen.patch (reopen sends the
  uncertain request again; T005 red); never in the repository
- [ ] T012 Register tests/workspace_qt/test_studio_journal_intent.cpp beside the other workspace_qt tests; run
  `ctest --preset agent-ninja-release -R "studio_journal_intent|request_journal|provider_budget" -j 8` and the product guards through
  the test token; tick from that log only
- [ ] T013 Confirm nothing of MG-1171..1183 is touched (B10.5); converge table for the outside converge

## Dependencies

T001 first (may split the feature); T002 before T003-T006 and T014; tests red before T007-T009; T010 independent.

## Parallel examples

T010 beside T007; T003-T006 are cases in one file.

## Implementation strategy

MVP: T003-T005 with T007-T008 (intent and dispatch before send, recovery). Then T006 and T009 (closing), or as a split id.
