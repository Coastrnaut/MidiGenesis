# Feature Specification: Tokenizer bound report, E >= billed (compared as B_ue)

**Feature Branch**: `round8/specs` (spec folder `specs/1153-mg-1153-tokenizer-bound-report-e-billed`)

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

- Q: E bounds the request's input; which billed number is it compared with? → A: (Superseded by the research answer
  below.) First default was the billed input-side token total; replaced by B_ue.
- Q: In what format is the usage file? → A: Tab-separated text with one header line naming exactly the pre-fixed
  columns, UTF-8, one row per request.
- Q: Which number does E have to cover, and which usage fields are read? → A: Research answer (lead relay, design v6.9
  §13, research/paper b8eba8be9): E is compared with B_ue(r), "every input, cache-read and cache-write token at the
  uncached input rate, output at the output rate, plus F_r = every per-request, tool or other non-token fee of r at its
  dated price, rounded up". The fields are input, cache-read, cache-write per cache duration, output, and the
  size/service/priority/batch tier markers. Per §13 check (i), "every reported usage field must map to a priced class
  in the dated table", and "an excluded class that appears anyway fails check (i)" (F0 plants a cache-write premium).
  These fields are specified by MG-1134; this feature depends on that.
- Q: How does the command know a lane has ended? → A: From an ended-lanes list given by `--ended-lanes FILE` (lane id
  and the sha256 of its end record per line); a row whose lane is not on the list refuses the input. Fixtures use a
  planted list.
- Lead decision 2026-12-10 (reversible): exit codes follow the MG-1023 table: 0 pass; 5 fail (a row fails the bound
  or check (i), and an all-excluded file); 7 every input refusal (column, value, overflow, empty, price table,
  ended-lanes list, unended lane, forbidden path), told apart by the error code; 2 usage; 3 io; 1 only for an internal
  error. This replaces the earlier exit 1 for row failures and the 5 validation / 7 policy split of refusals.

## User Scenarios & Testing *(mandatory)*

The users are the ST money reviewer, who needs evidence that the pre-dispatch bound E never falls below the request's
uncached-equivalent charge B_ue, and the engineering lead, who must produce that receipt without spending money and without seeing
any study outcome.

### User Story 1 - Check that the bound covers B_ue on every row (Priority: P1)

The engineer runs `mg_evidence token-bound --check` over a usage file (one row per request with the pre-dispatch bound E
and the provider-reported usage fields) and the dated price table. The command computes B_ue per row (every input,
cache-read and cache-write token at the uncached input rate, output at the output rate, plus the row's fees F_r, in
integer micro-USD, rounded up), reports E, B_ue and the margin (E - B_ue), and returns 0 only when every usage field and
tier maps to an allowed priced class and E >= B_ue on every row.

**Why this priority**: F0 row 9; a bound that can be exceeded would let a request cost more than its reservation.

**Independent Test**: on planted fixtures, a file where every row has E >= B_ue returns 0 with the margins listed; a
file with one planted row where E < B_ue returns 5 and names that row; a planted cache-write class outside the allowed
list fails check (i).

**Acceptance Scenarios**:

1. **Given** a planted usage file where E >= B_ue on every row, **When** the check runs, **Then** it exits 0 and
   reports per-row margins plus the minimum margin and its row.
2. **Given** a planted file with one row where E < B_ue, **When** the check runs, **Then** it exits 5 and names the row (request id) with E,
   B_ue and the negative margin.
3. **Given** a file with an exact tie (E = B_ue), **When** the check runs, **Then** the row passes with margin 0.
4. **Given** a row with a usage field, cache-write duration or tier marker that maps to no allowed priced class in the
   dated table (the F0 planted cache-write premium), **When** the check runs, **Then** the row fails check (i), the command exits 5 and names the
   row and the class.
5. **Given** a row with a planted fee, **When** the check runs, **Then** F_r is inside B_ue and the margin accounts for it.

---

### User Story 2 - Only pre-fixed cost fields are read, never outcomes (Priority: P1)

The command reads only the columns of a pre-fixed field list (request id, lane, bound version, E, input, cache-read, cache-write per
cache duration, output, the size/service/priority/batch tier markers and the fee items). Any other column, and in particular any outcome or Q field, makes the command
refuse the input before computing anything.

**Why this priority**: steer §3 guard; the report must stay outcome-blind and must never be used to tune the bound.

**Independent Test**: a fixture with an extra outcome column is refused with the column named; a fixture with a missing
required column is refused.

**Acceptance Scenarios**:

1. **Given** a usage file with an extra column (for example `q10` or `score`), **When** the check runs, **Then** the command refuses and names it.
2. **Given** a file missing a required column, **When** the check runs, **Then** the command refuses and names it.
3. **Given** a usage file from a lane that has not ended, **When** the check runs, **Then** the command refuses ("lane not ended").

---

### User Story 3 - The report states its scale reference and is not a tuning tool (Priority: P2)

The report labels its rows as a scale reference for the receipt, states the field list it used, the input files' sha256
and the tokenizer or bound version named in the rows, and states that it does not change E or any setting.

**Why this priority**: drafted scope ("labelled scale reference, never tuning").

**Independent Test**: the report file contains the label, the field list, input hashes and the bound version, and the
command has no option that writes any bound, price or setting.

**Acceptance Scenarios**:

1. **Given** any successful run, **When** the report is opened, **Then** the report names the field list, input sha256, bound version and the label
   "scale reference, not tuning".
2. **Given** the command's options, **When** `--help` lists them, **Then** none writes or changes a bound, price table or setting.

### Edge Cases

- A row with unknown or missing usage (held, uncertain request): excluded from the comparison and counted as
  "no reported usage", never treated as a pass.
- A row whose usage count is negative or not an integer: the input is refused.
- Very large counts: compared with checked integer arithmetic; an overflow refuses the input.
- An empty file: refused ("no rows").
- Real lane data is read only from lanes that have ended, and never from the frozen bin-root, the freeze worktree, the
  reserve-build binaries or the sealed holdout; the check makes no network connection and no provider call.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mg_evidence token-bound --check --in FILE --prices FILE --ended-lanes FILE --out FILE` MUST read a
  tab-separated usage file (one header line naming exactly the pre-fixed columns) and the dated price table, compute per
  row B_ue = every input, cache-read and cache-write token at the uncached input rate, plus output at the output rate,
  plus F_r (every per-request, tool or other non-token fee at its dated price), in integer micro-USD rounded up once per usage class, and
  report E, B_ue and margin (E - B_ue, signed) for every row. The usage file, price table and ended-lanes formats are
  fixed in [contracts/token-bound.md](contracts/token-bound.md) and [data-model.md](data-model.md).
- **FR-002**: The command MUST use the MG-1023 exit table: exit 0 only when check (i) passes and E >= B_ue on every
  compared row, and exit 5 (fail) otherwise, naming every failing row by request id and reason. A file in which no row
  is compared (every row excluded) MUST exit 5 (never a pass). Every input refusal MUST exit 7 with the error code of
  [contracts/token-bound.md](contracts/token-bound.md) that names the reason, and write no report; usage errors exit 2,
  io failures exit 3, and exit 1 is reserved for an internal error.
- **FR-003**: The command MUST read only a pre-fixed field list (request id, lane, E, input, cache-read, cache-write per
  cache duration, output, size/service/priority/batch tier markers, fee items; the exact 14 names and their order
  are pinned in [data-model.md](data-model.md)); any other column MUST refuse the input
  with the column named, and a missing required column MUST refuse it.
- **FR-003a**: Check (i): every reported usage field, cache-write duration, tier marker and fee MUST map to an allowed
  priced class in the dated price table. A usage class appears when its count is non-zero; a class outside the allowed list (including an excluded class that appears
  anyway) MUST fail the row with the class named.
- **FR-004**: Rows without reported usage (every usage, tier and fee field written `-`) MUST be excluded and counted
  separately; a row with only some of those fields missing MUST refuse the input; negative, non-integer or overflowing
  values, a duplicate request id and a row with the wrong number of fields MUST refuse the input;
  an empty input MUST be refused; a path naming the holdout, the frozen bin-root, the freeze worktree or the
  reserve-build binaries MUST be refused before any file is opened.
- **FR-005**: The report MUST state the field list, input sha256 values (usage file, price table, ended-lanes list), the bound version named in the rows, the
  minimum margin and its row, the counts of compared and excluded rows, and the label "scale reference, not tuning".
- **FR-006**: The command MUST NOT write or change any bound, price table or setting, MUST make no network connection
  or provider call, and MUST refuse input from a lane that is not on the `--ended-lanes` list (lane id and end-record
  sha256 per line).
- **FR-007**: Tests MUST use planted fixtures only (a pass file, a one-row-fail file, a tie, a planted cache-write
  premium outside the allowed list, a planted size-tier premium, a planted fee, a no-usage row, an extra outcome column,
  a missing column, an unended lane, an overflow, an empty file).

### Key Entities

- **Usage row**: request id, lane, E, usage token counts per class, tier markers, fee items.
- **Dated price table**: priced classes with dated prices and the allowed-class list.
- **Bound report**: per-row margins, minimum margin, counts, input hashes, field list, label.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The all-pass fixture exits 0; the one-row-fail fixture exits 5 naming exactly that row; the planted
  cache-write premium outside the allowed list fails check (i) naming the class.
- **SC-002**: 100% of planted invalid inputs (extra outcome column, missing column, unended lane, overflow, empty) are
  refused with a named reason (error code) and exit 7.
- **SC-003**: Two runs on the same input give byte-equal reports.
- **SC-004**: The report always carries the field list, input hashes and the "scale reference, not tuning" label.

## Assumptions

- E per request is the pre-dispatch bound in B_ue units from MG-1127 (the conservative bound on the exact serialized
  request bytes, output at max_tokens, maximum fee); this feature only reads it.
- Dependency: the per-request usage fields (input, cache-read, cache-write per cache duration, output, tier markers,
  fees) and E are recorded by MG-1134, which must specify them; this feature reads those records. Until
  MG-1134 is specified, the command is built and tested on the provisional column list pinned in data-model.md
  (planted fixtures only); before this feature's gate the list is compared with MG-1134's fields and any difference
  is a spec/contract edit here (tasks T001).
- The provider's billed money charge (billed <= kappa x B_ue, check (ii)) is the MG-1079 reconciliation, not this
  report.
- Running the check on real ended-lane data for the F0 row 9 receipt is a later, separate step by the lead with an ST
  non-writer review; this feature delivers the command and its fixture tests.
