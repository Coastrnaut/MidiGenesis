# Quickstart: MG-1976

Build `mg_core_tests` (agent-ninja-release, -j 5, build token).
Test: `ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(mgl\.lint_engine_limits_in_context|core\.mgl_lint(_engine_preconditions)?|cli\.mgl_lint_engine_cells)$"`
Manual: `midigenesis mgl validate --lint tests/fixtures/mgl/mg1976/short_section.mgl` names the section length and the needed bars.
