# Research: MG-970 harness conversion (bundle, clean room, self-check, reproduce)

## R1 Subject of the converted tests
- Decision: the converted programs run the `mg_evidence` executable (bundle write/verify/compare, selfcheck, cleanroom,
  reproduce) as a subprocess; they never call evidence.py.
- Rationale: the plan entry says "after their subjects moved to mg_evidence"; evidence.py becomes a thin wrapper in
  MG-964, which tests that wrapper itself. The old Python harness (calling evidence.py) is the old side of the mutation
  run, so verdict equivalence is shown on the same inputs.
- Alternatives: calling evidence.py from C++ (T4 form) keeps testing the Python code that MG-965 removes; rejected.

## R2 Runner and registration
- Decision: programs on the `mg_core_tests` runner via MG-966's `mg_r7_converted_test(... RUNNER mg_core_tests ...)`;
  `add_test`/`set_tests_properties` text kept in tests/r6/experiments.cmake inside the same `Python3_FOUND` block.
- Rationale: three-runner rule (tests/CMakeLists.txt); same file and guard keep listing and skip behaviour (T2).
  experiments.cmake is included from tests/governance/CMakeLists.txt before the runners are finalised at the end of
  tests/CMakeLists.txt, so mg_test_program calls there are linked (implement confirms in mg_finalize_test_runners).
- Alternatives: standalone executables per test (breaks the runner rule); cmake -P scripts (cannot read zips or run
  detached processes cleanly).

## R3 Planted pipeline root without pipeline_plant.py
- Decision: hb_pipeline_root copies the selected entries of tests/r6/pipeline/orchestrator/fixtures/entries.md and
  the matching fixture analyses, copies the slot binaries to bin/release, writes the planted evidence-build record and
  registry, runs `mg_evidence freeze write --root` (setup), and commits the root in a scratch git when asked.
- Rationale: same layout as today; entry hashes come from the freeze writer only as setup; no expected value is read
  from it (T1).
- Alternatives: committing frozen planted roots as fixtures (they embed binaries and would go stale on every build).

## R4 Zip inspection
- Decision: test-only reader of the zip central directory and local headers for stored entries (hb_zip), checked
  against the old assertions (sorted names, 1980-01-01 00:00:00, method 0, mode 0100644, UTF-8 flag 0x800).
- Rationale: the canonical assertions inspect zip metadata; the product's zip code must not be the oracle.

## R5 Constants read from evidence.py in process
- Decision: VOLATILE_KEYS, the ISO timestamp pattern and the absolute-path pattern used by the volatile-split test are
  copied as hand-written constants (std::regex with the same patterns), `equivalent` map rows.
- Rationale: clarification 3; reading them from the subject would be a round trip.

## R6 Counting rule and maps
- Decision: the spec's grep rule gives the declared minimum per file (100 sites); implement recounts on main after the
  last merge and declares max(recount, inventory). Loop sites map to one row each with the loop's cases listed.

## R7 Mutation cases
- Decision: per area one case file: baseline = unmutated planted inputs; mutations = every planted case of the old
  file plus one inverted condition per assertion group. Each mutation must reach both sides without editing tracked
  files: (a) through an input both sides take (an argument, an environment entry, a planted folder); (b) where the old
  harness reads a committed fixture at a fixed relative path, the case mirrors the needed subtree (the old harness,
  its fixtures, scripts/experiments) into the case's WORK folder with the same relative layout, mutates the mirrored
  copy and points the new side at the same mirrored copy; (c) a subject-verdict inversion uses a stand-in subject
  (a test-only program printing a wrong verdict) given to the new side by `--mg-evidence` and to the old side through
  the mirrored scripts/experiments/evidence.py replaced by a stand-in script.
- Rationale: MG-966 FR-007 and clarification 2 (no edits of tracked files; both sides must fail every mutation).
- Alternatives: new-side-only mutations (do not show the old harness also fails, so equivalence is unproven).

## R8 Fixture immutability
- Decision: sha256 of golden-manifest.json, compare-golden.json, planted-report.json and every file of fixture-run/
  recorded before the first change and after the last; equal lists are part of the evidence.
