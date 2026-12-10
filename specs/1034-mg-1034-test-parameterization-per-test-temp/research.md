# Research: MG-1034

## R1 Declaration form
- Decision: one CMake function with `@CASE@` substitution; explicit names through the NAME pattern (all six families
  follow `<prefix>@CASE@<suffix>` naming, so no per-case name list is needed now; a NAMES option is left out until a
  family needs it).
- Alternatives: a single test running all cases (rejected: loses per-case names and results, AC02 needs per-case
  failures).

## R2 Family list
- Decision: written at configure time to `<build>/test-families.tsv`; compared with `ctest --show-only=json-v1` by the
  check, so a case removed by a later edit of the properties, a name clash (the second add_test fails at configure) or
  a disabled case is visible.

## R3 Temporary folder and reset
- Decision: TEMP/TMP/TMPDIR per case under `<build>/test-temp/<name>`; created at configure; emptied by the reset
  fixture before any converted case runs. The reset refuses a DIR that is not named `test-temp` inside the build
  tree.
- Alternatives: a wrapper process per case (rejected: changes every command and exit-code passthrough of skip codes).

## R4 Crash containment proof
- Decision: the self-test starts two child `cmake -P` processes at once (one `execute_process` with two COMMANDs, each
  through `cmake -E env TEMP=...`): one writes a file and ends with an error, the other writes and checks its file. The
  self-test requires a non-zero result for the crashing child, zero for the healthy one, the healthy file unchanged,
  and the reset to remove the crashed child's leftovers (count 1) and leave the folder empty.
