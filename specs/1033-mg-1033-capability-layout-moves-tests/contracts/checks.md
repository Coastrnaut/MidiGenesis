# Contract: MG-1033 check

## tests/governance/r8/test_paths.cmake (CTest governance.r8_test_paths, governance.r8_test_paths_selftest)

```text
cmake -DROOT=<repo> [-DMAP=<tsv>] -P tests/governance/r8/test_paths.cmake
cmake -DSELF_TEST=ON -DWORK=<folder> -P tests/governance/r8/test_paths.cmake
```
- MAP default `tests/governance/r8/test-moves.tsv`, rows `old<TAB>new<TAB>capability`, `#` comments.
- Scans text files under `cmake/`, `tools/`, `tests/`, `scripts/`, `.github/`, `src/` and every `CMakeLists.txt`,
  pruning `.git`, `.claude`, `build`, `node_modules`, root `out`, `r6-holdout*` (any case); the map file itself is skipped.
- Reference: `tests/<old-tail>` or `<old-tail>` after `}/` (for example `${CMAKE_CURRENT_SOURCE_DIR}/r6/multikey`),
  followed by `/`, end of line or a character that cannot continue a path.
- Fail: `test paths: STALE <file>:<line> <old>`; `test paths: MISSING <new> (move <old>)` when a new folder is absent;
  `test paths: PRESENT <old>` when an old folder still exists.
- Pass: `test paths: OK <m> moves, <f> files scanned`.
- Self-test: planted tree with a clean move (pass), a stale reference (fail), a relative stale reference (fail), a
  fixture folder with the same tail (pass), a missing new folder (fail), an old folder still present (fail); prints `test paths self-test: OK (6 cases)`.

Both: LABELS governance, TIMEOUT 300, registered in `tests/repo_check/batches/r8-g8.cmake`, judged by pass pattern.

## Unchanged contract
Every CTest name, label and property (except the moved file's own path in arguments) unchanged.
