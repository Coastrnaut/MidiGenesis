# Quickstart: MG-1962

1. Build: `cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests midigenesis`
2. Test: `ctest --preset agent-ninja-release -R "^mgl\.lint_pickup$"` prints `lint_pickup_check: OK`.
3. By hand: a plan with `PICKUP 1/4` and `THEME M { PICKUP 1/4; MOTIF G4 C5 E5 G5 C6 }` played by a track:
   `midigenesis mgl validate plan.mgl --lint` reports `warnings=0`.
