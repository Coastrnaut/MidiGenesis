# Feature Specification: MG-2994 Theory check report: convention, version and located notes per finding

**Feature Branch**: `feat/spec-ahead-10` (spec directory `2994-mg-2994-cap-evaluation-metrics-theory-check-report-eng`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2994: the theory check report names, for each finding, the rule's convention, the definitions version and the located notes; rules that cannot apply are marked; planted runs where this does not hold must be rejected."

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is a documented, reversible default chosen by the agent, not an owner approval.

- Q: How is the report asked for? → A: A new boolean option `--report` on `studio theory check` (like MG-2700's `--details`); the result then carries one added field `report` (schema `mg.theory.check_report/1`) and every other field is unchanged.
- Q: Which version does a metric-reading finding name? → A: Its formula version ("voice.* formulas version 1") and no definitions hash, because the metric reading has none; its scope is "metric".
- Q: Where do located notes come from? → A: From the finding's own fields and evidence (voices, tracks, `from`/`to` pitches and ticks, or the single pitch and tick); bar and beat are computed from the tick and the song's meter, as the finding's own bar and beat are. A finding whose evidence holds no pitch gives one located note per voice with the finding's tick and no pitch, marked "pitch not recorded".
- Q: How are pitch names spelled? → A: Sharps with octave, middle C = C4 (the product's existing note-name helper).

### Session 2026-12-23

- Q: Which scopes can a finding entry name in User Story 1? → A: The four of FR-002: sourced, convention, metric or classification (cadence entries are classifications); repair from the independent reader (reader acac, 2026-12-23, requirements.md #6).

### Session 2026-12-31

- Q: The song is read for cadences twice (from its notes and from its chord map), and a cadence entry shows neither its reading nor its
  kind. What does it say? → A: both: `kind` (the check's own subtype) and `reading` (`realised_notes` or `chord_map`). A not-applicable
  reason of the cadence rule that comes from one reading names it too, because one reading can lack what the other has. A reason for the
  whole rule (a note list, which is never read for cadences) comes from no reading and names none. No new text.

## User Scenarios & Testing *(mandatory)*

`studio theory check` (MG-757) returns the canonical checker reports: each located finding carries its rule id, the
definitions hash, a scope inside its evidence and pitches with ticks. A reader still has to know which written convention
a rule id stands for, which definitions version was read, and which notes (part, pitch, bar and beat) are meant; rules
that did not run are only visible as an outcome word. Six review asks (CX015-0035, -0151, -0197, -0201, -0203 and
-0221) ask for the same thing: one readable report.

### User Story 1 - Each finding says what rule, which version and which notes (Priority: P1)

A producer runs the theory check with the report and reads, for every finding, the convention it applies (for example
"theory definitions v1 section 3: parallel fifths"), whether it is a sourced rule or a convention observation, the
definitions version and hash, and the notes it is located at (part, pitch name, bar and beat).

**Why this priority**: it is the whole acceptance (AC-1..AC-6 are the same ask).

**Independent Test**: a fixture song with one parallel fifth between soprano and bass at bar 3 beat 1 gives one report
entry naming `vl.parallel_fifths`, "theory definitions v1, section 3", scope "sourced", version 1, the v1 hash and two
located notes per step (from and to).

**Acceptance Scenarios**:

1. **Given** a song with findings, **When** the check runs with the report, **Then** every finding entry names its rule id, convention text, scope (sourced, convention, metric or classification), definitions version and hash, and at least one located note.
2. **Given** a metric-reading finding (`metric.voice.*`), **When** the report is made, **Then** its convention names the metric it counts for and says it is a descriptive rate, not a verdict.
3. **Given** a cadence finding, **When** the report is made, **Then** its convention names section 11 and says it is a classification, and the entry names its kind and
   the reading that it comes from.

---

### User Story 2 - Rules that cannot apply are marked (Priority: P1)

Rules that did not run on this input are listed as "not applicable" with the reason the checker gave (no chord map, no
key, input out of scope with its cause, and so on); rules that ran and found nothing are listed as "clean".

**Why this priority**: the other half of the acceptance ("inapplicable marked").

**Independent Test**: a two-voice note list without a chord map lists `vl.unresolved_seventh` as not applicable "no_chord_map" and `vl.spacing_upper` as not applicable "no_upper_pair".

**Acceptance Scenarios**:

1. **Given** a rule-level not-applicable entry, **When** the report is made, **Then** the rule appears once as not applicable with its reason and cause.
2. **Given** a tick-level not-applicable entry, **When** the report is made, **Then** it is listed under the rule with its bar and beat, and the rule keeps its own outcome.
3. **Given** a planted report that drops a not-applicable rule, or a finding without located notes or version, **When** the test checks it, **Then** the test rejects it.
4. **Given** a song on which one cadence reading or both give a not-applicable reason, **When** the report is made, **Then** each such reason
   names its reading, and there are as many per reading as in the check's own report. **Given** a note list, **When** the report is made, **Then** the one reason of the
   cadence rule (`notes_input`) names no reading.

### Edge Cases

- A song with no findings: the report lists every selected rule as clean or not applicable; no finding entries.
- `--rules` selects a subset: only the selected rules are listed.
- A checker refusal (for example a voice that is not monophonic): the report carries the refusal (code and message) and lists that family's rules with outcome refused.
- Note lists (`--notes`) carry no part names: the voice names of the list are used.
- A finding whose evidence holds no pitch: one located note per voice at the finding's tick, marked "pitch not recorded".

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The report is opt-in on the theory check (`--report`); without it the check's output is byte-identical to today.
- **FR-002**: Each finding entry MUST name: rule id, convention (definitions document, version and section, with the section title), scope (sourced | convention | metric | classification), definitions version and hash (metric findings: formula version, no hash), and the located notes. A cadence entry MUST also
  name its kind and its reading, as the check gives them. Each entry carries the severity that the checker gave. A not-applicable reason of
  the cadence rule MUST name its reading when it comes from one reading; a reason for the whole rule names none.
- **FR-003**: A located note MUST give part (voice name and track), pitch (number and name), tick, bar and beat, taken from the finding's own evidence; nothing is re-measured.
- **FR-004**: Each selected rule MUST appear once in a rule list with the check's own rule outcome (findings, classified, clean, not applicable or refused); not applicable carries the checker's reason and cause, and tick-level entries also their bar and beat.
- **FR-005**: The report changes no checker result, finding, metric value or stored song, and contacts no provider.
- **FR-006**: No metric registry row, metric value or CHART input changes.

### Key Entities

- **Report entry**: rule id, convention, scope, version, hash, located notes, severity as the checker gave it.
- **Rule line**: rule id, outcome, reasons.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the fixture songs every finding entry has all fields of FR-002 and at least one located note, and every selected rule has exactly one rule line (backlog.mg_2994.ac01_report_named_located). On main-01 the not-applicable reasons of the cadence rule are as many per reading as in the check's report, and each names its reading.
- **SC-002**: Planted reports (one finding without its version, one without located notes, one located note without its track, one rule missing from the rule list, one cadence entry without its kind, one without its reading) are all rejected, 6 of 6 (backlog.mg_2994.ac01_planted).
- **SC-003**: The check without the report equals today's goldens (cli.r6_theory_check, cli.studio_theory_details).
- **SC-004**: The report adds under 50 ms to the check of a fixture song.
- FR-006 has no measure of its own: the report only reads the check's result, so no registry row, metric value or CHART input can change;
  SC-003 holds the check's own output.

## Assumptions

- AC-1..AC-6 state one oracle; one positive and one planted test cover all six.
- The convention text comes from a fixed table of rule id to section in the frozen definitions files; the files are not changed.

## Notes

- **GUI split (studio window slot)**: showing the report in the studio's theory view is a separate split.
