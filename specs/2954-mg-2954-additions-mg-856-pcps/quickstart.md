# Quickstart: MG-2954

From a built tree: `ctest --preset agent-ninja-release -R "^(governance\.(qt_attribution|r6_install_without_python)|build\.package_check_loader_status|backlog\.cap_0270\.ac05_packaged_start_smoke|backlog\.cap_0271\.ac02_licence_register_primary_sources)$"`

Expected: 5 tests, all passed. By name, outside the gate: `-R "^governance\.(sbom|distribution)$"`, 2 tests.
