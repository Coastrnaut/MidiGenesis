# Tasks: See the diverse candidate archive in the studio and open each member as a draft (MG-3853)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/archive-view.md
**Tests**: requested by the acceptance (core check and GUI slot).

## Phase 1: Setup

- [X] T001 Read the browser's existing archive slot and keys in tests/gui/test_candidate_browser_panel.cpp and src/gui/candidate_browser_panel.cpp (no change; the MG-1456 table stays as it is)

## Phase 2: Foundational (library helpers and shared fixture)

- [X] T002 Add `ArchiveViewRow`, `describeDiverseArchive` and `openArchiveMember` to include/midigenesis/orchestration/candidate_archive.h (fields as data-model.md: place 1-based for members, 0 for left-out; reason "similar" | "not_draft" | "content"; errors `archive.member`, `archive.moved`)
- [X] T003 Implement them in src/orchestration/candidates/candidate_archive.cpp (rows in input order; highest similarity = largest of the member's row excluding itself, absent with one member; texts in words with three decimals; open re-reads the branch and compares the head revision and content hash)
- [X] T004 Create the shared fixture tests/core_standalone/candidate_archive_fixture.h: base song, `line(seed)`, `storeLine(...)`, and `storeNotDraftRecord(song, ids, fromRecord)` writing a copy of a record with candidateBranch "main" and a new task id (patch blob, record blob, candidate.stored event in one write transaction)
- [X] T005 Write tests/core_standalone/candidate_archive_view_check.cpp: 6 lines (A, A', B, B', C, D) plus the not_draft record: 4 kept, 2 similar naming places 1 and 2, 1 not_draft; texts name reasons and codes; highest similarity equals the matrix; single-member "none"; openArchiveMember for each member returns its branch and revision; moved branch refused `archive.moved`; a left-out record refused `archive.member`; event count unchanged; planted fault (a row list with a left-out shown as kept) detected; register `core.candidate_archive_view` in tests/core/CMakeLists.txt (PASS_REGULAR_EXPRESSION "candidate_archive_view_check: OK")

## Phase 3: User Story 1 - See which candidates are really different (P1)

**Independent test**: the GUI slot lists 7 rows (4 kept, 3 left out) with their codes after Choose unlike candidates.

- [X] T006 [US1] In src/gui/candidate_browser_panel.{h,cpp} add "Choose unlike candidates (Alt+I)" (candidateBrowserChooseUnlike), "Similarity limit (Alt+Y):" spin box (candidateBrowserUnlikeLimit, 0.00-1.00 step 0.05, default 0.80) and the table candidateBrowserUnlike (Place, Candidate, Branch, Similarity, Reason) filled from describeDiverseArchive over the shown rows' record hashes; status texts as the contract; refusal shows message and code and keeps the table; the status names how many shown rows were read (the list it was chosen from); a test entry `chooseUnlike(double limit)` and row accessors

## Phase 4: User Story 2 - Open a member as its own draft (P1)

**Independent test**: Open as draft emits the member's branch; a moved branch is refused with `archive.moved`; no event written.

- [X] T007 [US2] In src/gui/candidate_browser_panel.{h,cpp} add "Open as draft (Alt+W)" (candidateBrowserOpenDraft), disabled for left-out rows with the tooltip "Only kept members open as a draft"; it calls openArchiveMember and emits `draftOpenRequested(branch)`
- [X] T008 [US2] Forward the signal in src/gui/compare_dock.{h,cpp} and connect it in src/gui/studio_shell.cpp to `MainWindow::switchBranchInteractive(branch)`

## Phase 5: User Story 3 - Keyboard and assistive technology (P2)

- [X] T009 [US3] Add the slot `unlikeArchive` to tests/gui/test_candidate_browser_panel.cpp using the shared fixture: rows and codes, highest similarity text, limit 1.0 leaves out only the exact copy, Open as draft emits each member's branch, moved branch refused with the code, left-out row disables the button, keys Alt+I / Alt+Y / Alt+W work and clash with no other mnemonic in the panel, accessible names non-empty, a refused choice (limit 1.5 through chooseUnlike) shows `(archive.options)` and keeps the table, event count unchanged; register `gui.candidate_browser.unlike_archive` in tests/qt/CMakeLists.txt (offscreen, timeout)

## Phase 6: Polish

- [ ] T010 Add capability rows for the four controls in tools/repo_check/data/ux/capability-map.md and run `mg_repo_check ux-capability|ia-catalogue|panel-reference`
- [ ] T011 Add sorted rows for the new tests to tests/governance/gate_core_step/core-step-dropped-tests.tsv where the gate's core filter drops them, and the honesty entry for core.candidate_archive_view in tests/r6/end_user_paths/honesty-reasons.json; check with `mg_repo_check test-honesty`
- [ ] T012 Write specs/3853-mg-3853-mg-2012-candidate-archive-view/evidence/results.md (tests run, results, planted faults, goldens unchanged; a refused branch switch uses the existing MG-382 status)

## Dependencies

T002-T003 → T005, T006 → T007 → T008 → T009 → T010-T012. T004 [P] with T002. The MG-1456 archive slot stays unchanged.

## Implementation strategy

MVP: Phase 2 and US1 (the view). Then US2 (opening) and US3 (keys and evidence).
