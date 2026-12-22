# Tasks: A broken draft reopens as a draft (MG-1638)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/draft-reopen-report.md
**Feature test regex**: `^backlog\.cap_0229\.ac03_` (test `backlog.cap_0229.ac03_broken_draft_reopens_as_draft`, pass
text `broken_draft_reopen_check: OK`). Rerun: `^core\.workspace_service_standalone$`.
**Planted faults** (each must fail the check): (a) the report treats an unparsable draft blob as `none` (uses
`latestDrafts`); (b) reopen compiles the broken draft and opens its song → score differs from the head; (c) the report
commits a version (history grows); (d) the first-error rule takes the last error → wrong line.
**Split**: MG-1638-gui (studio window slot): `src/gui/document.cpp` `recoverySummary()` sentence, the MGL editor's draft
label at `src/gui/mainwindow.cpp:203`, a `tests/gui` check.

## Phase 1: Setup

- [ ] T001 Re-read `include/midigenesis/workspace/service.h` (`checkpoint`, `latestCheckpoint`, `snapshot`),
  `include/midigenesis/workspace/plan_bridge.h` (`DraftBundle::parse`), `include/midigenesis/mgl/parser.h` and
  `include/midigenesis/mgl/compiler.h`; no changes.

## Phase 2: Foundational

- [ ] T002 Create `include/midigenesis/workspace/draft_reopen.h`: `enum class DraftReopenState { None, Compiles, Broken,
  Unreadable }`, `std::string_view draftReopenStateName(DraftReopenState)` ("none" | "compiles" | "broken" |
  "unreadable"), `struct DraftReopenReport` (data-model.md), `inline constexpr const char* kSongTextDraftKey =
  "mgl.source";`, and `Result<DraftReopenReport> draftReopenReport(WorkspaceService&, std::string_view branch = "main")`.

## Phase 3: User Story 1 - the draft is labelled (P1)

- [ ] T003 [US1] Implement `src/workspace/draft_reopen.cpp`: `snapshot(branch)` for the accepted revision id and
  sequence; `latestCheckpoint(branch)`; no checkpoint or no draft or no `mgl.source` key → None; `DraftBundle::parse`
  failure → Unreadable; `mgl::parseText` then `mgl::compile` on the text; any error diagnostic → Broken with the error of
  lowest (line, column) and its message (sanitized, no paths); otherwise Compiles; build the sentence of data-model.md.
  Read-only: no `commit`, `stage`, `checkpoint` or `restore` call.
- [ ] T004 [US1] Write `tests/core_standalone/broken_draft_reopen_check.cpp` part 1 on a `MemoryWorkspaceStore`:
  commit two versions (the accepted head is the second); `checkpoint(main, CheckpointReason::Timer, bundle)` with
  `mgl.source` holding text with one error on line 4 (and a later error on line 9) → report Broken, line 4, sequence of
  the head, sentence names "#<sequence>" and contains no '/' or '\\'; then a compiling draft → Compiles; then a draft blob
  "{not json" → Unreadable; then a fresh workspace with no checkpoint → None and empty sentence.

## Phase 4: User Story 2 - the audible song is the accepted head (P1)

- [ ] T005 [US2] Extend the check part 2: for each of the four cases, record `history(main, 1000).size()` and the head's
  `scoreHash`, run `draftReopenReport`, then `DocumentBridge::attach(service, "main")`; the bridge `score()` equals the
  accepted head's score (canonical hash equal), the history size is unchanged and the latest checkpoint id is
  unchanged; repeat case Broken after `MemoryWorkspaceStore::setReadOnly(true)` (store.h:608) on a service over the same store (same report, nothing written); print
  `broken_draft_reopen_check: OK`.
- [ ] T006 [US2] Register in `tests/workspace/CMakeLists.txt` beside `core.workspace_service_standalone`:
  `mg_test_program(mg_core_tests broken_draft_reopen_check core_standalone/broken_draft_reopen_check.cpp)`, link
  `mg_core`, `mg_apply_flags`, `add_test(NAME backlog.cap_0229.ac03_broken_draft_reopens_as_draft COMMAND mg_core_tests
  broken_draft_reopen_check)`, PASS_REGULAR_EXPRESSION `broken_draft_reopen_check: OK`, TIMEOUT 300.

## Phase 5: Polish

- [ ] T007 Re-configure, build `mg_core_tests`, run `^backlog\.cap_0229\.ac03_` and the rerun; apply planted faults
  (a)-(d) one at a time and confirm each fails; add the honesty-reasons entry
  (`tests/r6/end_user_paths/honesty-reasons.json`) and run `^governance\.(interface_index|r6_test_honesty)$`.

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006 → T007 (one test file; no [P] tasks).

## Implementation strategy

MVP is both stories (AC-3 needs the label and the audible song). The GUI split shows the sentence afterwards.
