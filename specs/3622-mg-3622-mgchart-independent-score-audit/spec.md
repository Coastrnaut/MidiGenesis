# Feature Specification: MG-3622 · F15 Independent score audit

**Feature Branch**: `speckit/f-catalogue-b` (implemented on the F-programme branch, gated in batch gate 20261217T051341Z at
source 4e3baefae)
**Created**: 2026-12-17
**Status**: Implemented (spec written after the gate, describing the feature as built and as accepted in the ledger)
**Input**: Ledger MG-3622 "F15 Independent score audit": trace CHART and MIDI terms, denominators, rounding, weights and
shared components, and recompute selected fixture results from raw inputs independently. Acceptance: independent
values match the product on the selected fixtures or each difference is explained. Programme row F15 (takeover plan,
owner decision 115): show intermediate values and the tolerated numeric error; test equality at 0.90 and a delta of
1e-9, just above and just below; neither equality passes; official scoring is preserved. Predecessor: MG-3610 (F03).

## Clarifications

### Session 2026-12-17

Resolved autonomously with documented defaults (CLAUDE.md autonomy rule; reversible lead decisions).

- Q: Which fixtures are "the selected fixtures"? → A: funk-002 end to end (chart, exported MIDI, suggest report). The
  industrial weight table is also written out, so its unit total (11) and its zero-weight exclusions are checked by a
  unit check even though no industrial report is audited end to end.
- Q: What numeric error is tolerated? → A: 1e-12 absolute on every weight share, contribution, score and coverage, and
  on recomputed term values; anything larger is a listed difference, never absorbed.
- Q: Is a difference "explained" by the audit itself? → A: The audit lists each difference with both values and the
  side, metric and field; explaining it is the reviewer's job. On the selected fixture there must be none.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A second calculation agrees with the product score (Priority: P1)

A reviewer wants to know that a CHART or MIDI score near the 0.90 goal is computed as documented. The audit rebuilds
the weight table from the documented profile, recomputes each side's composite from the reported term values, and
recomputes seven terms directly from the MIDI bytes with its own reader, without using the product scorer. It shows
every intermediate value and reports agreement or each difference.

**Why this priority**: a score that decides "above the goal" must be reproducible by an independent path.

**Independent Test**: export funk-002, run `suggest --json` with the funk weights, audit the report and the MIDI.

**Acceptance Scenarios**:

1. **Given** the funk-002 chart, its exported MIDI and the product report, **When** the audit runs, **Then** it agrees:
   CHART uses 13 known weight units and MIDI 15 of 20, weights, contributions, score and coverage match within the
   tolerance, and all seven recomputed terms match the reported MIDI values.
2. **Given** the shared CHART and MIDI terms match, **When** the relation is reported, **Then** the audit states the
   formula MIDI = (13·CHART + Σ w·v of MIDI-only terms) / 15, the predicted MIDI score and its error, and states that one
   measurement moving both scores is one source of evidence, not two.
3. **Given** the command-line form, **When** it is run on a saved report and MIDI, **Then** it prints the same record
   and exits 0 when it agrees and 3 when it disagrees.

---

### User Story 2 - The goal and gain edges are strict (Priority: P1)

**Independent Test**: unit checks on the decision functions.

**Acceptance Scenarios**:

1. **Given** a score equal to 0.90, **Then** it is not above the goal; the next representable value above passes and
   the one below fails.
2. **Given** a gain of exactly 1e-9, or no gain, **Then** it is not a strict gain; the next representable value passes.
3. **Given** a hidden-rounding score 0.8999999999 that prints as "90.00", **Then** it is not above the goal.

---

### User Story 3 - Planted disagreements are found, never absorbed (Priority: P1)

**Acceptance Scenarios**:

1. **Given** the report with a changed CHART weight, a MIDI score moved by 1e-10, or a changed MIDI term value,
   **When** it is audited, **Then** each is reported as a disagreement.
2. **Given** a profile with no documented weight table, **Then** the audit refuses it.
3. **Given** the industrial profile, **Then** its weight table has 11 units and contains no zero-weight term.

### Edge Cases

- A MIDI file with more than one meter: timing terms are not recomputed and the reason is reported.
- Terms the product leaves unknown are listed as unknown and excluded from both numerator and denominator.
- Profiles whose terms have weight zero (industrial) report those terms but never score them; fixed sound lanes are
  excluded from pitched terms.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The audit never imports or calls the product scorer; its weight tables are written out from the
  documented profile so a change in the product table shows up as a disagreement.
- **FR-002**: The composite is Σ(w·v)/Σ(w over known terms); coverage is known units / total units; every term row
  shows its value, units, share and contribution.
- **FR-003**: Comparisons accept differences up to a tolerance of 1e-12 as arithmetic rounding; larger ones are listed
  with the product and independent values.
- **FR-004**: "Above the goal" and "strict gain" are strict comparisons on unrounded values: equality at 0.90 and a
  delta of exactly 1e-9 both fail.
- **FR-005**: Seven terms (velocity range, microtiming, syncopation, meter coherence, role separation, stepwise ratio,
  motif recurrence) are recomputed from the MIDI bytes with an independent reader. The audit's own definitions are
  documented in the audit file; a definition that drifts from the product's shows up as a value difference. Pitched
  terms exclude the drum channel and the profile's fixed sound lanes; the melody terms use the lead track named by the
  caller, else the track the report names, and are skipped when that track is missing or not unique.
- **FR-006**: When the shared terms match, the CHART-to-MIDI relation is reported with its formula, prediction and
  error, and marked as not independent evidence.
- **FR-007**: The record (schema mg.score.audit/1) carries the weights profile, tolerance, source and MIDI hashes, both
  sides, the relation, the recomputed terms, the differences and an agrees flag; the command exits 3 on disagreement.
- **FR-008**: Official scoring is unchanged: the audit is a second calculation only.

### Key Entities

- **Audit record**: schema, weights, tolerance, hashes, sides {chart, midi}, relation, recomputed, differences, agrees.
- **Side**: score, coverage, known and total units, unknown terms, term rows, product score, absolute error, above_goal.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: cli.score_audit passes with "score_audit_test: OK".
- **SC-002**: On funk-002 the audit agrees with absolute score errors at most 1e-12 and a relation error below 1e-12.
- **SC-003**: All 3 planted disagreements and the unknown profile are reported; all 7 edge checks hold; the funk
  (20 units) and industrial (11 units) tables hold.

## Assumptions

- The selected fixture is the committed funk-002 chart; it needs the CLI binary only and no private data.
- The documented weight tables are those of src/analysis/analysis.cpp at the gated revision (rnb, funk derived from
  rnb, industrial per MG-3636).
