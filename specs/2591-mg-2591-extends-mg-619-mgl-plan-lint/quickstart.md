# Quickstart: MG-2591

Build (slot): `cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target midigenesis register_planner_check mgl_lint_purity_check r6_mcp_registers_bounds_check prompt_kit_plan_check`

Validate:
- `ctest --preset agent-ninja-release -R "^(core\.register_planner|cli\.mgl_registers.*|core\.mgl_lint_purity|unit\.mcp_mgl_registers_bounds|core\.prompt_kit_plan)$"`
- Expected: the per-section sums equal the song totals; the CLI prints `section` lines; lint purity OK; MCP output validates.
- Manual: `midigenesis mgl registers tests/fixtures/mgl/register_planner/crowded.mgl --seeds 1` shows `section INTRO/VERSE/CHORUS` lines.
