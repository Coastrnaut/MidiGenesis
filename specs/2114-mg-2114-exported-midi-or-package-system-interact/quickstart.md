# Quickstart: MG-2114

1. Build mg_core_tests (agent preset, build token).
2. `ctest --preset agent-ninja-release -R "^backlog\.cap_0499a\.ac01_concurrent_exports_do_not_overwrite$|^backlog\.mg3524\.|^core\.r6_studio_(export_manifest|album)$"`
3. Expected: `export_concurrency_check: OK`; existing export tests unchanged.
