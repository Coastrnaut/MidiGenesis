# Feature Specification: Research review of the 12 F0 sub-check receipts (RP-200)

**Feature Directory**: `specs/rp-200-12-f0-sub-check`
**Created**: 2026-12-10
**Status**: Draft
**Input**: Research ledger RP-200 (docs/lab/paper/ledger.json, bound 2026-12-10 from alloc-research.md, owner 18:05 EST
"Draft and bind tonight"; steer.md 844e3741f). Description block b147 (`docs/lab/research-review-audit/agents-1210b/
b147-specify-inputs.md`, RP-200). Research reviews the 12 F0 sub-check receipts that gate the 400 USD study; research
owns each rule text and expected value, the engineering lead owns the receipts. Starting state: b103 part 2 §4.3
(`agents-1210b/b103/part-2-endpoint-coverage-residuals.md`, 6470ba5b5): 0 PASS, 9 FAIL, 3 BLOCKED/UNKNOWN; MG-1096
(pop milestone) is a 13th row outside the 12.

## Context

F0 is the readiness gate of the 400 USD study (GEN vs P+, F16). steer §8 (844e3741f) states "The 12 F0 subchecks stand
at 9 FAIL and 3 BLOCKED/UNKNOWN"; design v6.5 §21 says F0 PASS means "eligible to request a pilot", never authorisation,
and §25 says "prose alone closes nothing". A row therefore closes only on a committed receipt file (path plus sha256)
that the engineering lead produces and a research reviewer who wrote neither that receipt nor the row's rule text
records PASS with the receipt path. Today no receipt exists for any row; every engineering predecessor is unrecorded.

**Terms used in this spec**

- **Row**: one of the 12 F0 sub-checks of b103 §4.3 (numbered 1-12), plus the separate row 13 (MG-1096).
- **Rule text**: the research-owned sentence saying what the row checks (from b103 §4.3, design v6.5 §21 and §25).
- **Expected value**: the literal, checkable outcome a receipt must show (count, comparator, field, file).
- **Receipt**: a file committed by the engineering lead (test log, census JSON, journal log, report) named by its
  repository path, commit and sha256. A message, summary or prose paragraph is not a receipt.
- **Non-writer reviewer**: a research reviewer (role ST, RT, EL or Q9R as §25 assigns) who wrote neither the receipt
  nor the row's rule text in the review table. The writer of this spec and table is never the reviewer.
- **Verdict**: PASS, FAIL or OPEN. OPEN names the missing piece (receipt absent, reviewer absent, or expected value not
  met).
- **Prose closure**: any row marked PASS without a receipt path and sha256, or by a writer. Forbidden.

## Clarifications

### Session 2026-12-10

Autonomous run: every question resolved with the recommended default (reversible research-lead decision).

- Q: Should the table copy b103's reported status (9 FAIL, 3 BLOCKED/UNKNOWN) as the row verdict, or keep it apart from
  the research verdict? → A: Keep it apart: a "Reported state (b103 §4.3)" column carries FAIL or BLOCKED-UNKNOWN
  verbatim; the research verdict column starts OPEN for every row, because a FAIL report is not a reviewed receipt.
- Q: What closes row 13 (MG-1096), given it is a pilot prerequisite outside the 12? → A: The ledger record of MG-1096
  as pass from a gate (gate id and manifest path) is its receipt; it gets the same non-writer check but never changes
  the 12 counts.
- Q: Who may write FAIL against a landed receipt? → A: Only a non-writer reviewer, like PASS. The table writer may add a
  dated "observed" note but the verdict stays OPEN until a non-writer records PASS or FAIL.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One review table with rule text and expected values (Priority: P1)

The research lead (and the PM tracking F0) needs one committed table listing the 12 rows, each with the research-owned
rule text, the expected value, the engineering predecessor ids, a receipt path/commit/sha256 column, a reviewer column
and a verdict, so that the lead knows exactly which receipt closes which row and nobody can close a row by prose.

**Why this priority**: without fixed rule text and expected values the lead's receipts cannot be judged, and the
current state (9 FAIL, 3 BLOCKED/UNKNOWN) cannot be tracked to closure.

**Independent Test**: open the table; count 12 numbered rows plus one separate row 13; each of rows 1-12 has non-empty
rule text, expected value and predecessor ids; every verdict is OPEN with the missing piece named.

**Acceptance Scenarios**:

1. **Given** b103 §4.3 and design v6.5 §21/§25, **When** the table is written, **Then** it has exactly 12 numbered rows
   whose sub-check names match b103 §4.3 and each row cites its source line.
2. **Given** no receipt exists yet, **When** the table is committed, **Then** every row's verdict is OPEN with
   "receipt absent" and its predecessor ids, and 0 rows are PASS.
3. **Given** MG-1096, **When** the table is written, **Then** MG-1096 appears as row 13 in a separate section, outside
   the 12 count, with its own status.
4. **Given** b103 §4.3 reports 9 FAIL and 3 BLOCKED-UNKNOWN, **When** the table is written, **Then** a separate
   reported-state column carries those 12 values verbatim (count 9 + 3) and no research verdict copies them.

---

### User Story 2 - Non-writer review when a receipt lands (Priority: P2)

When the lead commits a receipt for a row, a non-writer reviewer checks it against the expected value and records PASS
or FAIL with the receipt path, commit and sha256 (recomputed from the committed file), so that each closure is traceable.

**Why this priority**: this is the actual closure step, but it depends on engineering receipts that do not exist yet.

**Independent Test**: for a row with a receipt, recompute sha256 of the committed file at the named commit; it equals the
table value; the reviewer name is not the receipt writer and not the table writer.

**Acceptance Scenarios**:

1. **Given** a committed receipt for row k, **When** a non-writer reviewer checks it, **Then** the row records the
   receipt path, commit, sha256, reviewer role/session and PASS or FAIL against the expected value.
2. **Given** a receipt whose recomputed sha256 differs from the recorded one, **When** reviewed, **Then** the verdict is
   OPEN ("receipt hash mismatch"), never PASS.
3. **Given** the table writer is the only available reviewer, **When** a receipt lands, **Then** the verdict stays OPEN
   with "to be done by a non-writer reviewer".

---

### User Story 3 - Counts that the PM can quote (Priority: P3)

The PM and the research lead need a one-line count (PASS / FAIL / OPEN of 12, and row 13 separately) committed with the
table and an engineering handoff note naming the receipt each predecessor must produce.

**Why this priority**: tracking and handoff; useful but secondary to the table itself.

**Independent Test**: the counts line equals a manual count of the verdict column; the handoff note lists every
predecessor id named in the table.

**Acceptance Scenarios**:

1. **Given** the table, **When** counts are computed, **Then** PASS + FAIL + OPEN = 12 and row 13 is counted apart.
2. **Given** the predecessor ids, **When** the handoff note is written, **Then** each id maps to the exact receipt and
   expected value it must deliver, and no id is missing.

### Edge Cases

- A receipt covers two rows (for example MG-1134 covers rows 10, 11, 12): each row is judged separately against its own
  expected value; one receipt may close one row and leave another OPEN.
- A row needs an owner action (row 5's probe needs the owner-authorised P-A/P-B probe receipt): the row stays OPEN
  naming the owner action; research does not request or fund it.
- A receipt is produced on a binary other than the candidate named in the row: OPEN ("binary mismatch").
- The design changes after a row is reviewed (RP-190 lock): the row's rule text cites the design version; a change of
  expected value reopens the row as OPEN with a dated note, never silently.
- A predecessor id is split, renumbered or superseded in the ledger: the row keeps its rule text and expected value;
  the predecessor cell is updated with a dated note naming old and new ids.
- A receipt shows any provider send (non-zero requests): the expected value is not met; the reviewer records FAIL.
- A receipt path lies under out/ or a run folder: the reviewer reads only the named file; holdout folders, cells files
  and MidiGenesis-out are never opened (outcome-blind until T6).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The deliverable MUST be one committed review table under docs/lab/ with exactly 12 numbered rows matching
  b103 §4.3 rows 1-12 (names and order) and a separate row 13 for MG-1096.
- **FR-002**: Each row MUST state the rule text, the expected value as a literal check (file or field, comparator,
  value), the source citation (file, section, commit), and the engineering predecessor ids from the ledger entry. Where
  design v6.5 §21 requires it, the expected value also names the run conditions: exact candidate binary (hash recorded
  in the receipt), zero sends (0 provider requests in the receipt's wire or journal log) and mock provider.
- **FR-003**: Each row MUST have receipt columns (path, commit, sha256) that stay empty until the lead commits a receipt;
  research MUST NOT produce, edit or simulate a receipt.
- **FR-004**: A row MAY be PASS only when the receipt columns are filled, the sha256 recomputed from the committed file
  equals the recorded value, the expected value is met, and the reviewer is a non-writer (FR terms). Otherwise the
  verdict is FAIL (expected value not met) or OPEN (missing piece named).
- **FR-005**: The table writer MUST NOT record any PASS or FAIL; reviewer cells written by the writer MUST read "to be
  done by a non-writer reviewer".
- **FR-006**: Row 13 (MG-1096) MUST be tracked outside the 12 counts, with its predecessor ids (1056, 1066, 1073, 1060,
  1041, 1077, 1092, 1045 per steer §6) and its own verdict; its receipt is the ledger record of MG-1096 as pass from a
  gate (gate id and manifest path).
- **FR-012**: The table MUST carry a "Reported state (b103 §4.3)" column holding FAIL or BLOCKED-UNKNOWN verbatim, kept
  apart from the research verdict column; the writer may add dated "observed" notes but never a verdict.
- **FR-007**: The table MUST carry a counts line (PASS/FAIL/OPEN of 12; row 13 separately) equal to the verdict column,
  and a review log with one dated EST line per verdict change (row, old verdict, new verdict, reviewer, receipt sha256).
- **FR-008**: Every engineering need (a receipt to produce, a test to add) MUST go to the lead as a handoff note in this
  spec folder, never as a change to src/, tests/, tools/, scripts/, CMake or a specs/ folder of an MG id.
- **FR-009**: The work MUST be outcome-blind: no RC1 or lane result, cells file, MidiGenesis-out folder or rulings outcome
  section is read; any search under out/ or the repository root prunes the holdout folder first.
- **FR-010**: Frozen and registration-listed files (including the design v6.x texts under review by RP-190, frozen.json,
  multiplicity_registry.json, experiments-r6.md, deviations.md, preregistration.json) MUST NOT be edited.
- **FR-011**: The table MUST name the reviewer role each row needs (from design v6.5 §25 groups) so the right non-writer
  is assigned.

### Key Entities

- **F0 row**: number, sub-check name, rule text, expected value, source cite, predecessor ids, receipt (path, commit,
  sha256), reviewer role, reviewer identity, verdict, missing piece, date.
- **Receipt**: committed file produced by the engineering lead; identified by path, commit and sha256.
- **Handoff note**: per predecessor id, the receipt it must deliver and the expected value it is judged against.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The table has 12 numbered rows plus a separate row 13; 12/12 rows have non-empty rule text, expected value,
  source cite and predecessor ids.
- **SC-002**: 0 rows are closed by prose: every PASS row has path, commit and sha256 and a non-writer reviewer; at the
  first commit 0 rows are PASS because 0 receipts exist.
- **SC-003**: Final state for the ledger acceptance: 12/12 rows have a committed receipt sha256 and a non-writer PASS,
  or stay OPEN with the missing piece named (no row is left blank).
- **SC-004**: The counts line equals a manual recount of the verdict column (difference 0); row 13 is not in the 12.
- **SC-005**: The handoff note lists 100% of the predecessor ids named in the table.
- **SC-006**: 0 files under src/, tests/, tools/, scripts/, CMake or MG specs/ folders, and 0 frozen files, are changed
  by this feature (git diff of the feature's commits).

## Assumptions

- Row names, order and closing receipts are taken from b103 §4.3 (6470ba5b5); acceptance values from design v6.5 §21 and
  reviewer roles from §25 (f8ed5578f). If RP-190 changes v6.5 before its H1 lock, the table is updated with a dated note.
- The predecessor ids are those in the ledger entry (b148 row 8 per-receipt ids).
- "Non-writer" excludes both the receipt writer and the table writer; ST, RT, EL and Q9R are distinct research review
  roles staffed by the research lead.
- The deliverable lives in `docs/lab/research-review-audit/rp-200/` (research-owned, not engineering-owned).
- No receipt exists at writing time; the feature's implementable part is the table and handoff; review tasks stay
  blocked until receipts land.
