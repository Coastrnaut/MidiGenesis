# Feature Specification: MG-1136 E31 summary writes null for an empty arm

**Feature Branch**: `feat/mg-1136-1142-kit-daw`

**Created**: 2026-12-11

**Status**: Draft

**Input**: User description: "E31 summary writes null for an empty arm. The E31 analysis (`mg_evidence entry analyze --entry E31`) writes 0 for an arm with no values (A's order percentile, any arm's relations_pass, duplicate_flags_per_album, evaluations_used); it must write null ("no source") instead. Acceptance: an empty arm's summary fields are null, never 0, asserted by an empty-arm test; arms with values are byte-identical to today; frozen records untouched; the spec names the tests. Source: research rulings section 46, proposal b63 P3 (C1-C6)."

## Clarifications

### Session 2026-12-11

- Q: Should every summary mean carry an `n` count beside it, as b63 P3 suggests? → A: No; the count appears only in `secondary.no_source` entries (n 0), so outputs with no empty field stay byte-identical (acceptance rule wins; reversible lead default).
- Q: Should a missing `evaluations` field on an ok A cell be skipped instead of counted as 0? → A: Not in this feature; it changes arms with values and ships with the new E31 entry version MG-1138.
- Q: Where does the null rule apply when the outcome is `not_estimable`? → A: The same `secondary` object is written for both outcomes, so the null rule and `no_source` apply to both.
- Q: Which reason text does a no-source entry carry? → A: The fixed text "no values for this arm".

## User Scenarios & Testing *(mandatory)*

### User Story 1 - No false zero for an arm without data (Priority: P1)

A researcher reads an E31 result. When an arm contributed no values to a summary field (for example every A cell's
order percentile is missing because its decision log could not be read), the result shows that field as null and
names it as "no source", so the reader can never mistake "no data" for a measured 0.

**Why this priority**: the paper already reports these fields as "no source" (rulings section 46); the analysis must
say so itself. A false 0 is a wrong number in an evidence record.

**Independent Test**: a planted E31 run whose A cells all have a null order percentile is analysed; the summary's
`order_percentile.A_chosen` is null and a `no_source` entry names it with `n` 0.

**Acceptance Scenarios**:

1. **Given** a planted run where every A cell has `order_percentile: null`, **When** the E31 analysis runs, **Then**
   `secondary.order_percentile.A_chosen` is null, `secondary.no_source` lists `order_percentile.A_chosen` with `n` 0
   and a reason, and no 0 is written for it (b63 C1).
2. **Given** a planted run where one arm has no ok cells, **When** the analysis runs, **Then** that arm's
   `relations_pass` and `duplicate_flags_per_album` are null and both are listed in `secondary.no_source` with `n` 0
   (b63 C3).
3. **Given** a planted run where arm A has no ok cell at all, **When** the analysis runs, **Then**
   `evaluations_used.A` is null and listed in `secondary.no_source`.

---

### User Story 2 - Measured values stay exactly as today (Priority: P1)

A researcher re-analyses a run where every arm has values. The result is byte-identical to the result the current
analysis writes, including a true 0.0 (for example every relation failing), so existing results, goldens and parity
tests keep their meaning.

**Why this priority**: the acceptance requires byte identity for arms with values; a real 0 and "no source" must stay
distinct.

**Independent Test**: the same summary helper given non-empty inputs writes the same canonical bytes as the plain mean;
the existing E31 tests (research.r6_e31 and its C++ port) pass unchanged.

**Acceptance Scenarios**:

1. **Given** A percentiles {0.2, 0.4}, **When** the summary is written, **Then** `A_chosen` is 0.3 (b63 C2), and no
   `no_source` key appears when no field is empty.
2. **Given** an arm whose relations all fail, **When** the summary is written, **Then** `relations_pass` is 0.0, not
   null, and is not listed as no source (b63 C5).
3. **Given** any run where every summary field has at least one value, **When** the result is written, **Then** its
   bytes equal the bytes the analysis wrote before this change.

### Edge Cases

- A field empty for one arm and non-empty for another: only the empty one is null and listed.
- The `not_estimable` outcome (no link measured) carries `secondary` too: the same null rule applies there.
- An ok A cell that lacks an `evaluations` field still counts as 0 in this version (unchanged; skipping it would change
  the bytes of arms with values and moves with the new E31 entry version, MG-1138).
- Frozen run records and the registered E31 entry text are never rewritten; only new analyses write the new form.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The E31 analysis MUST write JSON null, never 0, for a summary mean over an arm with no values. Fields:
  `secondary.order_percentile.{B_classic_v1, C_classic_v1, A_chosen}`, `secondary.conformance.<arm>.relations_pass`,
  `secondary.conformance.<arm>.duplicate_flags_per_album` (also written to `conformance.json`) and
  `secondary.evaluations_used.A`.
- **FR-002**: When at least one of those fields is null, the result's `secondary` MUST carry a `no_source` array with
  one entry per null field in write order: `{"field": <dotted path below secondary>, "n": 0, "reason": "no values for
  this arm"}`. When no field is empty, `no_source` MUST be absent.
- **FR-003**: When a field has one or more values, its number MUST be written exactly as before (same mean, same
  canonical number text), so a run with no empty field produces byte-identical output.
- **FR-004**: A true mean of 0.0 over one or more values MUST be written as 0.0 and MUST NOT be listed as no source.
- **FR-005**: No frozen record, registered entry text, frozen binary or RC1 result is changed.
- **FR-006**: Planted tests MUST cover C1, C2, C3, C5 of b63 and the byte-identity rule, and run in the Release suite
  as `evidence.r8_e31_empty_arm`; the existing `evidence.r7_entries_unit`, `research.r6_e31` (and its C++ port test)
  MUST keep passing.

### Key Entities

- **Summary field**: a mean over per-album or per-cell values of one arm, written into the E31 result's `secondary`.
- **No-source entry**: a record naming a summary field that had no values (`field`, `n` 0, `reason`).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of planted empty-arm cases the affected field is null and listed once in `no_source`; 0 appears
  for none of them.
- **SC-002**: For planted inputs with values in every field, the written summary is byte-identical to the previous
  output (0 differing bytes).
- **SC-003**: The existing E31 tests pass with no change to their expectations.

## Assumptions

- Research proposal b63 P3 asks for `n` beside each mean; adding `n` to every field would change the bytes of arms
  with values, which the acceptance forbids. Default (reversible): the count is carried only in the `no_source`
  entries (n 0), which appear only when a field is empty.
- The b63 C4 rule (skip a missing `evaluations` field) changes values of arms that have values, so it ships with the
  new E31 entry version (MG-1138), as the ledger note "ships with P2" allows. This feature keeps today's 0.
- The old Python analysis (the migration oracle) is historical and is not changed; the migration equivalence test
  treats the null-for-empty difference as a documented, expected difference.
