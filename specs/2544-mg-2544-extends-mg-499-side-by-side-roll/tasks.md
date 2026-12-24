# Tasks: MG-2544 Find a passage version by section

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/section-versions.md
**Tests**: required (ledger test backlog.r8_271.ac01)

**CTest regex**: `^(backlog\.r8_271\.ac01|test_side_by_side_panel|test_review_hub)$`

**Planted faults** (temporary, one at a time; each must fail backlog.r8_271.ac01, then be reverted):
- PF-1 (FR-001): MG-499 as passed: no section choice and no list (the test cannot find `sectionVersionsSection`).
- PF-2 (FR-002): the bar-range test skipped (the crossing version is listed under "chorus").
- PF-3 (FR-002): the non-empty diff test skipped (the empty version is listed).
- PF-4 (FR-003): `olderBase` always false (the older-version note is missing).
- PF-5 (FR-004): the base taken from the current head instead of `forkedFrom` (the base roll's song differs from the fork point's song).
- PF-6 (FR-005): showing a row calls `song.restore` or `fork` on the draft line (the byte comparison of branches fails).

**Song kinds and edit path**: song workspace only; no edit path (no `roll::applyEdit`, no `StudioDocument::apply`, no workspace commit; both rolls keep the read-only sink). Classic `.mgproj`: no panel, unchanged.

## Phase 1: Setup

- [ ] T001 Read src/gui/side_by_side_panel.h (23-70) and .cpp (75-135: showCandidate, showSongs, present), src/gui/compare_dock.cpp:68-73, include/midigenesis/workspace/service.h:273-276 (branches, snapshot, snapshotAt), include/midigenesis/workspace/store.h:50-72 and 453-460 (BranchRecord, RevisionRecord, StoreTransaction::insertBranch), include/midigenesis/pianoroll/proposal.h:26-51 (ProposalEntry, diffProposal), include/midigenesis/core/time.h:82 (barToTick), include/midigenesis/workspace/workbench_bridge.h:54-73 (saveCandidate, candidateEnvelope), tests/core_standalone/session_mode_fixture.h (modeSong sections: intro bars 0-3, verse 4-11, chorus 12-19) and tests/gui/test_side_by_side_panel.cpp

## Phase 2: Foundational

- [ ] T002 In src/gui/side_by_side_panel.h/.cpp add `struct SectionVersion { QString branch, revision, baseRevision, reason; bool olderBase = false; }` and `Result<std::vector<SectionVersion>> sectionVersions(ws::WorkspaceService& song, const std::string& sectionLabel)` with the data-model rules verbatim: "kind Draft; not archived; head and forkedFrom set and different; head author starts with `agent:`; non-empty note diff; every change starts inside the section's bars of the base song; order by head `sequence`". Bars: `[base.timeMap.barToTick(s.startBar), base.timeMap.barToTick(s.startBar + s.bars))` for the base song's section with that label (no such section: skip). For a Changed entry test both `before.start` and `after.start`. `olderBase`: `snapshotAt(forkedFrom).branch.head != forkedFrom`. A read error on one branch skips that branch (the list never fails as a whole); errors only for `song.branches()` itself

## Phase 3: User Story 1 - see the versions of the chorus (P1)

- [ ] T003 [US1] In the panel constructor add, between the labels and the rolls, a `QComboBox` (objectName `sectionVersionsSection`, accessible name "Section") and a `QListWidget` (objectName `sectionVersionsList`, accessible name "Stored versions of this section"); new public `void refreshSections()` fills the combo with the section labels of the main branch head (`BranchKind::Main`) in song order, and is called from the constructor; combo `currentIndexChanged` fills the list from `sectionVersions`: row text = reason + (olderBase ? " (made on an older version of the song)" : ""), row data = index into a kept `std::vector<SectionVersion>`; no rows: one disabled row "No stored versions for this section."
- [ ] T004 [US1] Connect `QListWidget::itemActivated` (Return, double-click) to new public `bool showSectionVersion(const SectionVersion& v)`: `snapshotAt(v.baseRevision)` and `snapshotAt(v.revision)`; on error set the status as `showCandidate` does and return false; else `present(base.score, version.score, tr("Base: version %1").arg(v.baseRevision), tr("Candidate: %1%2").arg(v.reason, older suffix))`, then `record_.clear()`, `promote_->setEnabled(false)` and status "Read only. Approve this version from the proposals list." (FR-007). Arrow keys only move the current row
- [ ] T005 [US1] Add slot `sectionVersions` to tests/gui/test_side_by_side_panel.cpp: `ws::MemoryWorkspaceStore`, `ws::IdGenerator`, `WorkspaceService::create`, `DocumentBridge::attach`, `person.edit(mgtest::modeSong(), "seed")`; make drafts with `ws::saveCandidate(song, head, "part", ws::candidateEnvelope(head.envelope, edited, what).take(), "part", what)` as in SC-001: 3 shifting one bass note's pitch inside bars 12-19 (reasons "Bass bars 13-20, seed 1..3"), 1 changing one note in bar 11 and one in bar 12 (crossing), 1 equal to the head (empty); then one person edit on main outside both sections (bar 0-3), so those drafts get `olderBase`; then 2 drafts on the new head inside bars 4-11 ("Lead bars 5-12, seed 1..2", no older note); one archived agent draft inserted through `store.write()->insertBranch` with `archived = true` (chorus change; never listed). No provider and no mock model is involved. Record `toJson` bytes of every branch head and the branch list. The combo and list have the accessible names "Section" and "Stored versions of this section" (FR-008). Select "chorus": 3 rows in stored order, each with the older note; "verse": 2 rows without it; never the crossing, empty or archived draft; "intro": the empty row. Focus the list, Down then Return: candidate roll song equals the draft head's song, base roll song equals the `forkedFrom` song; Promote disabled; status text as in T004. Afterwards the branch list and every head's bytes are unchanged (SC-002)
- [ ] T006 [US1] Register in tests/qt/CMakeLists.txt beside backlog.r8_269.ac01 (line 853): `add_test(NAME backlog.r8_271.ac01 COMMAND mg_studio_tests test_side_by_side_panel sectionVersions)` with `RESOURCE_LOCK qt-offscreen TIMEOUT 300` and the offscreen ENVIRONMENT line, comment `# MG-2544 (R8-271): stored passage versions by section in the side-by-side roll.`

## Phase 4: Polish

- [ ] T007 Run the CTest regex through the test token; apply PF-1..PF-6 one at a time, record each failure, revert

## Dependencies

T001 -> T002 -> T003 -> T004 -> T006 -> T007; T005 needs T002-T004 to compile.

## Parallel

T005 can be drafted beside T003-T004 (different file).

## Strategy

One story; commit after T002, T004, T006 and T007. Split line if long (spec Clarifications Q3): T002 with a pure check is one part, T003-T006 the other.

## Phase 5: Convergence

- [ ] T008 Implement the section-version listing rule `sectionVersions` in src/gui/side_by_side_panel.h/.cpp (agent drafts only, not archived, fork point known, non-empty diff, every change inside the base song's section bars, stored order, olderBase) as T002 describes; nothing exists in the code at fc642405e1, per FR-002, FR-003, SC-001 (missing)
- [ ] T009 Add the "Section" combo and "Stored versions of this section" list to the side-by-side panel, open rows by Return or double-click into the candidate roll beside the fork-point base, keep Promote off with the status "Read only. Approve this version from the proposals list.", and show "No stored versions for this section." when empty, as T003-T004 describe, per FR-001, FR-004, FR-005, FR-007, FR-008 (missing)
- [ ] T010 Write the `sectionVersions` slot in tests/gui/test_side_by_side_panel.cpp and register `backlog.r8_271.ac01` in tests/qt/CMakeLists.txt (T005-T006), then apply PF-1..PF-6 one at a time (T007), per FR-006, SC-002, SC-003 (missing)
