# Quickstart: Checks batch: UX inventory and capability (MG-844)

1. `cmake --preset windows-msvc` (the check sources are globbed).
2. Build: `cmake --build --preset windows-msvc-release --target mg_repo_check mg_studio_tests -j 8`.
3. Named tests: `ctest --preset windows-msvc-release -R "^(ux\.inventory_drift|ux\.capability_map|governance\.ia_catalogue|governance\.r6_repo_check_batch_parity)"` -> 4 tests pass.
4. Negative tests: `ctest --preset windows-msvc-release -R "_negative$" -R "ux\.|ia_catalogue"` pass.
5. Regenerate the UX inventory after an intended UI change:
   `cmake -DMODE=generate -DTOOL=build/windows-msvc/tests/Release/mg_studio_tests.exe -DPROGRAM=ux_inventory
   -DREPO_CHECK=build/windows-msvc/tools/repo_check/Release/mg_repo_check.exe -DROOT=. -DWORK=out/ux-inventory
   -P tests/repo_check/r6-268/ux_inventory_driver.cmake` (Qt bin on PATH).
6. Parity evidence: `.autonomy/evidence/MG-844/parity.md`; names diff: `.autonomy/evidence/MG-844/ctest-names.diff` (empty).
