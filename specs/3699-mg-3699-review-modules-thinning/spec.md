# Feature Specification: review-module helpers move behind the review server (MG-3699, slice 4)

**Feature Branch**: `feat/mg-3699-review-modules`

**Created**: 2026-12-18

**Status**: Draft

**Input**: Ledger MG-3699, slice 4 of the MG-3696 split (cycle-time rule 7, main 2b9a70d16). The other slices are
separate ids:
- MG-3696 (slice 1, done): experiment.py's row helpers;
- MG-3697: the runner loop `run()` in experiment.py;
- MG-3698: the morph_stdio schemas and argument checks.

Slice 4 moves the pure helpers of the four review modules into Qt-free C++ behind the review server:
`scripts/experiments/review/morph.py`, `chart_review.py`, `catalog_review.py` and `deliver_review.py`. It also moves
experiment.py's `edit_fields`, which MG-3696's "Kept in Python" table gave to this slice. Every name stays importable
from its module as a thin wrapper. Outputs must be byte-identical on planted inputs, and no Music-lane number may move.
This slice does not touch experiment.py's `run()` (MG-3697) or morph_stdio.py (MG-3698).

## Clarifications

### Session 2026-12-18

Resolved by the agent with documented defaults (autonomous-run rule), following MG-3696's answers:

- Q: How is the old Python's behaviour kept for comparison once it is removed? → A: Before the swap, a one-time
  recorder runs the old helpers from a snapshot of the base revision (f571f1fe9) on the planted cases and writes their
  answers to a committed fixture that names that revision. The CTest test `core.review_modules_equiv` checks the new
  path against it.
- Q: How is the whole-run byte identity (FR-006) checked? → A: Once, by hand, with MG-3696's planted funk-002 run and
  comparison script on the same binaries in the same short folder, before and after the swap. Both outcomes are
  recorded in tasks.md.
- Q: Where does the shared Python call helper for the four modules live, given review_evidence.py must not change? →
  A: In chart_review.py, which the other three modules already import; experiment.py's edit_fields uses MG-3696's
  existing `_rows` helper.
- Q: Which C++ unit serves the new ops? → A: A new unit for the "review.*" ops beside experiment_rows.cpp; both share
  one header of Python-semantics helpers and the ordered answer writer, and review_serve.cpp dispatches by prefix.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Pure review helpers run in C++ (Priority: P1)

A maintainer reads the review modules and finds one-line wrappers where the helper logic used to be. The moved logic
covers:
- the mutation cost of a choice;
- the score comparison of a candidate against its baseline;
- the patch check and the near-tie list;
- the omission trials and the overlap message;
- the lead-line selection and the catalogue observations;
- the percussion grid diagnostics and the profile choice;
- the observation match of a delivery and the edit fields of a result.

A Music or research run through these modules gets exactly the same bytes as before.

**Why this priority**: These helpers start no processes, read no clock, touch no files and compute no hashes, so
equivalence can be shown exactly.

**Independent Test**: Planted inputs go through each helper, once in the old Python and once in the new path. The old
answers are recorded in a committed fixture, and a test compares the new answers byte for byte, as JSON text with
insertion order kept. The existing review, experiment and chart parity tests pass unedited.

**Acceptance Scenarios**:

1. **Given** the planted cases of each moved helper, including the error cases, **When** the new wrappers run,
   **Then** every answer is byte-identical to the recorded old answer, and each error case raises the same exception
   type with the same message or key.
2. **Given** the review tests that import these modules, **When** they run against the new modules, **Then** they
   pass with no edit.
3. **Given** a planted experiment run on the funk-002 dev fixture, **When** it runs before and after the change,
   **Then** its workspace files and stdout are byte-identical, apart from the time and identity fields of MG-3696
   FR-006.

### Edge Cases

- **Python equality and truth.** 1, 1.0 and true are equal, and 0, 0.0, "", [], {} and null are false. The C++
  follows these rules wherever the old code compared or tested values, for example near-tie gaps, the arrival set of
  the lead selection, and the role filter of the observations.
- **Floor division and modulo.** Python's `//` and `%` round toward minus infinity. The grid offset
  `(start+60)%120-60` and the pitch-class tests keep that rule for negative values.
- **Number types.** An integer minus an integer stays an integer, and any float makes the result a float. Floats print
  in Python's shortest round-trip form.
- **Key order.** Each answer keeps the old code's insertion order. A sub-object the old code copied from an input
  (scores, a profile policy, a metric map) is put back by the wrapper from the caller's own object, so its key order
  is the caller's.
- **Bad input.** A missing key raises KeyError naming the key. A failed `require` raises ValueError with the old
  message word for word. A non-number in arithmetic raises TypeError with Python's message. A zero step in the grid
  diagnostics raises ZeroDivisionError.
- **Out of scope.** Unhashable or incomparable values, integers beyond 2^53 compared with floats, non-ASCII digits in
  an overlap message and IndexError paths are not reproduced. No producer creates them, and they are listed as a
  limit of this slice.
- **Server failure.** If the review server is missing or stops, the wrapper raises the RuntimeError review_evidence
  already raises. It never falls back to the old Python.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: These helpers MUST compute in C++ behind the existing `mg_evidence review-serve` process, and each MUST
  stay importable from its module under its old name and signature:
  - chart_review: match_cost, scope_cost, expanded_cost, compare, check_patch, near_ties, omissions, name_overlap and
    lead_selection;
  - catalog_review: observations;
  - morph: grid_diagnostics and choose_profiles;
  - deliver_review: match;
  - experiment: edit_fields.

  field_changes, read only by match_cost and scope_cost, moves with them and leaves chart_review.
- **FR-002**: Each wrapper MUST give the old return type and value: a dict, list or string as before, tuples where the
  old code returned tuples, and `check_patch` MUST update the caller's row in place as before (patch_check, then the
  status) and return None. Dict key order MUST match the old insertion order.
- **FR-003**: Error behaviour MUST match. Every `require` failure raises ValueError with the same message, a missing
  key raises KeyError with that key, and the TypeError and ZeroDivisionError paths named in Edge Cases keep their
  type and message.
- **FR-004**: The constants the old helpers read stay in Python and are passed with each call: MUTATION_CAP and
  METHOD (expanded_cost), COUNT and DYNAMICS (choose_profiles). expanded_cost's `limit`, `within_limit` and `method`
  are added by the wrapper from those constants.
- **FR-005**: Equivalence MUST be recorded before the old Python is removed. The old functions' answers on planted
  inputs are written to a committed fixture that names its base revision, and a CTest test checks the new path
  against it byte for byte. Each answer is stored as `json.dumps` text with insertion order kept; an exception is
  stored as its type with its message or key. The planted cases cover every moved helper's normal path, ties, empty
  inputs and every require failure and missing-key path the helper has.
- **FR-006**: A planted experiment run on the funk-002 dev fixture MUST give byte-identical workspace files and
  stdout before and after the change, apart from the time and identity fields masked by MG-3696 FR-006 (clock
  readings, checkpoint files, capacity waits, the package digest and the digests and folder names built on it, the
  run id and attempt, and the receipt digests), plus the digests of the files this slice changes: their entries in
  the package hash lists, deliver_review's `runner_sha256` and `catalog_reader_sha256`, and the review cache key
  `dependency_sha256` built over chart_review.py's hash. review_evidence.py and accept.py are not edited, so `rule_hashes` in
  result.json is unchanged.
- **FR-007**: The C++ MUST be Qt-free and MUST sort with `std::stable_sort`. The Python-semantics helpers and the
  ordered answer writer that MG-3696 put in experiment_rows.cpp MUST move into one shared header used by both units,
  with MG-3696's fixture still passing unchanged.
- **FR-008**: These stay in Python in this slice and are listed in "Kept in Python" with their reason.

### Kept in Python

| Path | Reason |
|------|--------|
| chart_review mutation_cost, deliver_review decision, chart_review groups | Mostly assemble copies of input objects in their own key order, which the server cannot see |
| chart_review bounds | Float sums use Python 3.12's compensated sum and math.isclose; equivalence not shown |
| chart_review declared_cost, tick_at_offset; morph settings | Call back into Python (scope_notes, seconds_at, the deadline clock) |
| chart_review directed_step, evaluate, review, run_rows, lock_setup, the Review, LockChain and BudgetExpired classes, patch_profile | Runner, processes, files and hashes |
| morph evidence_of; catalog_review make_events, classify | Compute event ids or fingerprints through review_evidence |
| catalog_review lens | Reads the RULES, CATEGORIES and FIELDS tables classify also reads |
| chart_review review_label | Calls review_evidence's category-181 pairing (rule-hashed module) |
| deliver_review credit, load, write, emit, kept_refusal, rename, publish_directory, failure_text | MIDI parsing, file I/O, OSError fields |
| one- to three-line helpers (digest, number, unique, bounded_file, parts, blank_cost, require_cap, entry_kind, rank, with_trace, traced, diagnostic_options, skip_outcome) | Used by kept code; a server round trip costs more than it removes |
| every main, morph, batch_morph, emit, run_receipt, inspect, deliver_review execute | Drivers |

### Key Entities

- **Moved helper**: one of the FR-001 functions; its Python name becomes a wrapper over one review-serve op.
- **Planted case**: one helper call with its inputs and the old answer, kept in the equivalence fixture.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the planted helper cases give byte-identical answers, including the error cases.
- **SC-002**: Every existing review, experiment and chart parity test passes with zero test edits.
- **SC-003**: The planted dev-fixture experiment run is byte-identical before and after, apart from the FR-006
  fields.
- **SC-004**: The four review modules plus experiment.py shrink by at least 200 lines net.
- **SC-005**: No Music-lane number moves. The planted run of SC-003 stands for Music's nightly path.

## Assumptions

- `mg_evidence review-serve` is already started once per Python process by review_evidence (MG-3618); each helper
  call costs one pipe round trip.
- The equivalence fixture is generated once from the pre-change modules at the branch's base revision (f571f1fe9).
- MG-3697 and MG-3698 run in other slots on disjoint code; this slice edits experiment.py only at edit_fields.
