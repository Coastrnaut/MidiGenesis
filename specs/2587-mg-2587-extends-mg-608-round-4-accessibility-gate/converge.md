# Outside converge: MG-2587

- date 2026-12-24
- commit fc642405e1
- batch batch-01
- outcome gaps (9)

The feature is not built at fc642405e1: no `announceTo`, no tests/gui/test_mg2587_a11y.cpp, no tests/gui/contrast_probe.h,
no `backlog.r8_314.*` registration (absent from tests/qt/CMakeLists.txt and from the gate's test list). The ledger shows
MG-2587 pending (feature-evidence.md:2615, "Backlog only"). All task boxes T001-T011 are `[ ]`. Some behaviour the spec
leans on already exists from earlier features and is noted per row.

| Item | (a) caller from entry point (file:line chain) | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 | not reached: start screen failed connection (src/gui/start_screen.cpp:243-251, :259-264) and hints (:292, :303) call `showAnnouncement` (:312-315), which only sets the label text; `composeOffline` (:278-287) only writes the status bar. No announcement is raised | none (backlog.r8_314.ac01 not registered); test_start_screen (tier_gate, Passed) checks the visible line only | visible texts exist ("AI could not be used; the studio continues offline.", "Composing offline."); not announced, not checked as announcements | yes |
| FR-002 | existing behaviour (MG-527/MG-3525): Enter activation in track panel (src/gui/editors.cpp:351), findings table (agent_findings_panel.cpp:68), AI activity tree (ai_activity_view.cpp:77-87) | backlog.mg_3525.ac02_enter_in_lists / test_enter_key (tier_gate, Passed) cover other views (instrument browser, panels tree, start screen, settings results, deaf list), not the five named views; no editor-open case for them | "press Enter to go to ..." accessible names; not checked for these views | yes (partial: untested for the five views) |
| FR-003 | existing product: spokenName (src/gui/accessible_naming.cpp:118-145; Unix combo branch :122-140, Windows via QAccessible) used by the naming scan | no test of the three stated drop-down cases (backlog.r8_314.ac03/ac06 missing); test_accessibility_review uses spokenName for combos generally | n/a | yes (untested cases) |
| FR-004 | existing product themes (MainWindow::applyTheme) | test_contrast_audit (tier_gate, Passed): QDialogButtonBox OK/Cancel/Close measured in light, dark, high-contrast, failing below 4.5:1 (tests/gui/test_contrast_audit.cpp:49, :178-202) | button texts measured; checked | no |
| FR-005 | n/a (test requirement): backlog.r8_314.ac01..ac07 do not exist | none | n/a | yes |
| FR-006 | n/a (test requirement): planted faults PF-1..PF-5 never run | none | n/a | yes |
| FR-007 | n/a (no provider path changed; nothing built) | test_start_screen (mock flow); tier_gate; Passed | n/a | no |
| SC-001 | as FR-001 | none | n/a | yes |
| SC-002 | as FR-002 | none for the five views | n/a | yes |
| SC-003 | as FR-003 | none | n/a | yes |
| SC-004 | as FR-004 | test_contrast_audit; tier_gate; Passed | n/a | no |
| SC-005 | as FR-005 (0 of 7 tests registered) | none | n/a | yes |

## Gaps

1. FR-001 / SC-001: start-screen announcements are never raised to assistive technology (product change missing). Task T012.
2. FR-002, FR-003, FR-006, SC-002, SC-003: the new test program is missing. Task T013.
3. FR-005, SC-005: none of backlog.r8_314.ac01..ac07 is registered. Task T014.

Tasks appended: Phase 8: Convergence, T012-T014. The missing announcement of the offline fallback touches the "always
announced, never silent" fallback promise (MG-585) for screen-reader users: the fallback is shown on screen, not spoken.
No money, lost work or notes.
