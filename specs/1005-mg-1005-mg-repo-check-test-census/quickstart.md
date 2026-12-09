# Quickstart: MG-1005 test census

Prerequisites: a configured and built Release tree (`agent-ninja-release`), through the build token.

1. Self-test (planted cases): `build/windows-msvc-ninja/Release/mg_repo_check.exe test-census --self-test`
   Expect `test-census self-test: OK`.
2. Census of the build's own listing (no test executed):
   `ctest --preset agent-ninja-release --show-only=json-v1 > %TMP%/release.json`, then
   `mg_repo_check test-census --revision <sha> --list windows-msvc-ninja-release=windows=%TMP%/release.json --out %TMP%/census`
   Expect `test census: OK rows=<listing test count> configs=1`, `census.tsv` with that many data rows.
3. CTest: `ctest --preset agent-ninja-release -R "^governance\.r8_test_census" -j 4 --timeout 900`.
4. Unchanged neighbours: `ctest ... -R "^governance\.(r7_windows_only_labels|r6_test_honesty)"`.
See contracts/test-census-cli.md for arguments and exit codes.
