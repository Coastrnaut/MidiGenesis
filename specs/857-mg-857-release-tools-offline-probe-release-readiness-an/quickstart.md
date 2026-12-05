# Quickstart: MG-857

1. Build: `cmake --build --preset windows-msvc-release --target mg_repo_check`.
2. Readiness: `build/windows-msvc/Release/mg_repo_check.exe release-readiness verify` (from the repository root);
   regenerate the report with `... release-readiness write`; `git diff --stat docs/lab/engineering/release` shows nothing
   on an unchanged ledger.
3. Probe: `ctest --preset windows-msvc-release -R "^(governance\.offline_probe_(selftest|negative)|release\.offline_(pre_acceptance|smoke))$"`.
4. Named tests: `ctest --preset windows-msvc-release -R "^(governance\.offline_probe_selftest|release\.offline_pre_acceptance|governance\.release_readiness|governance\.r6_repo_check_batch_parity)"` (4 tests).
5. Regression runner (opt-in, builds everything): `cmake -P cmake/release_regression.cmake`; manifest in
   `.autonomy/evidence/MG-297/<run-id>/manifest.json`.
