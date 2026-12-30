# Quickstart: MG-2468 validation

Build (agent slot, through the token): `--target mg_core_tests mg_studio_tests`.

Run: `ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(core\.guided_mode|core\.guided_edit|core\.mode_transition_matrix|backlog\.r8_195\.ac0[1-4]|gui\.approval_inbox\..*|gui\.menu_letters_free|governance\.(interface_index|r6_test_honesty))$"` (Qt tests with QT_QPA_PLATFORM=offscreen).

Expected: every test passes; each planted fault listed in tasks.md makes its test fail; the main token and target head are unchanged across ingestion, analysis and edit; zero provider calls (mock candidates only).

Result (2026-12-30): gate run 20261230T071838Z at 28eb1d3d34, test-product.log: 14 of 14 tests of this regex Passed (core.guided_mode, core.guided_edit, core.mode_transition_matrix, backlog.r8_195.ac01 to ac04, four gui.approval_inbox tests, gui.menu_letters_free, governance.interface_index, governance.r6_test_honesty). The planted faults were not part of this run.
