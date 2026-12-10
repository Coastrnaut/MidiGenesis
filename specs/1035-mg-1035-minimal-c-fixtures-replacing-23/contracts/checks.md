# Contracts: MG-1035 checks and writer

## Writer `mg_core_tests r8_e07_fixture <out-dir> [--mutant lost-note] [--fault-after N]`
- Removes `<out-dir>` if present, writes the 26 files (binary), prints `r8_e07_fixture: OK <n> files <variant>`.
- Unknown mutant or bad option: exit 2, message `r8_e07_fixture: usage ...`, nothing written.
- Fault or write error: removes `<out-dir>`, prints `r8_e07_fixture: FAILED <reason>`, exit 1.

## `governance.r8_recorded_history` (`tests/governance/r8/recorded_history.cmake`)
- Inputs: `-DROOT=<repo> -DWORK=<dir> [-DREGISTRY=<json>] [-DCOMMIT=906c105f8]`.
- Pass: `recorded history: OK 23 archives` (exit 0). Defect lines `recorded history: <WORD> <entry> ...` then exit 1.
- No full history: `recorded history: SKIP history not available` (CTest skip).
- Self-test (`-DSELF_TEST=ON`): planted registry with one absent archive (`MISSING`) and one wrong sha256 (`HASH`)
  must fail with those words; prints `recorded history self-test: OK (2 cases)`.

## `research.r8_e07_native` (`tests/fixtures/native/e07_native.cmake`, MODE=base)
- Writes the base folder, compares every file's sha256 with `tests/r6/e07/recorded/manifest.json` and the manifest
  bytes with the tracked file, then runs `mg_core_tests r6_e07 ... --recorded <folder>`; pass = exit 0 and
  `r6_e07: OK` in its output.

## `research.r8_e07_native_mutant` (MODE=mutant)
- Writes the `lost-note` folder, runs E07 on it; pass = E07 exit != 0 AND a `FAIL E07-212` line AND no
  `.sha256.`/`.row`/`.count` failure (the hashes are consistent).

## `governance.r8_native_fixture_faults` (`faults.cmake`)
- Fault after 3 files -> writer exit != 0 and folder absent; base folder minus one blob -> E07 exit != 0; base folder
  run -> E07-227 and E07-240 pass lines present (status kept). Prints `native fixture faults: OK (3 cases)`.

## `governance.r8_e07_mutation_groups` (`mutation_groups.cmake`)
- Reads MG-978's `test_e07.mutation-cases.txt`; for each case collects the `--case-alias` names and the default case
  set; fails `MISSING <case> <file>` when a case file is absent in the native base folder; prints
  `e07 mutation groups: OK <g> groups, <c> cases`.
