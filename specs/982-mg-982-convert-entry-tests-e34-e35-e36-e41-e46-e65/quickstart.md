# Quickstart: verify MG-982

As MG-981 quickstart.md, with the six entries:

1. Build through the build token (slot rules), Release only.
2. Converted tests (each prints `r6_eNN: OK checks=<n>`, n not below its old count: e34 31, e35 26, e36 31, e41 23, e46
   32, e65 22): `ctest --preset agent-ninja-release -R "^research\.r6_e(34|35|36|41|46|65)$" -j 8 --timeout 900` through
   the token wrapper.
3. Kit checks: `governance.r7_residual_python`, `governance.r7_fixture_regeneration`,
   `governance.r7_recorded_inputs_no_peek`, `governance.r7_test_oracle_allowlist`, `governance.r7_tests_no_holdout_names`.
4. Mutation run with `specs/982-.../evidence/mutation-cases.txt` (expected `mutation run: OK cases=<n>`).
5. `map-lint` per entry; `props-snapshot` before and after and `props-compare` (only the declared FAIL expression).
6. Registration intact: `freeze --check` OK; no diff in `scripts/experiments/frozen.json`, the six analysis files, the E34
   corpus and the deviation-log registration rows.

Expected failure demonstrations: a planted unfuzzed E35 cell gives incomplete; a planted E46 report off by one median
changes the slope and fails the hand-written constant; a planted E34 capture byte change makes regeneration report
"different" with no counts.
