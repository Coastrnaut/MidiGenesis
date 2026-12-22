# Specification Analysis Report: MG-4049

Read-only analysis of spec.md, plan.md and tasks.md (2026-12-22, slot 7, at 072554fce7 plus the spec commits).

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| U1 | Underspecification | MEDIUM | tasks T009 | The read-only store the check opens holds a Qt SQL connection, which belongs to the thread that made it | In T009 create, use and destroy the store inside the worker task; only the problem list crosses threads |
| U2 | Underspecification | MEDIUM | tasks T012; mainwindow.cpp:175 | The workspace is attached in the window's constructor; the notice hub (studio_shell.cpp:436) may not exist yet then | T012 posts the notice once the hub exists (queued to the event loop, or at the end of construction); the status line can be set at once |
| U3 | Underspecification | LOW | tasks T013 | `history(branch, 1000)` bounds the walk; a song whose 1000 newest versions are all damaged opens nothing | Accept: name it in the refusal ("no readable version among the newest 1000") |
| I1 | Inconsistency | LOW | spec FR-007 vs research R5 | The recovery-question reopen runs the check a second time | Accept (rare path, read-only); recorded in research R5 |
| C1 | Coverage | LOW | spec Edge Cases (cancel) | No test slot for a cancel during the check | Accept: the cancel rule is unchanged (phases before SessionStart); the check writes nothing |

**Coverage table (FR/SC/AC → where met):**

| Key | Has task? | Task IDs | Met by (file or test) |
|-----|-----------|----------|------------------------|
| FR-001 check before anything is stored | yes | T009, T010 | src/gui/document.cpp `checkSongFile`, called before the writable open |
| FR-002 store nothing, read-only, name problem and 3 ways on | yes | T010, T012 | attachImpl branch to forceReadOnly; `MainWindow::announceSongDamage`; ac01 |
| FR-003 edit refused with the reason | yes | T011 | `damageRefusal` in `commitEdit`; ac01 asserts ws.health.corrupt |
| FR-004 bytes identical | yes | T003, T005 | ac01, ac02 byte compare |
| FR-005 damaged newest read-only | yes | T013, T014 | `DocumentBridge::attachNewestIntact`; ac02 |
| FR-006 intact as before | yes | T006, T015 | ac03 |
| FR-007 off the window thread, writable only after clean | yes | T009, T015 | worker task + `checkedOffWindowThread`; ac03 |
| FR-008 person's-way test + planted fault | yes | T002-T007, T016 | tests/gui/test_mg4049_damaged_song_guard.cpp; T016 |
| SC-001 | yes | T003, T004 | ac01 |
| SC-002 | yes | T005 | ac02 |
| SC-003 | yes | T006 | ac03 |
| AC-1 (ledger) | yes | T003, T004, T009-T012, T016 | as FR-001..FR-004 |
| AC-2 (ledger) | yes | T005, T013, T014 | as FR-005 |
| AC-3 (ledger) | yes | T006, T015 | as FR-006, FR-007 |

**Constitution alignment**: no issue. The new bridge function is Qt-free and refuses a writable service; the studio stops storing into a damaged song and names why (no silent outcome).

**Unmapped tasks**: none (T001 confirms the fault; T017 is the build and run, held until the lead assigns a build).

**Metrics**: requirements 8 FR + 3 SC + 3 AC; tasks 17; coverage 100%; ambiguity 0; duplication 0; critical 0; medium 2 (U1, U2: to be met inside T009 and T012).

**Next actions**: no critical issue; proceed to /speckit-implement and meet U1 and U2 inside T009 and T012.
