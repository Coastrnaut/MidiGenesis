# Quickstart: MG-854 (R6-278)

1. `cmake --preset windows-msvc` then build windows-msvc-release (below-normal, -j 8).
2. `ctest --preset windows-msvc-release -N -R "^(governance\.research_register|governance\.source_register_duplicates|research\.review_gate|governance\.protocol|governance\.r6_repo_check_batch_parity)"` → Total Tests: 5.
3. Run them plus `governance.source_register_negative`, `research.review_gate_negative`, `governance.protocol_negative`:
   all pass.
4. `build/windows-msvc/tools/repo_check/Release/mg_repo_check source-register` prints `source register: 0 errors, W warnings`.
5. Compare `ctest -N` names before/after: `.autonomy/evidence/MG-854/ctest-names.diff` is empty.
