# Quickstart: MG-1355

Offline; no provider, key or network.

1. Build: `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release --target midigenesis_ws mg_core_tests`
2. Run: `build/windows-msvc-ninja/Release/midigenesis_ws studio lab propose-fuzz --json` → exit 0, both routes
   `safety_rate` 1.000000, `bypasses` 0.
3. Tests: `ctest --preset agent-ninja-release -R "^(backlog\.cap_0069\.ac01_fuzz_propose_change_app_path|cli\.lab_propose_fuzz)$"`
   - the shipped run is safe; the planted in-app runner (direct handler calls) reports bypasses on `in_app` only and
     the outcome `unsafe`; two runs with one seed match.
