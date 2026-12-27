# Quickstart: MG-2384

1. Build: `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release --target mg_core_tests`
2. Run: `ctest --preset agent-ninja-release -R "^backlog\.r8_111\." --output-on-failure`
   Expected: `mg2384_motif_aliases ac01: OK ...` (17 builders aliased, all registered, unknown word refused) and
   `mg2384_motif_aliases ac02: OK ...` (reference results, 50-seed identities, lock-aware results).
3. Catalogue unchanged: `ctest --preset agent-ninja-release -R "test_catalog|motif_transforms"` still passes.
4. Planted faults (see tasks.md): an alias to an unregistered id fails ac01; retrograde without the lock guard fails ac02.
