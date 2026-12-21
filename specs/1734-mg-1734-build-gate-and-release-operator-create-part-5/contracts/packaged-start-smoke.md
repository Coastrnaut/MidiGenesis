# Contract: CTest backlog.cap_0270.ac05_packaged_start_smoke

Command: `cmake -DMG_ROOT=<repo> -DMG_TOOL=<mg_repo_check> -DMG_STANDIN=<mg_package_standin> -DMG_WORK=<dir>
-P tests/repo_check/drivers/cap0270-packaged-start-smoke.cmake`

- Pass: last line `packaged start smoke: OK`, exit 0.
- Fail: one `FAIL: <reason>` line per problem, then FATAL_ERROR (non-zero exit), no OK line.
- Writes only under `<dir>`; starts only the stand-in; no network.
- Stand-in option: `MG_STANDIN_FAIL_CODE=<decimal>` changes the exit code used for the program named by
  `MG_STANDIN_FAIL` (default 3, unchanged behaviour otherwise).
