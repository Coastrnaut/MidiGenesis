# Tasks: A broken draft reopens as a draft (MG-1638)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/draft-reopen-report.md
**Feature tests**: `backlog.cap_0229.ac03_broken_draft_reopens_as_draft` (core, pass text `broken_draft_reopen_check: OK`) and
`test_mg1638_reopened_draft` (studio window, offscreen). Rerun: `^core\.workspace_service_standalone$`,
`^test_studio_recovery$`, `^test_mg4350_recovery_every_door$`.
**Planted faults** (patches in the closeout folder, not run without the owner's yes; each must fail a check): (a) an
unparsable draft is reported as `none`; (b) the report commits a version or writes a checkpoint; (c) the first-error rule takes
the last error; (d) an applied plan is reported as unsaved; (e) the window makes the report after the start checkpoint; (f) the
editor keeps the other branch's text after a switch.

## Phase 1: Tests first

- [ ] T001 [US1] [US2] Write `tests/core_standalone/broken_draft_reopen_check.cpp` on a `MemoryWorkspaceStore`: two versions,
  then a draft with an error on line 4 and one on line 9 (Broken, line 4, sentence names the version and holds no '/' or
  '\\'), one that compiles, a stored draft that is no draft bundle (Unreadable), a blank one and no checkpoint (None), the plan
  of the version (None, also after an edit by hand) and that plan with another tempo (Compiles). Around each report: the opened
  score is the accepted one, version count and latest checkpoint unchanged; once more on a read-only store.
- [ ] T002 [US1] Register it in `tests/workspace/CMakeLists.txt` as `backlog.cap_0229.ac03_broken_draft_reopens_as_draft`.
- [ ] T003 [US1] [US2] Write `tests/gui/test_mg1638_reopened_draft.cpp` (real song folder, offscreen): a broken draft gives one
  Warning notice, its text in the editor and the accepted music in the document; an unreadable draft gives one notice in a
  writable window and its bytes stay stored; an applied plan gives none; the notice ends with a newer version; a switch of
  branch shows that branch's draft and keeps both.

## Phase 2: The report (core)

- [ ] T004 [US1] Create `include/midigenesis/workspace/draft_reopen.h` and `src/workspace/draft_reopen.cpp` (data-model.md);
  read-only: no `commit`, `stage`, `checkpoint` or `restore` call.

## Phase 3: The studio

- [ ] T005 [US1] `src/gui/document.h` and `document.cpp`: take the report in `attachImpl` and `switchBranch` before
  `startOnShownBranch`; `reopenedDraft()` returns it while the version it names is shown.
- [ ] T006 [US1] `src/gui/mainwindow.h` and `mainwindow.cpp`: `announceReopenedDraft()` after an opening and after a switch;
  end the notice of a broken or compiling draft when `reopenedDraft()` is gone.
- [ ] T007 [US2] `src/gui/mainwindow.cpp` `switchBranchInteractive`: the editor gets the draft of the branch shown (FR-010).

- [ ] T010 [US1] After the outside converge of 2026-12-31, tests first in `tests/gui/test_mg1638_reopened_draft.cpp`: the notice of an
  unreadable draft goes with a switch and comes back with its branch until it is dismissed; the branch in front repeats nothing; a typed
  text in a read-only song is not called restored. Then `announceReopenedDraft`, `leaveUnreadableDraft` and `switchBranchInteractive` in
  `src/gui/mainwindow.cpp`.

- [ ] T011 [US1] After a69b's finding of 2026-12-31 (FR-011), tests first: `bothReportsOnTheSongFile` in `tests/gui/test_mg1638_reopened_draft.cpp`
  (the report and MG-1624's note on a real song file, sound and with damaged draft bytes) and two cases in the core check. Then
  `src/workspace/draft_reopen.cpp` and both callers in `src/gui/document.cpp`.

## Phase 4: Finish

- [ ] T008 Build, run the feature tests and the reruns; red on the test commit, green at the tip.
- [ ] T009 The new sentences and titles on the list for the owner's yes.

## Dependencies

T001..T003 before T004; T004 before T005; T005 before T006, T007 and T010; T008 and T009 last.

## Implementation strategy

Both stories ship together (AC-3 needs the label and the audible song).
