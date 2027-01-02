# Tasks: MG-2587 Round 4 accessibility additions

**Input**: spec.md, plan.md, research.md, contracts/tests.md
**Tests**: required (ledger tests backlog.r8_314.ac01..ac07)

**CTest regex**: `^(backlog\.r8_314\.ac0[1-7]|backlog\.mg_3525\.ac02_enter_in_lists|test_accessible_alerts|test_start_screen|test_contrast_audit)$`

**Planted faults** (each must fail its named test, then be reverted or kept as an in-test negative case):
- PF-1 (temporary): remove the `announceTo` call from `StartScreenDialog::showAnnouncement` (MG-608 as passed) -> backlog.r8_314.ac01 fails.
- PF-2 (temporary): pass Polite in the failed-connection branch -> ac01 fails (Assertive expected).
- PF-3 (in-test): a view subclass that swallows Return/Enter (the DeafList pattern of tests/gui/test_enter_key.cpp:153-168) is not counted as activating -> the helper returns false for it (ac02/ac05).
- PF-4 (in-test): a drop-down with only a current text and no name or label is reported unnamed (ac03/ac06).
- PF-5 (in-test): a planted palette giving Cancel 1.49:1 is reported with the button's text "Cancel" (ac04/ac07).

## Phase 1: Setup

- [x] T001 Read src/gui/start_screen.h/.cpp (showAnnouncement 311, failed branches 243-251 and 259-264, composeOffline ~280-292), src/gui/accessible_alerts.h/.cpp (post 20-39), src/gui/accessible_naming.h/.cpp (spokenName 120-145, the scan), the five MAC-RUN-011 call sites (editors.cpp:346, agent_findings_panel.cpp:70, ai_activity_view.cpp:87, mgl_editor.cpp:235, role_task_cards_panel.cpp:74), tests/gui/test_enter_key.cpp, tests/gui/test_contrast_audit.cpp (renderedTextContrast 56, rendered slot 152-205) and tests/gui/test_start_screen.cpp (MockFlow 82)

## Phase 2: Foundational

- [x] T002 Extract `announceTo(QWidget* source, const QString& text, AlertLevel level)` from `AlertCenter::post` into src/gui/accessible_alerts.h/.cpp (declare in the header; `post` calls it; no behaviour change)
- [x] T003 [P] Move `renderedTextContrast` (and its helpers) from tests/gui/test_contrast_audit.cpp into a new header tests/gui/contrast_probe.h (inline functions); test_contrast_audit.cpp includes it, behaviour unchanged

## Phase 3: User Story 1 - start-screen fallback announced (P1)

- [x] T004 [US1] In src/gui/start_screen.h/.cpp give `showAnnouncement` a parameter `AlertLevel level = AlertLevel::Polite` and call `announceTo(announcement_, text, level)` after `setText`; pass `AlertLevel::Assertive` at the two failed-connection calls (lines 248 and 261); in `composeOffline` (lines 278-287) add `w_->alertCenter()->post(AlertKind::Provider, text, AlertLevel::Polite)` after `statusBar()->showMessage(text)`; keep focus code unchanged
- [x] T005 [US1] Create tests/gui/test_mg2587_a11y.cpp with slot `startScreenAnnounces`: a StartScreenDialog with a MockFlow (as in tests/gui/test_start_screen.cpp) that returns Failed; `QAccessible::installUpdateHandler` collecting announcement events while `QAccessible::setActive(true)`; expect one Assertive event whose text equals the `startAnnouncement` label text, focus on the offline choice; a second failed attempt with the same reason gives a second Assertive event; then Compose offline gives one Polite event from the studio window whose text equals the status-bar message; with the handler removed and QAccessible inactive, no event; the mock is labelled MOCK and contacts nothing

## Phase 4: User Story 2 - Enter in the five named views (P2)

- [x] T006 [US2] Add slot `enterInNamedViews` to tests/gui/test_mg2587_a11y.cpp: build each of the five views (TrackPanel, the agent findings table, the AI activity tree, the MGL diagnostics list, the role task cards list) with one current row, as their panels construct them; for Return and Qt::Key_Enter with KeypadModifier count `activated(QModelIndex)` = 1; where the view is editable open `edit(currentIndex())`, press Return, expect 0 activations; PF-3 view returns false from the same helper

## Phase 5: User Story 3 - drop-down names (P3)

- [x] T007 [P] [US3] Add slot `comboNames` to tests/gui/test_mg2587_a11y.cpp: three QComboBox in one QDialog: accessibleName "Key tonic" with current text "C" -> `spokenName` "Key tonic"; buddy QLabel "&Tempo" only -> "Tempo"; neither (current text "D") -> empty, and `namingDefects(&dialog)` (src/gui/accessible_naming.h:45) lists exactly that one (PF-4)

## Phase 6: User Story 4 - dialog button contrast (P3)

- [x] T008 [P] [US4] Add slot `dialogButtonsContrast` to tests/gui/test_mg2587_a11y.cpp: a QDialogButtonBox with OK, Cancel, Close, measured with `renderedTextContrast` (tests/gui/contrast_probe.h) under light, dark and high-contrast themes the way the audit sets them; every button >= 4.5:1; then a planted palette where Cancel's text colour gives 1.49:1 is reported with "Cancel" in the failure row (PF-5)

## Phase 7: Registration and polish

- [x] T009 Register in tests/qt/CMakeLists.txt beside backlog.mg_3525 (line 947), with a `# MG-2587` comment: backlog.r8_314.ac01 (startScreenAnnounces), ac02 and ac05 (enterInNamedViews), ac03 and ac06 (comboNames), ac04 and ac07 (dialogButtonsContrast), each `COMMAND mg_studio_tests test_mg2587_a11y <slot>`, TIMEOUT 300, RESOURCE_LOCK qt-offscreen and the offscreen ENVIRONMENT
- [x] T010 (decision 494: planted runs not made) Run the CTest regex through the test token; then PF-1 and PF-2 one at a time, record the failures, revert
- [x] T011 Post the new test names to docs/lab/macos.md only if the lead asks (the macOS run of ac02/ac03 comes from macos-ci); no other docs change

## Dependencies

T001 -> T002 -> T004 -> T005; T003 -> T008; T006, T007 after T001; T009 after T005-T008; T010 last.

## Parallel

T003 beside T002; T007 and T008 beside T006 (same new file: write them in one sitting, or one after the other).

## Strategy

MVP = US1 (the only product change). Commit after T005, after T008, after T009, after T010.

## Phase 8: Convergence

- [x] T012 Raise start-screen announcements to assistive technology: `announceTo` in src/gui/accessible_alerts.h/.cpp, `StartScreenDialog::showAnnouncement` (src/gui/start_screen.cpp:312) calls it (Assertive at the failed-connection calls :248 and :261, Polite otherwise), and `composeOffline` (:278-287) posts its status-bar text to the studio window's alert centre (Polite); nothing does this at fc642405e1 (T002, T004), per FR-001, SC-001 (missing)
- [x] T013 Create tests/gui/test_mg2587_a11y.cpp with the slots startScreenAnnounces, enterInNamedViews (the five named views, Return and keypad Enter, 0 with an editor open), comboNames (three drop-down cases) and dialogButtonsContrast (OK/Cancel/Close in three themes, planted 1.49:1 Cancel named), and tests/gui/contrast_probe.h (T003, T005-T008), per FR-002, FR-003, FR-006, SC-002, SC-003 (missing)
- [x] T014 (decision 494: planted runs not made) Register backlog.r8_314.ac01..ac07 in tests/qt/CMakeLists.txt (T009) and run the planted faults PF-1..PF-5 (T010), per FR-005, FR-006, SC-005 (missing)
