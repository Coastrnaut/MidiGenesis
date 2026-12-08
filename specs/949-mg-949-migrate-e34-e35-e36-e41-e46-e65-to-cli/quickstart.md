# Quickstart: MG-949 validation

From the slot root, after the Release agent build (see CLAUDE.md slot rules):

1. `cmake --preset windows-msvc-ninja` (after the CMake changes), then the agent build through the build token.
2. Equivalence and old tests (test token):
   `ctest --test-dir build/windows-msvc-ninja -C Release -R "^(evidence\.r7_oracle_m8|research\.r7_equiv_e(34|35|36|41|46|65)(_failing_verdict)?|research\.r6_e(34|35|36|41|46|65))$" -j 8 --timeout 1200`
   Expected: every test passes; each `_failing_verdict` passes because it is WILL_FAIL.
3. `python -I scripts/experiments/freeze.py --check` prints `frozen: OK`.
4. `build/windows-msvc-ninja/Release/mg_evidence.exe entry describe --entry E34 --json` lists the constants.
5. Read docs/lab/engineering/rounds/round7/equivalence/e34.md ... e65.md: zero `different` fields.
