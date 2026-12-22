# Quickstart: MG-1970

Build: `... cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests midigenesis`
Test: `ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(mgl\.name_validation|core\.r6_mgl_(version_corpus|migration_registry))$"`
Manual: `midigenesis mgl validate tests/fixtures/mgl/mg1970/zwsp_title.mgl` prints a warning `mgl.name.invisible_code_point`
naming U+200B; committing the same plan to a workspace song is refused with `ws.plan.name` and the revision is unchanged.
