# Feature Specification: Tokenizer bound report, E >= billed

**Feature Branch**: `round8/specs-batch2` (spec folder `specs/1153-mg-1153-tokenizer-bound-report-e-billed`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1153 (allocated in 155f0642d from the engineering allocation draft; research table row B6; priority P2;
batch S2; no home in steer). Scope as drafted: "Offline report over recorded usage cost fields only (pre-fixed field
list, labelled scale reference, never tuning): estimated bound E vs billed per row, margin stated. Guard: inputs are
planted fixtures plus pre-fixed cost fields of lanes that have ended; no outcome fields (steer §3)." Acceptance as
drafted: `mg_evidence token-bound --check` on planted usage fixtures: rc 0 when E >= billed on every row, rc 1 naming the
row on a planted E < billed. Predecessors: MG-1127 (FS-A: W pricing and the conservative bound on the exact serialized
request bytes), MG-1134 (FS-C: per-request booked tokens in the records). Feeds F0 receipt row 9 ("Tokenizer bound E >=
billed", BLOCKED-UNKNOWN; ST reviewer) in `docs/lab/research-review-audit/rp-200/f0-receipt-review.md` on research/paper,
and design v6.9 §13 m12 ("w_ue uses a proven bound on the exact serialized input with the pinned tokenizer").

## Clarifications

### Session 2026-12-10

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: E bounds the request's input; which billed number is it compared with? → A: The billed input-side total (input +
  cache-read + cache-write tokens). Output tokens are listed in the report but not part of the E check, because output
  is bounded separately by the request's max_tokens.
- Q: In what format is the usage file? → A: Tab-separated text with one header line naming exactly the pre-fixed
  columns, UTF-8, one row per request.
- Q: How does the command know a lane has ended? → A: From an ended-lanes list given by `--ended-lanes FILE` (lane id
  and the sha256 of its end record per line); a row whose lane is not on the list refuses the input. Fixtures use a
  planted list.

## User Scenarios & Testing *(mandatory)*

The users are the ST money reviewer, who needs evidence that the pre-dispatch token estimate E never falls below what
the provider bills, and the engineering lead, who must produce that receipt without spending money and without seeing
any study outcome.

### User Story 1 - Check that the estimate covers the billed tokens on every row (Priority: P1)

The engineer runs `mg_evidence token-bound --check` over a usage file (one row per request with the estimate E and the
billed token counts from the provider's usage fields). The command reports, for each row, E, billed and the margin
(E - billed), and returns 0 only when E >= billed on every row.

**Why this priority**: F0 row 9; a bound that can be exceeded would let a request cost more than its reservation.

**Independent Test**: on planted fixtures, a file where every row has E >= billed returns 0 with the margins listed; a
file with one planted row where E < billed returns 1 and names that row.

**Acceptance Scenarios**:

1. **Given** a planted usage file where E >= billed on every row, **When** the check runs, **Then** it exits 0 and
   reports per-row margins plus the minimum margin and its row.
2. **Given** a planted file with one row where E < billed, **Then** it exits 1 and names the row (request id) with E,
   billed and the negative margin.
3. **Given** a file with an exact tie (E = billed), **Then** the row passes with margin 0.

---

### User Story 2 - Only pre-fixed cost fields are read, never outcomes (Priority: P1)

The command reads only the columns of a pre-fixed field list (request id, lane, E, and the billed input, cache-read,
cache-write and output token counts). Any other column, and in particular any outcome or Q field, makes the command
refuse the input before computing anything.

**Why this priority**: steer §3 guard; the report must stay outcome-blind and must never be used to tune the bound.

**Independent Test**: a fixture with an extra outcome column is refused with the column named; a fixture with a missing
required column is refused.

**Acceptance Scenarios**:

1. **Given** a usage file with an extra column (for example `q10` or `score`), **Then** the command refuses and names it.
2. **Given** a file missing a required column, **Then** the command refuses and names it.
3. **Given** a usage file from a lane that has not ended, **Then** the command refuses ("lane not ended").

---

### User Story 3 - The report states its scale reference and is not a tuning tool (Priority: P2)

The report labels its rows as a scale reference for the receipt, states the field list it used, the input files' sha256
and the tokenizer or bound version named in the rows, and states that it does not change E or any setting.

**Why this priority**: drafted scope ("labelled scale reference, never tuning").

**Independent Test**: the report file contains the label, the field list, input hashes and the bound version, and the
command has no option that writes any bound, price or setting.

**Acceptance Scenarios**:

1. **Given** any successful run, **Then** the report names the field list, input sha256, bound version and the label
   "scale reference, not tuning".
2. **Given** the command's options, **Then** none writes or changes a bound, price table or setting.

### Edge Cases

- A row with unknown or missing usage (held, uncertain request): excluded from the comparison and counted as
  "no billed usage", never treated as a pass.
- A row whose billed count is negative or not an integer: the input is refused.
- Very large counts: compared with checked integer arithmetic; an overflow refuses the input.
- An empty file: refused ("no rows").
- Real lane data is read only from lanes that have ended, and never from the frozen bin-root, the freeze worktree, the
  reserve-build binaries or the sealed holdout; the check makes no network connection and no provider call.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mg_evidence token-bound --check --in FILE --ended-lanes FILE --out FILE` MUST read a tab-separated usage
  file (one header line naming exactly the pre-fixed columns) and compare, per row, the estimate E with the billed
  input-side total (input + cache-read + cache-write tokens), reporting E, billed, margin (E - billed) and, for
  information only, the output tokens for every row.
- **FR-002**: The command MUST exit 0 only when E >= billed on every compared row, and exit 1 otherwise, naming every
  failing row by request id.
- **FR-003**: The command MUST read only a pre-fixed field list (request id, lane, E, billed input, cache-read,
  cache-write and output tokens); any other column MUST refuse the input with the column named, and a missing required
  column MUST refuse it.
- **FR-004**: Rows without billed usage MUST be excluded and counted separately; negative, non-integer or overflowing
  values MUST refuse the input; an empty input MUST be refused.
- **FR-005**: The report MUST state the field list, input sha256 values, the bound version named in the rows, the
  minimum margin and its row, the counts of compared and excluded rows, and the label "scale reference, not tuning".
- **FR-006**: The command MUST NOT write or change any bound, price table or setting, MUST make no network connection
  or provider call, and MUST refuse input from a lane that is not on the `--ended-lanes` list (lane id and end-record
  sha256 per line).
- **FR-007**: Tests MUST use planted fixtures only (a pass file, a one-row-fail file, a tie, an extra outcome column, a
  missing column, an unended lane, an overflow).

### Key Entities

- **Usage row**: request id, lane, E, billed token counts.
- **Bound report**: per-row margins, minimum margin, counts, input hashes, field list, label.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The all-pass fixture exits 0; the one-row-fail fixture exits 1 naming exactly that row.
- **SC-002**: 100% of planted invalid inputs (extra outcome column, missing column, unended lane, overflow, empty) are
  refused with a named reason.
- **SC-003**: Two runs on the same input give byte-equal reports.
- **SC-004**: The report always carries the field list, input hashes and the "scale reference, not tuning" label.

## Assumptions

- E per request is the conservative bound on the exact serialized request bytes from MG-1127, recorded per request by
  MG-1134 next to the booked and billed token counts; this feature only reads those records.
- "Billed" means the provider-reported usage token counts of the request (input, cache-read, cache-write and output);
  money amounts are out of scope here (they belong to the MG-1079 journal and its reconciliation).
- Running the check on real ended-lane data for the F0 row 9 receipt is a later, separate step by the lead with an ST
  non-writer review; this feature delivers the command and its fixture tests.
