# Quickstart: MG-2628

Build: `cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target midigenesis mg_core_tests`

Test: `ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(backlog\.r8_355\.ac02|mgl\.r6_decompile_overlap_lossless|mgl\.decompile|cli\.mgl_decompile_overlap|cli\.mgl_import|cli\.mgl_plan_level_roundtrip|cli\.mgl_lint_summary_mg1723)$"`

Expected: all pass. By hand: compile a plan with `PICKUP 1/4` and bar-0 notes to a project, `mgl decompile` it, see a
`PICKUP 1/4` line and no `GAP_1` (contracts/decompile-pickup.md).
