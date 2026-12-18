# Feature Specification: experiment.py row helpers move behind the review server (MG-3696, slice 1)

**Feature Branch**: `feat/mg-3696-thin-experiment`

**Created**: 2026-12-18

**Status**: Draft

**Input**: Ledger MG-3696, rescoped as slice 1 of the four-way split the lead approved under cycle-time rule 7 (main
2b9a70d16). The other slices are separate ids:
- MG-3697: the runner loop `run()`;
- MG-3698: the morph_stdio schemas and argument checks;
- MG-3699: the four review modules.

Slice 1 moves the pure row helpers of `scripts/experiments/review/experiment.py` into Qt-free C++ behind the review server. Every name stays importable from experiment.py as a thin wrapper. Outputs must be byte-identical on planted inputs, and no Music-lane number may move.

## Why the work was split

- The full MG-3696 scope (experiment.py, morph_stdio.py and the review modules behind them) is several days of work.
- Twelve review test files and arm.py import about 30 experiment.py names. Some of them swap in test doubles for `ex.subprocess`, `ex.q` and `Pressure.busy`. Each name must therefore stay importable and behave the same.
- Music runs morphs and experiments through these scripts every night.

## Clarifications

### Session 2026-12-18

- Q: How is the old Python's behaviour kept for comparison once it is removed? → A: Before the swap, a one-time
  recorder runs the old helpers on the planted cases and writes their answers as JSON text, with insertion order kept,
  to a committed fixture. That fixture names the base revision. The new path is checked against it by an automated test.
- Q: How is the whole-run byte identity (FR-006) checked? → A: Once, by hand. A planted funk-002 dev-fixture run is
  made before and after the swap on the same binaries, in the same folder. Both result.json and stdout are compared
  with only the FR-006 time and identity fields masked. Both digests are recorded in tasks.md. The automated suite checks the
  helpers themselves (FR-005), and the existing experiment tests cover the run.
- Q: How do answers keep Python's key order when the C++ JSON object is a sorted map? → A: The server writes each
  helper answer as JSON text in the old insertion order, and the wrapper parses it with json.loads, which keeps the
  text's order.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Pure row helpers run in C++ (Priority: P1)

A maintainer reads experiment.py and sees one-line wrappers where the row bookkeeping used to be. The bookkeeping covers choice ordering, observed flags, branch conditions, ranking, progress counts, group checks and results, and the 10A comparison records. A Music or research run that goes through experiment.py gets exactly the same bytes as before.

**Why this priority**: These helpers start no processes, read no clock and touch no files, so equivalence can be shown exactly. They are the first part of experiment.py that can move without changing the runner.

**Independent Test**: Planted inputs go through each helper, once in the old Python and once in the new path. The answers are recorded side by side in a committed fixture and compared byte for byte, as JSON text with insertion order kept. test_experiment.py, card_test.py and the other review tests pass unedited.

**Acceptance Scenarios**:

1. **Given** the planted rows of each helper, including the error cases, **When** the new wrappers run, **Then** every answer is byte-identical to the recorded old answer. Each error case raises the same exception type with the same message.
2. **Given** the review tests that import these names, **When** they run against the new experiment.py, **Then** they pass with no edit.
3. **Given** a planted experiment run on the funk-002 dev fixture, **When** it runs before and after the change, **Then** its result.json and stdout are byte-identical, apart from the time and identity fields listed in FR-006.

### Edge Cases

- **Python equality and truth.** Python treats 1, 1.0 and true as equal, and treats 0, 0.0, "", [], {} and null as false. The C++ follows Python's rules wherever the old code compared or tested values, for example the `terms` equality in `record` and the truthiness of `strict`, `dual`, `contacts` and `lost`.
- **Identity checks.** `comparable is True` and `hard_gate is True` accept only the JSON value true. They do not accept 1.
- **Number types.** An integer minus an integer stays an integer, and any float makes the result a float. Floats print in Python's shortest round-trip form.
- **Key order.** Python dicts keep insertion order, and results are printed with `json.dumps` without sorting. Each answer therefore keeps the old code's key order, including the per-member map in `group_results`, which follows the members list.
- **Bad input.** A missing key raises KeyError naming the key, as Python's subscript does. A failed `require` raises ValueError with the old message, word for word.
- **Copied sub-objects.** A sub-object copied unchanged from an input (`delta`, a base's `role`) is written in sorted key
  order. Every producer already writes these sorted (chart before midi; canonical files), so the bytes match.
- **Out of scope.** TypeError paths (unhashable or incomparable values) are not reproduced. No producer creates them,
  and they are listed as a limit of this slice.
- **Server failure.** If the review server is missing or stops, the wrapper raises the same RuntimeError that review_evidence already raises ("mg_evidence not found" or "review-serve stopped"). It never falls back to the old Python.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: These experiment.py helpers MUST compute in C++ behind the existing `mg_evidence review-serve` process:
  routes, observed, conditions, choose, account, check_groups, group_results, record, link_records, key_status,
  term_values, term_points and bundle_fields. Each MUST stay importable from experiment.py under its old name and
  signature.
- **FR-002**: Each wrapper MUST give the old return type: set for observed and bundle_fields, tuple for conditions and
  choose, list or dict elsewhere. Values MUST be equal, and dict key order MUST match the old code's insertion order.
- **FR-003**: Error behaviour MUST match. Every `require` failure raises ValueError with the same message, and a
  missing key raises KeyError with that key.
- **FR-004**: `routes` MUST return the caller's own choice objects in the old order (round, then id). Callers keep
  their object identity.
- **FR-005**: Equivalence MUST be recorded before the old Python is removed. The old functions' answers on planted
  inputs are written to a committed fixture, and a test checks the new path against it byte for byte. Each answer is
  stored as `json.dumps` text with insertion order kept. A set becomes a sorted list, a tuple a list, and an exception
  {"raises": TYPE, "message": str(error)}. The planted cases cover:
  - every helper's normal path;
  - alias rows;
  - pending, failed and invalid priors;
  - tied sort keys;
  - every require failure: bad or duplicate ids, bad rounds, bad branches, bad groups, inconsistent progress;
  - a missing key.
- **FR-006**: A planted experiment run on a dev fixture MUST give byte-identical result.json and stdout before and
  after the change. There are two kinds of exception, and both are listed by name in the check:
  - the time fields that already differ between runs:
    - the clock readings: `seconds`, `elapsed`, `elapsed_seconds`, `elapsed_with_inspection`, `budget_seconds`,
      `checkpoint_seconds`, `cpu_seconds`, `cpu_seconds_process`, `first_gain_seconds`, `time_to_stop_seconds`,
      `verified_seconds`, `finished_seconds` and `wall_seconds`, and the receipt's `started_ns` and `started_utc`
      (MG-3650);
    - the checkpoint files (`checkpoint-N.json`), written by the clock;
    - `capacity_waits`, which depends on machine load;
    - `bytes`, `peak` and `peak_scratch_estimate`, folder sizes that count the text of those times.
    Musical durations such as `attack_seconds` are compared, not masked.
  - the run's identity, which any edit to the package's files or any new run changes:
    - the package digest `build` (build.json lists each package file's sha256, so experiment.py's entry changes);
    - the digests built on it: `manifest`, `manifest_sha256`, `context_digest`, the work folder `key`, and the
      `proof` path;
    - the random `run_id` and `attempt`, and the `work/<build>/<run>` folder names built from them;
    - the MG-3650 receipt's own `sha256` and its report copy's `sha256`, which digest the times and the package
      hashes above.
  Every other byte matches, including review_evidence.py's sha256 in `rule_hashes`. That file is unchanged, and the
  package is checked out with the repository's own line endings.
- **FR-007**: The C++ MUST be Qt-free and MUST sort with `std::stable_sort`, so equal keys keep their input order as
  Python's sort does.
- **FR-008**: These stay in Python in this slice: scaffold and step_edits, edit_fields, category, expand and the
  runner. They are listed in "Kept in Python" with their reason and the slice that takes them.

### Key Entities

- **Row**: one choice's record in a run, the dict the runner builds per choice id (state, scores, delta, strict and
  related fields).
- **Planted case**: one helper call with its inputs and the old answer, kept in the equivalence fixture.

### Kept in Python

| Path | Reason | Slice |
|------|--------|-------|
| scaffold, step_edits, scaffold_main | Verification calls `run()`; note reading runs midi-export and chart-extract processes | MG-3697 |
| edit_fields | Uses review_queue.signature, a review module | MG-3699 |
| category | One line that returns a review_evidence constant | stays |
| expand | Reads pinned edit files through review_queue.binding | MG-3697 |
| run and its process, clock and file helpers | Runner loop | MG-3697 |

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the planted helper cases give byte-identical answers, including the error cases.
- **SC-002**: test_experiment, card_test and every core.experiment_* test pass with zero test edits.
- **SC-003**: The planted dev-fixture experiment run is byte-identical before and after, apart from the listed time
  fields.
- **SC-004**: The moved helpers take at least 140 lines out of experiment.py, and the file shrinks by at least 90
  lines net (the wrappers keep the old docstrings). The first estimate, 150, was revised at implement time to the
  measured result: 145 lines removed, 53 added.
- **SC-005**: No Music-lane number moves. The planted run of SC-003 stands for Music's nightly path.

## Assumptions

- `mg_evidence review-serve` is already started once per Python process by review_evidence (MG-3618). Calling it per
  helper costs one pipe round trip, not a process start.
- The equivalence fixture is generated once from the pre-change experiment.py at the branch's base revision and committed with that revision named.
