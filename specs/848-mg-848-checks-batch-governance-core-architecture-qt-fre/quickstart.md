# Quickstart: MG-848 (R6-272)

1. `cmake --preset windows-msvc` then build `windows-msvc-release` (below-normal, `-j 8`).
2. Run the batch: `ctest --preset windows-msvc-release -R "^governance\.(architecture|qt_free_core|qt_forward_decl|workspace_access|accessibility_claims|provider_privacy|threat_model)" -j 8`
   (15 tests) plus `governance.r6_repo_check_batch_parity` and `governance.r6_repo_check_helpers`.
3. Direct runs: `build/windows-msvc/bin/Release/mg_repo_check.exe architecture --root .` (and the other six names);
   `--self-test` runs the planted cases; `--plant out/x` writes them.
4. Expected: every test passes; `ctest -N` lists the same 1328 names as before; the parity record shows equal verdicts.
