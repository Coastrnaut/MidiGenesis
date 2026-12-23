# Specification Analysis Report: MG-1315

Artifacts: spec.md, plan.md, research.md, data-model.md, contracts/synced-open-notice.md, quickstart.md, tasks.md
(T001-T011), checklists requirements.md 16/16 and warning-frequency.md 24/24.

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| C1 | Coverage | MEDIUM | spec Story 1 scenario 8; tasks T005 | "A new studio session warns again" has no task step: T005 uses one tracker for the whole run. | T005: a fresh `SyncedOpenNotices` after A was warned gives 1 notice for A again. |
| C2 | Coverage | MEDIUM | spec scenario 6, FR-006; tasks T009 | The window test never opens a classic `.mgproj` from a synchronised folder; `openProject` also emits `projectOpened` (document.cpp:570), so the `attached()` check is the only thing keeping classic files out and it is untested in the window. | T009: save a classic `.mgproj` under the planted `OneDrive` folder, `openProject` it, no `location:` notice. |
| U1 | Underspecification | LOW | tasks T007 | `findChild<NotificationHub*>()` can be null (a window built without the studio shell in some tests). | T007: skip the post when there is no hub (the tracker still records the song, so nothing is posted twice later). |
| U2 | Underspecification | LOW | tasks T008 | How the hub finds the export action is not said. | T008: `w_->findChild<QAction*>("actionExportArchive")`, no new MainWindow accessor (keeps mainwindow.h hunks small). |
| U3 | Coverage | LOW | spec FR-006 (failed open) | No test plants a failed workspace attach. | Accept: `projectOpened` is emitted only after a successful attach (document.cpp:1161), a property of existing code; noted in research R4. No task added. |
| U4 | Coverage | LOW | spec Edge Case 6 (new-song wizard) | The wizard path is not tested separately. | Accept: it ends in the same `attachWorkspace` and `projectOpened` (quick_start_wizard.cpp:306, ai_new_song_window.cpp:115) that T009 drives directly. |

No duplication, no unresolved placeholders, no terminology drift ("song workspace", "synchronised folder", "network
share" used the same way in every file).

**Constitution alignment**: no issue. Detection and the once-rule are in mg_core (composer, shell) and Qt-free; only the
post and the action are in mg_gui; nothing is sent; nothing is stored.

## Coverage Summary

| Requirement | Has task? | Task IDs | Notes |
|-------------|-----------|----------|-------|
| FR-001 warn on open | yes | T004, T007, T005, T009 | |
| FR-002 once per song per session | yes | T004, T005, T009 | |
| FR-003 different song warns | yes | T005, T009 | |
| FR-004 guidance content | yes | T004, T005, T009 | |
| FR-005 one detection rule | yes | T002, T003, T005 | creation texts unchanged |
| FR-006 classic and failed opens | yes | T004, T005, T009 (after C2) | failed open by design (U3) |
| FR-007 no blocking, notice center | yes | T007, T008 | |
| FR-008 session only | yes | T004, T005 (after C1) | |
| FR-009 planted only | yes | T005, T009 | |
| SC-001..004 | yes | T005, T009 | |

**Unmapped tasks**: none (T001, T010, T011 are setup and run steps).

**Metrics**: 9 FR + 4 SC; 11 tasks; coverage 100%; ambiguity 0; duplication 0; critical 0.

## Next actions

C1, C2, U1 and U2 are fixed in tasks.md in the same commit as this report; U3 and U4 are accepted with the reasons
above. Ready for implement.
