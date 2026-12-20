# Quickstart: MG-1438

1. Build mg_core_tests and the GUI test target of the panel.
2. `ctest --preset agent-ninja-release -R "^(backlog\.cap_0125\.ac01_inspect_energy_section|core\.energy_curve)$"`.
3. `QT_QPA_PLATFORM=offscreen ctest -R energy_curve_panel` (the panel shows the inspection of the selected section).
