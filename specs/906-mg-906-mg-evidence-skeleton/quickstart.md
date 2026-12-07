# Quickstart: mg_evidence skeleton (MG-906)

From the slot root, with the agent Ninja build:

1. Build: `cmake --build --preset agent-ninja-release --target mg_evidence` (through the build token wrapper).
2. `build/windows-msvc-ninja/Release/mg_evidence.exe --help --json` lists `canon` (and later commands); run twice and
   compare bytes.
3. `mg_evidence canon tests/evidence/skeleton/input/floats.json --form pretty` equals
   tests/evidence/skeleton/expected/floats.pretty.json.
4. `ctest --preset agent-ninja-release -R "^(evidence\.r7_skeleton|governance\.r7_evidence_no_qt)$"` passes 2/2.

## Evidence notes (implement, 2026-12-07, slot-6 agent-ninja-release)

- `evidence.r7_skeleton` and `governance.r7_evidence_no_qt` pass; `governance.r6_tooling_portable` (with its selftest)
  passes; `governance.r6_test_honesty` passes with the reviewed entry `evidence-r7-scripts` in
  tests/r6/end_user_paths/honesty-reasons.json.
- First runs found two test-script defects, fixed before recording: the shared `expect` macro passed its condition to
  `if()` as one string (every check failed), now evaluated with `cmake_language(EVAL)`; and the no_qt regexes used `\(`
  inside quoted CMake strings (now literal brackets and `string(FIND)`).
- Condition 9 does not apply to MG-906: the skeleton reads no studio output.
