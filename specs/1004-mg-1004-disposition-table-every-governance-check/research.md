# Research: MG-1004

## R1 Test list source
- Decision: `ctest --show-only=json-v1` run by the driver in the configured build tree on every run; the check reads
  `tests[].name` and keeps names starting `governance.`; `kind`/`version` must say ctestInfo 1.x.
- Rationale: MG-1005's planned `test-census` reads the same json-v1 form, so the swap later changes only the producer
  (FR-004). No cached list (R8F03-AC04 spirit).
- Alternatives: parsing CTestTestfile.cmake (fragile); a committed list (stale by construction).

## R2 Table generation
- Decision: the agent writes the first table once from the registered tests: invariant from the MG_REPO_CHECK summary
  of the subcommand a test runs, else from the comment block above its add_test, else from its PASS_REGULAR_EXPRESSION;
  consumers `gate`, `ci` plus `label:<x>` for each CTest label; mutation group per the clarification rule; disposition
  `keep` by default, `undecided` where the protected thing is a document hash, path or text; every row reviewed in the
  commit diff. The generator is a one-off step, not committed tooling.
- Rationale: 318 rows by hand would be error-prone; deriving from registrations keeps rows traceable.
- Alternatives: committed generator (would be Python or more C++ for a one-time job; rejected).

## R3 Oracle negative configure
- Decision: a tiny CMake project (tests/governance/r8/oracle_project) that includes cmake/MidiGenesisOracles.cmake,
  defines a fake product library `mg_core` (INTERFACE), and plants four oracle targets: product link, product include
  folder (an `include/midigenesis` folder in the fixture), a source including a `src/` utility header, and one clean
  target. The driver configures it into the build tree, then runs cmake/OracleIndependence.cmake on the planted list
  (expects 3 defects naming each contaminated target) and on the clean list (expects 0), and on the repository's real
  list (0 defects).
- Rationale: reuses the existing guard (R8F03 "use existing native checks"); a real configure is the "negative
  configure result" evidence of AC05.
- Alternatives: compile-only check (does not exercise the registration helper).

## R4 Run-honesty rules
- Decision: case lines and the retry rule from the Clarifications; final-line check on the last non-empty line;
  `FAILED-CASE` for any `FAIL` case line.
- Rationale: matches the repository's driver convention (`-- ok`/`-- FAIL`, final `all N cases ok`).

## R5 Ordering with MG-1005
- Decision: implement now against MG-1005's planned contract (json-v1 list); record MG-1004 only after MG-1005 passes
  (the later-id ordering rule of MG-1001 refuses an earlier record).
