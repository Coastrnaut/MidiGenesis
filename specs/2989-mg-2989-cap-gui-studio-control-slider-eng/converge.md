# Outside converge: MG-2989 (control sliders snap to engine steps and show the reachable range)
Date: 2026-12-24. Commit: fc642405e1 (gate 2, MG-1807 run 20261224T082002Z). Batch: batch-02 (outside reader, decision 446, dialogue A, A3; group-brief 5b).
Outcome: gaps (12)
The feature is not built: the wizard's Complexity and Creativity sliders are still plain 0..100 sliders (MG-2791), with no snap, no stop names, no range and no Qt-free step function, and neither named test (backlog.cap_2989.*) is registered. Only the unchanged engine rule (FR-006 at 50/50) and the unchanged menus (FR-009) hold through existing tests.
| Item | (a) Caller from a product entry point | (b) Gate test (labels, result) | (c) Promise texts, checked by | Gap |
|---|---|---|---|---|
| FR-001 | None. Studio window new-song action src/gui/mainwindow.cpp:1169 opens CompositionWizard; creativity_ is setRange(0,100) with no snap (src/gui/panels.cpp:91-96); no snapCreativity in src/. | None (backlog.cap_2989.* not registered) | None | yes |
| FR-002 | None. Only the tooltip "30 or less: ... 70 or more: ..." (panels.cpp:95); no "Restate", "As planned", "Free lead" labels. | None | Tooltip words checked loosely by test_wizard_dials (tests/gui/test_wizard_dials.cpp:86, contains "restate"); stop names not present | yes |
| FR-003 | None. complexity_ setRange(0,100), no step or snap (panels.cpp:85-90). | None | None | yes |
| FR-004 | None. No wizardDialSteps range function in include/midigenesis/ai/ai.h or src/ai/ai.cpp. | None | None | yes |
| FR-005 | None. No range label; applyPrompt sets raw values (panels.cpp:188-189). | None | None | yes |
| FR-006 | Met by existing code: CompositionWizard::request (panels.cpp:209) -> ai::applyWizardDials (src/ai/ai.cpp:1422) unchanged; MainWindow::composeFromWizard mainwindow.cpp:2157. No snapped values exist yet to compare. | test_wizard_dials and backlog.r8_518.ac01 (tier_gate, Passed): test_wizard_dials.cpp:59 (50/50 byte-identical), :81-82 | None | no |
| FR-007 | None (no shared Qt-free function). | None | None | yes |
| FR-008 | None (no checkWizardDialState). | None | None | yes |
| FR-009 | Met: no menu or shortcut change; no provider call in the wizard path. | gui.menu_letters_free (tier_gate, Passed) | None | no |
| SC-001 | None | None | None | yes |
| SC-002 | None | None | None | yes |
| SC-003 | Partial: 50/50 byte identity holds today (test_wizard_dials.cpp:59); the per-stop comparison needs the snap. | test_wizard_dials (Passed) for 50/50 only | None | yes |
| SC-004 | None (no planted-state check). | None | None | yes |
## Gaps
- FR-001: Creativity does not rest on 30, 50, 70.
- FR-002: no stop names beside the slider or in its description.
- FR-003: Complexity has no step of 5 and no snap.
- FR-004: no reachable range computed.
- FR-005: no range shown, not recomputed, moves not stated.
- FR-007: no shared Qt-free step function.
- FR-008: no checker of planted slider states.
- SC-001: no 101-value check.
- SC-002: no three-energy-set check.
- SC-003: per-stop request equality not tested.
- SC-004: no planted states rejected.
- Test: backlog.cap_2989.ac01_dial_steps and backlog.cap_2989.ac01_wizard_sliders not registered, not in the gate.
