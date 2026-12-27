# Contract: Edit-page contrast walk (backlog.r8_287.ac01)

- Test: `mg_studio_tests test_edit_contrast_walk editTextContrast`. Studio shell, Professional level, two-track fixture song in a temporary folder, Edit page (Ctrl+2).
- For each theme (light, dark, high-contrast, set through `MainWindow::applyTheme`) and each text scale (default, largest), the walk collects WalkRows (data-model.md).
- Pass: every non-exempt row reaches its target, and each theme has at least one row (the walk is not empty).
- Failure output: one line per failing row, `theme scale object fg bg ratio target`. No "compliant" wording.
- Planted fault: slot `plantedLowContrastFails` adds a QLabel with `color:#777; background:#888` to the Edit page and expects the walk to report it by object name. With the palette-only audit (MG-540 behaviour) this label is not found and the slot fails.
