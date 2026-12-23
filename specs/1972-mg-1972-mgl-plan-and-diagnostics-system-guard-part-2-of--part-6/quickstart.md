# Quickstart: MG-1972

Build `mg_core_tests` and `midigenesis` (agent-ninja-release, -j 5, through the build token).
Test: `ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(mgl\.register_warning|core\.mgl_lint(_engine_preconditions)?|cli\.mgl_lint.*|core\.r6_mgl_version_corpus)$"`
Manual: `midigenesis mgl validate tests/fixtures/mgl/mg1972/narrow_lead.mgl` prints the warning and exits 0.
