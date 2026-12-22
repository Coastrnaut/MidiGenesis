# Quickstart: MG-1971

Build: `... cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests`
Test: `ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(mgl\.integer_param_fraction_(paths|audit)|core\.r6_mgl_version_corpus)$"`
Expected: both cases print OK; the audit prints 0 unlisted suspects.
