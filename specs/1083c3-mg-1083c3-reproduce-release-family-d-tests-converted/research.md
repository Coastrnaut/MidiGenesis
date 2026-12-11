# Research: MG-1083c3

## R1 Oracle access
- Decision: run `python -I tests/r6/runner/oracle_evidence.py` once per test to get the launcher path, then run the
  old evidence.py as `python -I <launcher> <args> --root <root>` in the planted tmp folder (the old `p.run`).
- Rationale: identical oracle as before (export via MG_R7_ORACLE_RUNNER or the cached old revision); the CMake drivers
  already do this. Alternative (porting oracle_evidence's archive logic to C++) rejected: c5 owns that file.

## R2 Planted root
- Decision: hb::PipelineRoot with evidenceBuild on (E81, E82; E81, E82, E86 for release).
- Rationale: FR-006, the compiled port proven equivalent by MG-970/971. The old harness's Pipeline wrote the same tree.

## R3 Comparison transforms
- Decision: parse both reports; blank `run` (reproduce) or stdout `out` (release); drop `timing`; drop
  classes.excluded_keys and run_environment from the new report; blank the citation fields; then structural equality
  through the test-only canonical JSON form. Non-JSON is compared as bytes with CRLF folded.
- Rationale: the old norm() re-serialized with sorted keys, so key order was never compared; structural equality has
  the same strength.

## R4 Edit helpers
- Decision: JSON edits are written with hb::pyDumps (sorted keys, indent 2); test_reproduce.edit_json wrote insertion
  order without a newline. Both tools read the same edited file in each run, and reproduce compares parsed values, so
  the byte form of a planted edit is not compared. Declared in the assertion map.

## R5 Bytecode residue
- Decision: before every mg_evidence pass remove `__pycache__` folders under the planted scripts/ (old drop_bytecode).

## R6 Mutation proof
- Decision: a CMake mutation runner (evidence/mutation-run.cmake) copies the oracle export, applies one textual change
  to its scripts/experiments/evidence.py per mutant, and runs old and new for each test with MG_R7_ORACLE_RUNNER
  pointed at the copy. The tracks label checks have no oracle counterpart, so three paired expected-value mutants are
  applied by hand: the same change of one expected label, cause or exit in a scratch copy of reproduce_check.py and in
  repro_harness.cpp (in-tree edit, incremental rebuild of mg_core_tests through the build token, run, restore by
  `git checkout` of that one file); both must fail the same check.
- Rationale: proves both harnesses detect the same discrepancies without adding a test-only switch to the harness.
- Alternatives: a `--mutant` option in the harness (rejected: test-only behaviour in the product of the conversion).
