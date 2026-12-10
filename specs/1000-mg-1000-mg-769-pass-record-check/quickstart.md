# Quickstart: MG-1000

From the slot root, through the token wrappers (CLAUDE.md slot rules):
1. Configure (new check files are globbed): `cmake --preset windows-msvc-ninja`.
2. Build: `cmake --build --preset agent-ninja-release --target mg_repo_check -j 8`.
3. Test: `ctest --preset agent-ninja-release -R "^governance\.r8_(freeze_pass|authority_matrix)" -j 4 --timeout 900`
   -> 4 tests pass.
4. By hand: `build/windows-msvc-ninja/Release/mg_repo_check freeze-pass` prints `freeze pass: OK (MG-769 pass, 9/9 ...)`;
   `mg_repo_check authority-matrix --phase before-x06` lists rc1 rules as applies and after-x06 rules as not yet.
