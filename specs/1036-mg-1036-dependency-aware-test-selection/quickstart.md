# Quickstart: MG-1036

1. Build mg_repo_check (agent-ninja-release, through the build token).
2. Self-test: `ctest --preset agent-ninja-release -R "^governance\.r8_test_select"` (through the test token);
   expect both pass.
3. Dry selection on the slot: `cmake -DSOURCE=. -DBUILD_DIR=build/windows-msvc-ninja -DCONFIG=Release
   -DOUT=$TEMP/sel -DREPO_CHECK=build/windows-msvc-ninja/Release/mg_repo_check.exe -DDRY_RUN=ON
   -P cmake/test_select.cmake`; read `$TEMP/sel/selection.txt` (verdict and reasons).
4. Real run (drop DRY_RUN) only through the test token; the aggregate line must say pass.
