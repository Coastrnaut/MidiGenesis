# Quickstart: MG-836

1. `cmake --preset windows-msvc`
2. `cmake --build --preset windows-msvc-release --target mg_repo_check -j 8`
3. `ctest --preset windows-msvc-release -R "^(governance\.active_scope|governance\.edit_paths|docs\.artwork|governance\.r6_repo_check_helpers|governance\.r6_repo_check_batch_parity)"` → Total Tests 5 (with `-N`), all pass.
4. `ctest --preset windows-msvc-release -R "_negative$" -R "active_scope|edit_paths"` → the planted cases pass.
5. Compare `ctest --preset windows-msvc-release -N` names with main: only the two new names are added (`.autonomy/evidence/MG-836/ctest-names.diff`).
6. Read `.autonomy/evidence/MG-836/parity.md`: every case equal.
