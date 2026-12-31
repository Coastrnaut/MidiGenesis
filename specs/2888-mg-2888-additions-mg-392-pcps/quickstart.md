# Quickstart (MG-2888)

1. Build `mg_qt_tests` and `mg_core_tests`.
2. `ctest -R "mg2888|layered_roll|timeline|branch_switch|shell_presentation|active_track|panels_tab"`, Qt offscreen: the example with edit, undo, redo and Delete, and the neighbours.
3. With the planted fault (a patch outside the repository) `test_mg2888_range_keeps_selection` is red; without it, green.
