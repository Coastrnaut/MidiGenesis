# MG-2628 test evidence (slot 6, branch feat/r7-g047-mgl)

Release build `agent-ninja-release`, through the test token:

`ctest --preset agent-ninja-release -R "^(backlog\.r8_355\.ac02|mgl\.r6_decompile_overlap_lossless|mgl\.decompile.*|cli\.mgl_decompile_overlap|cli\.mgl_import|cli\.mgl_plan_level_roundtrip|cli\.mgl_lint_summary_mg1723)$"`: all passed.
`governance.(interface_index|r6_test_honesty|cmake_script_policy|gate_core_step_dropped_list)`: passed (honesty entry decompile-pickup-mg2628 added).

- backlog.r8_355.ac02 (new): PICKUP 1/4 plan -> project and MIDI decompile give PICKUP, no GAP_ section, no METER 1/4, bars unshifted; recompile and decompile again equals the first decompile; 12 notes.
- mgl.r6_decompile_overlap_lossless (extended): midi-route step (7 tracks through MIDI, folded notes equal, planted lost and added note caught); pickup step (tempos, meters and notes equal after recompile).
- Planted faults caught: readPickup=false gives the MG-665 shape (GAP_1, METER 1/4, no PICKUP); a section in bar 0 and a chord in bar 0 keep the old mapping; a lost note and an added note are detected.
- Existing corpus round trips unchanged (planted fixture, P012, P025, x8, mg3764 cases in the same check). No golden file changed.
