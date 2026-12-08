# Data model: MG-970

- **ConvertedTest**: ctest name; program (runner `mg_core_tests`) and mode argument; subject (`mg_evidence`
  subcommand); allow-lists (includes: tests/harness/*, tests/r6/hb/*; links: none beyond mg_test_harness); fixtures;
  old harness path; T2 properties copied from main (LABELS governance, TIMEOUT 900, PASS_REGULAR_EXPRESSION
  `r6_<name>: OK`, no RUN_SERIAL, Python3_FOUND guard).
- **PlantedPipelineRoot**: scratch folder; entries (subset of E81..E87); deps; bin/release copies; evidence-build record;
  registry; frozen.json; optional git. Lifecycle: create -> (freeze) -> (commit) -> used by subprocess runs -> removed.
- **EvidenceRun**: argv, exit code, stdout, stderr, parsed JSON document or none.
- **AssertionMapRow** (HA format): old file, old line, old message/condition, new id (`<AREA>-NNN`, unique per file),
  kind exact|equivalent with difference.
- **MutationCase** (HA format): id, kind baseline|mutation, old command (python -I old harness), new command (runner
  program), pass conditions; verdict pass|fail|not_run per side.
- **FixtureHashList**: path, sha256 before, sha256 after.

Validation: map rows >= inventory per file; every new id appears once in the program source; every mutation case
fails on both sides; fixture hashes equal.
