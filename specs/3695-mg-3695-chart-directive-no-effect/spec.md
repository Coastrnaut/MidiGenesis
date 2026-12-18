# Feature Specification: CHART 3 warning for directives with no MIDI effect

**Feature Branch**: `feat/mg-3645-migrations-3695`
**Created**: 2026-12-18
**Status**: Draft
**Input**: ledger MG-3695 (allocated in 4fd4b284b, predecessor MG-3682). The lead's brief (2026-12-18): the CHART 3-only
warning `chart.directive.no_effect` for SOUND, PROGRAM and any directive the MG-3682 reference lists as having no MIDI
effect. CHART 2 output stays byte-identical and the MIDI is unchanged in both versions. The code is added to the
refusal table in docs/mgl/chart.md, and core.chart_reference stays green.

## Background

The MGChart format reference (docs/mgl/chart.md, MG-3682) lists two directives that a chart may contain but that write
nothing into the MIDI:

- **`header.sound`** (`SOUND <lane or KIT> ...`): the line is checked and then forgotten. No program, volume or pan event
  is written.
- **`pattern.program`** (`PROGRAM <anything>`): no program change is written. It already gives the note
  `chart.note.program` in every version.

The two other entries whose Effect is "none" are `take.overlap` and `other.unknown`. Both are refused lines that already
give errors, so they are not directives a chart can use.

A writer (a person, or Claude making a chart) who adds a SOUND line expecting a sound change gets no sign that nothing
happens. In CHART 3 the checker should say so.

## Clarifications

### Session 2026-12-18

Autonomous run. Each answer is the recommended default, recorded as a reversible lead-side decision.

- Q: Which directives get the warning?
  → A: Exactly the accepted directives whose reference entry gives Effect "none": `header.sound` and `pattern.program`.
  Refused lines keep their errors and get no warning.
- Q: Does PROGRAM still give its note `chart.note.program` in CHART 3?
  → A: Yes, unchanged in every version. In CHART 3 the warning is added beside it.
- Q: Does a SOUND line that has an error also get the warning?
  → A: No. The warning is given only for a line that reads cleanly. A line with an error keeps only its error.
- Q: Does the check's rules version change?
  → A: Yes, for CHART 3 only: `mgchart-check/5` becomes `mgchart-check/6`. The code table's own rule says that a code
  change is a new check rules version. CHART 1 (`/3`) and CHART 2 (`/4`) stay unchanged. This supersedes, for CHART 3
  checks, the literal id in gated MG-3620 FR-19. That spec is not edited, and the change is recorded here and in the
  ledger note.
- Q: Can the warning hold a song in the factory?
  → A: No. A checker warning is a remark (`factory.judge.warnings`) under every rule set, never a hold.
- Q: Does the warning change acceptance or any command's exit code?
  → A: No. Acceptance, and the exit codes of the chart commands, depend on errors only. A chart that was accepted stays
  accepted with the same exit code.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A writer learns that a SOUND or PROGRAM line does nothing (Priority: P1)

A CHART 3 chart has a `SOUND BASS 34 vol=100` line and a `PROGRAM 30` line in a pattern. The check gives a warning
`chart.directive.no_effect` for each, naming its line. The MIDI built from the chart is the same as it would be without
the warnings.

**Independent test**: check a planted CHART 3 chart and compare the MIDI with and without the two lines.

**Acceptance Scenarios**:

1. **Given** a CHART 3 chart with a clean SOUND line, **When** it is checked, **Then** there is one warning
   `chart.directive.no_effect` on that line, and the chart is still accepted.
2. **Given** a CHART 3 chart with a PROGRAM line in a pattern, **When** it is checked, **Then** there is one warning
   `chart.directive.no_effect` and the note `chart.note.program`, both on that line.
3. **Given** a CHART 3 SOUND line with a value outside 0..127, **When** it is checked, **Then** it gives
   `chart.range.value` (error) and no warning.
4. **Given** the same chart with and without its SOUND and PROGRAM lines, **When** each is built, **Then** the MIDI
   bytes are identical.

### User Story 2 - Earlier versions are unchanged (Priority: P1)

**Acceptance Scenarios**:

1. **Given** a CHART 2 (or CHART 1) chart with the same SOUND and PROGRAM lines, **When** it is checked, **Then** the
   check output is byte-identical to before this feature: no new warning, the same rules id (`/4` or `/3`), the same
   counts.
2. **Given** any chart, **When** it is built, **Then** the MIDI is byte-identical to before this feature.

### User Story 3 - The reference names the code (Priority: P2)

**Acceptance Scenarios**:

1. **Given** docs/mgl/chart.md, **When** it is read, **Then** the refusal table lists `chart.directive.no_effect` as a
   warning in CHART 3. The `header.sound` and `pattern.program` entries name it under Refusals, and the
   core.chart_reference check passes.

### Edge Cases

- **A SOUND line with an unknown lane or option**: only its error.
- **Several SOUND lines**: one warning each.
- **A PROGRAM line in a drum pattern**: the same warning; the reference accepts PROGRAM in every pattern.
- **A factory song with such a line**: one more checker warning, recorded as a remark. Its state is never held.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: In a CHART 3 chart, each `SOUND` line that reads cleanly and each `PROGRAM` line MUST give exactly one
  diagnostic with code `chart.directive.no_effect`, severity warning, located on that line. Its message says the line
  writes nothing into the MIDI.
- **FR-002**: The warning MUST NOT appear for CHART 1 or CHART 2 charts. Their check output stays byte-identical,
  including the rules ids `mgchart-check/3` and `mgchart-check/4`.
- **FR-003**: Building MIDI MUST be unaffected in every version. A chart's MIDI bytes are the same as before this
  feature.
- **FR-004**: CHART 3 checks MUST report rules `mgchart-check/6`.
- **FR-005**: The note `chart.note.program` MUST stay unchanged in every version.
- **FR-006**: The refusal table of docs/mgl/chart.md MUST list `chart.directive.no_effect` as a warning, with its
  condition. The Refusals fields of `header.sound` and `pattern.program` MUST name it, and core.chart_reference MUST
  pass.
- **FR-007**: A warning MUST never hold a song in the factory. It counts only toward the `factory.judge.warnings`
  remark. It MUST NOT change a chart's acceptance or any command's exit code.

### Key Entities

- **Diagnostic `chart.directive.no_effect`**: severity warning; CHART 3; located on the SOUND or PROGRAM line.

## Success Criteria *(mandatory)*

- **SC-001**: A planted CHART 3 chart with one SOUND and one PROGRAM line gives exactly two `chart.directive.no_effect`
  warnings, on those two lines.
- **SC-002**: The same lines in a CHART 2 chart give 0 new warnings, and the check output is byte-identical to the
  previous build's.
- **SC-003**: For both versions, the MIDI built with and without the two lines has the same sha256.
- **SC-004**: core.chart_reference and the existing chart check tests pass, with the CHART 3 rules id expectations
  moved to `/6`.

## Assumptions

- The reference's list of no-effect directives is the one at proto/1217 7128cadfb. A directive added to that list
  later needs its own change.
- Music's numbers are not moved. The warning changes no acceptance, no MIDI and no hold. A CHART 3 factory re-judge
  (MG-3680) will show the extra warning and the rules `/6` as rule-version drift, which is disclosed.
