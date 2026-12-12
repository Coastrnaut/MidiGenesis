# Contract: map check and invariant tests

## Map check
`cmake -DREPO=<root> -DBUILD_DIR=<build tree> -DCTEST=<ctest exe> [-DMAP=<tsv>] [-DCROSSWALK=<tsv>] [-DTESTS_FILE=<names>] -P tests/evidence/entries/minv/invariant_map.cmake`
- TESTS_FILE (self-test only): a file of test names, one per line, used instead of querying ctest.
- Each problem: `invariant_map: FAIL <entry> <field>: <detail>`; success:
  `r8_invariant_map: OK <n> rows, <e> entries; native-new <a>, retained <b>, harness <c>, pending <d>` and one line
  `invariant_map: not yet retirable: <entries>`.

## Invariant tests (mg_core_tests programs)
`mg_core_tests r8_inv_<name> --evidence <mg_evidence> --src <root> --work <dir> [--mutate <name>]`
- Prints `r8_inv_<name>: OK` when every check passes; `FAIL <id>: ...` lines otherwise (mgh::Report).

| CTest | Program | Pass rule |
|---|---|---|
| evidence.r8_invariant_map | invariant_map.cmake | `r8_invariant_map: OK` |
| evidence.r8_invariant_map_selftest | invariant_map_selftest.cmake | `r8_invariant_map_selftest: OK` |
| evidence.r8_inv_step_loops | r8_inv_step_loops | `r8_inv_step_loops: OK` |
| evidence.r8_inv_pair_fields | r8_inv_pair_fields | `r8_inv_pair_fields: OK` |
| evidence.r8_inv_by_construction | r8_inv_by_construction | `r8_inv_by_construction: OK` |
| evidence.r8_inv_*_mutant | same with --mutate | WILL_FAIL |
