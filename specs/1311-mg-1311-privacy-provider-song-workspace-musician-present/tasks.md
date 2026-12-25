# Tasks: Show what an offline continuation kept and what an erase left behind (MG-1311)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/marks-and-list.md
**Tests**: requested (ledger test names, planted faults).

**CTest regex**: `^backlog\.cap_0025\.|^core\.offline_fallback$|^test_prompt_history_sqlite$|^test_prompt_history_panel$`

**Planted faults** (test-only switches in the new checks):
- PF-1 marking skipped: `continuationMarks` returns the candidates with no origin. The kept and new case fails (AC-1).
- PF-2 marks by order: candidates are marked by time instead of provenance. The switch-back case fails.
- PF-3 listing skipped: the erase stores an empty list. The 2-of-3 case fails (AC-2).
- PF-4 words in the record: the event payload carries the description. The no-words check fails.

## Phase 1: Setup

- [ ] T001 Re-read these files:
  - `src/orchestration/resume_routing.cpp:100-115`
  - `include/midigenesis/orchestration/task_assignment.h:50-99`
  - `include/midigenesis/orchestration/candidate_store.h:36-43,106`
  - `src/composer/prompt_history.cpp:121-136`
  - `include/midigenesis/workspace/store.h:83-91,370-465`
  - `src/workspace_qt/sqlite_store.cpp` (the checkpoint reads)
  - the in-memory store in `src/workspace/store.cpp`

## Phase 2: Foundational (MG-1311b only)

- [ ] T002 Add `virtual Result<std::vector<CheckpointRecord>> checkpoints()` (all rows, oldest first) to the reader in `include/midigenesis/workspace/store.h`.
  - Implement it in `src/workspace_qt/sqlite_store.cpp` (`SELECT ... FROM checkpoints ORDER BY created_at, id`).
  - Implement it in the in-memory store in `src/workspace/store.cpp`.

## Phase 3: User Story 1 - kept and new parts after "Continue offline" (P1, MG-1311a)

- [ ] T003 [US1] Create `include/midigenesis/orchestration/continuation_marks.h` and `src/orchestration/continuation_marks.cpp` per the contract:
  - Return no marks unless `AssignmentService::history(task)` holds a version with reason `resume: continue offline`.
  - For each `listCandidates` row: provenance `providerProfile != "offline"` → Kept, with the label (profile label from the optional registry, else the id), plus " (mock)" when mock, plus " - <model>".
  - `"offline"` → New, label "offline".
  - An unreadable record → Unknown.
- [ ] T004 [US1] Write `tests/core_standalone/mg1311_continuation_marks_check.cpp` (Qt-free, in-memory workspace):
  1. Start a session whose task is assigned to `pp_0123456789abcdef`.
  2. Store one candidate with that provenance.
  3. Continue offline through `OfflineFallback::chooseOffline` (user actor).
  4. Store one offline candidate.
  5. Assert marks: [Kept "pp_... - model-x", New "offline"].
  6. A second task with no switch: 0 marks. A mock candidate: label contains "(mock)". The switch-back case: offline, then the provider again, then a third provider candidate marked Kept.
  7. Cover PF-1 and PF-2.
- [ ] T005 [US1] Register `backlog.cap_0025.ac01_mark_retained_new_part_offline_conti` (mg_core, PASS "mg1311_continuation_marks_check: OK") in `tests/privacy_provider_r7.cmake`.

## Phase 4: User Story 2 - drafts still holding the erased words (P1, MG-1311b)

- [ ] T006 [US2] In `src/composer/prompt_history.cpp` add `erasePromptListing`. Inside the same write transaction, before `tx->erasePrompt`:
  1. Read the entry's brief description.
  2. For every `checkpoints()` row with a `draftHash`, read the blob and record the row when it contains the description bytes, decoding it with `ws::DraftBundle::parse` (plan_bridge.h:65-76) and searching each decoded draft text, so JSON escaping cannot hide a match. A blob that is not a bundle is searched as raw bytes.
     - An empty description scans nothing.
  3. Append an event `composer.prompt_erased` with payload `{"seq":n,"drafts":[{"checkpoint","at","reason"}]}`, newest first, with no text.
  4. Erase and commit.
  5. Return the list and the notice (adding "No saved draft of this song holds the words." when the list is empty).
  - `erasePrompt` calls it and returns only the notice, so its signature and notice text are unchanged.
- [ ] T007 [US2] Add `erasedDraftHolders(service, seq)`. It reads the newest `composer.prompt_erased` event for `seq`, and returns nullopt when none exists (erased before MG-1311).
- [ ] T008 [US2] Write `tests/workspace_qt/mg1311_erased_draft_list_test.cpp` (QtTest, real SQLite store in a temporary folder):
  1. Save drafts: D1 holds the description, D2 holds it again in another key, D3 does not.
  2. Record the request, then call `erasePromptListing`.
  3. Assert exactly [D2, D1] (newest first) with their times and reasons.
  4. Reopen; `erasedDraftHolders` gives the same list.
  5. Assert the event payload contains 0 bytes of the description.
  6. A request with no draft gives an empty list and the extra notice sentence.
     - A description with a quote and a non-ASCII letter is still found.
     - An empty description gives an empty list.
  7. An entry erased through the old path (no event) gives nullopt.
  8. Cover PF-3 and PF-4.
- [ ] T009 [US2] Register `backlog.cap_0025.ac02_show_draft_holding_erased_prompt` in the Qt guard of `tests/privacy_provider_r7.cmake`:
  - Link `mg_workspace_qt Qt6::Test Qt6::Core`, AUTOMOC, offscreen environment.
  - PASS "mg1311_erased_draft_list: OK".

## Phase 5: GUI splits (not in this group)

- [ ] T010 [US1] (MG-1311c) Show the marks beside each candidate in the work list or take review (`src/gui/take_review_dialog.cpp` or the session view). Offscreen test.
- [ ] T011 [US2] (MG-1311d) `src/gui/prompt_history_panel.cpp`:
  - The delete status lists the drafts.
  - A deleted entry's row shows "still in N saved drafts" from `erasedDraftHolders`.
  - A listed draft the panel can no longer find shows "no longer stored".
  - Offscreen test.

## Phase 6: Polish

- [ ] T012 Build through the build token and run the regex through the test token. Enable each planted fault once.
- [ ] T013 Confirm the MG-450 and MG-462 tests are unchanged, mg_core links no Qt, there are no metric rows, and no stored record is rewritten.

## Dependencies

- MG-1311a: T001 → T003 → T004 → T005.
- MG-1311b: T001 → T002 → T006 → T007 → T008 → T009.
- The two chains are independent. T010 waits for T003; T011 waits for T007.

## Strategy

The splits run in parallel: MG-1311a (about 1.5 h, 3 tasks) and MG-1311b (about 2 h, 4 tasks). Then the GUI splits:
MG-1311c and MG-1311d (about 1 h each). 13 tasks.
