# Contract: MG-1028 checks

## tests/governance/r8/round_names.cmake (CTest governance.r8_repo_check_round_names)

```text
cmake -DROOT=<folder> -P tests/governance/r8/round_names.cmake
cmake -DSELF_TEST=ON -DWORK=<folder> -P tests/governance/r8/round_names.cmake
```
- Scans every file below ROOT (default the checker folder `tools/repo_check`).
- Defect when a file name matches `^(r[0-9]+_|round[0-9]+_)` (case-insensitive), when a line declares a namespace
  `r[0-9]+`, `r[0-9]+_[0-9]+` or `round[0-9]+` (plain or aliased), or when an `MG_REPO_CHECK(` first argument
  starts with `r[0-9]` or `round[0-9]`.
- Pass: prints `round names: OK files=<n>`; fail: one `round names: <path>[:<line>] <rule>` per defect, then
  FATAL_ERROR.
- Self-test: builds WORK/planted with (1) `round9_example.cpp` (file rule), (2) `x.h` with `namespace r6_999 {`
  (namespace rule), (3) `y.cpp` with `MG_REPO_CHECK(round9_x, ...` (registration rule) and (4) a clean file; runs the
  scan on each and requires 3 detected and the clean one passing; prints `round names self-test: OK (4 cases)`.
- CTest: `governance.r8_repo_check_round_names` (real tree) and `governance.r8_repo_check_round_names_selftest`.

## tests/governance/r8/repo_check_list.cmake (CTest governance.r8_repo_check_subcommands)

```text
cmake -DREPO_CHECK=<exe> -DEXPECTED=<file> -P tests/governance/r8/repo_check_list.cmake
cmake -DREPO_CHECK=<exe> -DEXPECTED=<file> -DSELF_TEST=ON -DWORK=<folder> -P tests/governance/r8/repo_check_list.cmake
```
- Runs `<exe> list`, takes the registered subcommand names, sorts them and compares with EXPECTED (comment lines
  skipped).
- Pass: `repo_check list: OK <n> subcommands`; fail: `repo_check list: MISSING <name>` / `EXTRA <name>` lines, then
  FATAL_ERROR.
- Self-test: a copy of EXPECTED with one planted name `zz-planted-missing` must report `MISSING zz-planted-missing`;
  a copy with one real name removed must report `EXTRA <name>`; prints `repo_check list self-test: OK (2 cases)`.
- CTest: `governance.r8_repo_check_subcommands` and `governance.r8_repo_check_subcommands_selftest`.

Both tests: LABELS `governance`, TIMEOUT 300, registered in `tests/repo_check/batches/r8-g7.cmake`.

## Unchanged public contract

Every subcommand name, argument, printed line and exit code of the renamed checks stays as in their earlier contracts
(MG-850, MG-851, MG-853, MG-854, MG-855, MG-858, MG-859, MG-862, MG-867).
