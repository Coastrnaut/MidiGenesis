# Quickstart (MG-1258)

Build (slot, build token, below normal): `cmake --build --preset agent-ninja-release -j 8`.

Run: `ctest --preset agent-ninja-release -R "^core\.mgl_validate_engine_preconditions$|^unit\.r6_mcp_validate_matches_cli$|mgl" -j 8 --timeout 900`

Expected: the engine-preconditions check prints `mgl_validate_engine_preconditions_check: OK` after checking that the
P019-style plan is refused with `mgl.compile.engine_failed` by checkPlan, by `midigenesis mgl validate` (exit 6) and by
MCP `mgl.lint`; that the widened plan and every guide example validate ok and compile strictly; and that the patch
overlap plan is refused with `mgl.patch.overlap`.
