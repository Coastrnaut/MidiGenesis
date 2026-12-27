# Quickstart: MG-2584

Build through the token: `--target mg_core_tests mg_studio_tests`.
Run (offscreen): `ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(core\.shell_layout|core\.shell_levels|backlog\.r8_311\.ac0[1-5]|gui\.studio_pages\..*|gui\.menu_letters_free|test_studio_pages|test_panels_tab)$"`.
Expected: all pass; each planted fault in tasks.md fails its test.
