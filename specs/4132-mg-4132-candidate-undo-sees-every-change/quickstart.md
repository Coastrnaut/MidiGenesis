# Quickstart: MG-4132

Build (slot root): `cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=6 -P cmake/build_token.cmake -- cmake --build --preset
agent-ninja-release -j 5 --target mg_core_tests mg_studio_tests`

Run: `ctest --test-dir build/windows-msvc-ninja -C Release -R "^(core\.candidate_records|core\.candidate_flow|test_candidate_every_change_gui|test_candidate_flow_gui|(core|cli\.studio)\.chart_patch)" -j 8`
(the GUI tests run offscreen).

Expected: all pass. With planted fault P1 the per-kind Undo cases fail; with P2 the Apply reason case fails; with P4
the record text golden fails (research.md R5).
