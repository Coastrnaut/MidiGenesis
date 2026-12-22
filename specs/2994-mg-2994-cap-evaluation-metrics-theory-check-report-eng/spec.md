# Feature Specification: MG-2994 Theory check report: convention, version and located notes per finding

**Feature Branch**: `feat/spec-ahead-10` (spec directory `2994-mg-2994-cap-evaluation-metrics-theory-check-report-eng`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2994: the theory check report names, for each finding, the rule's convention, the definitions version and the located notes; rules that cannot apply are marked; planted runs where this does not hold must be rejected."

## User Scenarios & Testing *(mandatory)*

`studio theory check` (MG-757) returns the canonical checker reports: each located finding carries its rule id, the
definitions hash, a scope inside its evidence and pitches with ticks. A reader still has to know which written convention
a rule id stands for, which definitions version was read, and which notes (part, pitch, bar and beat) are meant; rules
that did not run are only visible as an outcome word. Six review asks (CX015-0035, -0151, -0197, -0201 and two more in
the ledger) ask for the same thing: one readable report.

### User Story 1 - Each finding says what rule, which version and which notes (Priority: P1)

A producer runs the theory check with the report and reads, for every finding, the convention it applies (for example
"theory definitions v1 section 3: parallel fifths"), whether it is a sourced rule or a convention observation, the
definitions version and hash, and the notes it is located at (part, pitch name, bar and beat).

**Why this priority**: it is the whole acceptance (AC-1..AC-6 are the same ask).

**Independent Test**: a fixture song with one parallel fifth between soprano and bass at bar 3 beat 1 gives one report
entry naming `vl.parallel_fifths`, "theory definitions v1, section 3", scope "sourced", version 1, the v1 hash and two
located notes per step (from and to).

**Acceptance Scenarios**:

1. **Given** a song with findings, **When** the check runs with the report, **Then** every finding entry names its rule id, convention text, scope (sourced, convention or metric), definitions version and hash, and at least one located note.
2. **Given** a metric-reading finding (`metric.voice.*`), **Then** its convention names the metric it counts for and says it is a descriptive rate, not a verdict.
3. **Given** a cadence finding, **Then** its convention names section 11 and says it is a classification.

---

### User Story 2 - Rules that cannot apply are marked (Priority: P1)

Rules that did not run on this input are listed as "not applicable" with the reason the checker gave (no chord map, no
key, input out of scope with its cause, and so on); rules that ran and found nothing are listed as "clean".

**Why this priority**: the other half of the acceptance ("inapplicable marked").

**Independent Test**: a two-voice note list without a chord map lists `vl.unresolved_seventh` as not applicable "no_chord_map" and `vl.spacing_upper` as not applicable "no_upper_pair".

**Acceptance Scenarios**:

1. **Given** a rule-level not-applicable entry, **Then** the rule appears once as not applicable with its reason and cause.
2. **Given** a tick-level not-applicable entry, **Then** it is listed under the rule with its bar and beat, and the rule keeps its own outcome.
3. **Given** a planted report that drops a not-applicable rule, or a finding without located notes or version, **Then** the test rejects it.

### Edge Cases

- A song with no findings: the report lists every selected rule as clean or not applicable; no finding entries.
- `--rules` selects a subset: only the selected rules are listed.
- A checker refusal (for example a voice that is not monophonic): the report carries the refusal and lists no rules for that family.
- Note lists (`--notes`) carry no part names: the voice names of the list are used.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The report is opt-in on the theory check; without it the check's output is byte-identical to today.
- **FR-002**: Each finding entry MUST name: rule id, convention (definitions document, version and section, with the section title), scope (sourced | convention | metric | classification), definitions version and hash, and the located notes.
- **FR-003**: A located note MUST give part (voice name and track), pitch (number and name), tick, bar and beat, taken from the finding's own evidence; nothing is re-measured.
- **FR-004**: Each selected rule MUST appear in a rule list with outcome findings, clean or not applicable; not applicable carries the checker's reason and cause.
- **FR-005**: The report changes no checker result, finding, metric value or stored song, and contacts no provider.
- **FR-006**: No metric registry row, metric value or CHART input changes.

### Key Entities

- **Report entry**: rule id, convention, scope, version, hash, located notes, severity as the checker gave it.
- **Rule line**: rule id, outcome, reasons.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the fixture songs every finding entry has all fields of FR-002 and at least one located note, and every selected rule has exactly one rule line (backlog.mg_2994.ac01_report_named_located).
- **SC-002**: Planted reports (one finding without its version, one without located notes, one rule missing from the rule list) are all rejected (backlog.mg_2994.ac01_planted).
- **SC-003**: The check without the report equals today's goldens (cli.r6_theory_check, cli.studio_theory_details).
- **SC-004**: The report adds under 50 ms to the check of a fixture song.

## Assumptions

- AC-1..AC-6 state one oracle; one positive and one planted test cover all six.
- The convention text comes from a fixed table of rule id to section in the frozen definitions files; the files are not changed.

## Notes

- **GUI split (studio window slot)**: showing the report in the studio's theory view is a separate split.
