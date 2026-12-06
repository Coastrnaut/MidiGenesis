# Quickstart: Seam metrics (MG-756)

From the slot root (Developer environment via cmake/msvc_env.cmake):

1. Build: `cmake --build --preset agent-ninja-release`.
2. Named tests: `ctest --preset agent-ninja-release -R "^(core\.r6_seam_metrics|governance\.r6_seam_contract_frozen|cli\.r6_seam_metrics_in_analyze)"` -> 3/3 pass.
3. By hand: `build/windows-msvc-ninja/Release/bin/midigenesis analyze tests/fixtures/r6/main/songs/main-03.mgl --all`
   -> `metrics` holds the six `seam.*` ids and `seams.boundaries` has one entry per section start after the first.
4. Freeze: `cmake -DROOT=. -P tests/r6/seams/seam_contract_frozen.cmake` -> `r6_seam_contract_frozen: OK (48 self-test cases)`.
