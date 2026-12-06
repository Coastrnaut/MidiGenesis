# Quickstart: tool contract audit (MG-692)

From the slot root after a Release build (`agent-ninja-release`):

1. `build/windows-msvc-ninja/Release/midigenesis_ws.exe studio toolsafety audit --json` (Qt bin folder on PATH): exit 0, `result.pass` true, 20 roles.
2. `ctest --preset agent-ninja-release -R "^(core\.r6_tool_contract_audit|cli\.r6_toolsafety_audit|governance\.r6_role_subset_census)"`: 3/3 pass.
3. Drift: change one byte of `tests/cli/studio/toolsafety/census.golden.json`, rerun `governance.r6_role_subset_census`: it fails with the first differing line and the update command; restore the file.
4. Planted defects are covered by `core.r6_tool_contract_audit` (open nested object, unbounded string, missing required, mutating role entry, 21 tools, unknown tool).
