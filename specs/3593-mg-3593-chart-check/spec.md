# Feature Specification: chart_check, the read-only MG Chart check (design v2 F1)

**Feature Branch**: `feat/mg-3593-chart-check`
**Created**: 2026-12-14
**Status**: Draft
**Ledger**: MG-3593 is reserved for F1 but not yet bound (`mg_ledger bind` is not possible yet); the lead binds it when
the id is allocated in the ledger.
**Input**: PM design v2 (STEER.md on steer/codex, 2026-12-14 16:50 and 16:56 EST), Codex 2e904db23 and 17:18 EST, owner
decision 99 ("each the recommended option"): F1 builds tonight; the free tests run as soon as F1 exists.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Check one chart and see every located problem (Priority: P1)

An AI composer (through MCP) or a person (through the studio command) hands in MG Chart text of one dialect and gets back
every problem with its line and column span, a stable code, a severity and the phase that found it, plus a short summary
and one verdict: accepted or not.

**Why this priority**: The research proposal (E1, C4) shows the chart errors are the kind a checker finds exactly and the
model finds unreliably. Nothing else in F2-F8 works without this.

**Independent Test**: Check the two committed fixtures (industrial 035, funk 002) and copies with one planted fault each.

**Acceptance Scenarios**:

1. **Given** a chart with an unreadable note on line N, **When** it is checked, **Then** a finding with code
   `chart.syntax.note`, severity `error`, phase `read` and line N is returned and the chart is not accepted.
2. **Given** a drum row naming a drum the dialect does not have, **When** checked, **Then** the finding is
   `chart.instrument.unknown_drum` at that line.
3. **Given** a chart with no problems, **When** checked, **Then** it is accepted with zero errors; notes and warnings never
   change the verdict.
4. **Given** the same text and dialect, **When** checked through MCP `chart.check` and through `studio chart check`,
   **Then** both return the same findings, codes, spans, counts and verdict.

### User Story 2 - Measure F1 acceptance over the 400 delivered songs (Priority: P1)

An engineer runs the check over the corpus manifests (MG-3574) and gets a table that keeps the raw reply, the effective
source and F1 acceptance apart, with totals per dialect and the research controls.

**Independent Test**: A temporary manifest of the two fixtures gives one row each, with the columns and totals filled.

**Acceptance Scenarios**:

1. **Given** manifests, **When** `studio chart check-corpus` runs, **Then** each song row reports, separately for the raw
   reply and the effective source: errors, warnings, notes, the first error code and line, and accepted yes/no.
2. **Given** the run, **Then** totals are reported per dialect and overall, with `raw_from=source` rows counted apart
   (their raw reply is the source and cannot show repair), industrial songs 001-014 (older PART form) apart, and the
   check rules version printed in every row and the result.

### User Story 3 - Planted faults prove the check finds what it should and nothing else (Priority: P1)

Test code plants one known fault into each of 20 copies (10 per dialect) chosen by a fixed seed, keeps the unplanted twin
as the control, and plants the three documented funk variants, which must not be flagged as errors.

**Acceptance Scenarios**:

1. **Given** 20 planted copies, **Then** every planted code is found at its planted line (20 of 20).
2. **Given** the 20 controls, **Then** no planted copy has a new error at any line other than the planted line and lines
   the fault itself makes unreadable (reported separately); the controls themselves are unchanged.
3. **Given** the three documented variants (bracket chord in an `N` line, a mark after an `M` length, `O` in a drum grid,
   funk), **Then** no new error is reported against the control.

### Edge Cases

- Text the reader cannot finish (a fatal reading, an uncaught builder exception): one `chart.fatal` error at the line, not
  accepted.
- Missing `END OF SONG`: `chart.syntax.truncated` error at song level.
- Expansion stops (a KIT pitch that is no drum): `chart.expand.unknown_drum_pitch`, phase `expand`, error.
- Empty text, oversize text (MCP limit 262144 characters), unknown dialect: refused with a typed error, nothing checked.
- A finding list longer than the cap: the first 500 findings are listed in order and the total is reported.
- Holdout paths in any argument or manifest row: refused before any file is read.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The reader's diagnostic MUST carry a stable code (`chart.<area>.<name>`), a severity (`error`, `warning`,
  `note`) and a phase (`read`, `expand`, `check`), assigned in one place, without changing the builder's wording or any
  rebuilt music (parity unchanged).
- **FR-002**: One check MUST read the text, expand it with the existing timing rules, and return every finding in order
  with span (line, column, end column; line 0 at song level), excerpt, wording, code, severity and phase; a summary
  (patterns, sections, bars, lanes used, END OF SONG seen); counts per severity; and the verdict accepted = no error.
- **FR-003**: The check MUST carry a fixed rules version (`mgchart-check/1`) beside the timing rules version; a change to
  codes or severities gets a new version.
- **FR-004**: Lane range and articulation checks MUST plug in through an optional, versioned lane manifest (lane, lowest
  and highest playable pitch, articulations, kit revision). Without one, or for a lane whose capability is unknown,
  range is reported `unassessed`, never as passed and never as a fault. Only a proven violation is an error. The
  manifest itself comes from MG-3591's lane wiring: a manifest lane is the dialect's lane code or a score lane named by
  MG-3591's rule (a unique track name or `id:<n>`, MCP schema `laneRefSchema`); an unresolved reference is the warning
  `chart.lane.unresolved`. A DAW lane layout (`mg.daw_layout/1`) may supply ranges through the lane export
  (`studio chart check --layout`); for a lane both name, the manifest wins for each field it names (an entry with only
  articulations keeps the layout's range). A lane with one bound is checked on that side only and keeps the range
  `partial`. MCP takes the manifest as the optional inputs `lanes`, `kit_revision` and `version`.
- **FR-005**: MCP MUST offer `chart.check` as a read-only tool (source text and dialect in, the check result out), with no
  file, network or provider access; role tool lists are not changed by this feature.
- **FR-006**: `studio chart check <file> --dialect <industrial|funk>` MUST return the same result object as the MCP tool.
- **FR-007**: `studio chart check-corpus <manifest.tsv>... --out <table.tsv>` MUST write one row per song with raw-reply and
  effective-source check columns kept apart, and report totals per dialect, overall, `raw_from=source` apart and
  industrial 001-014 apart.
- **FR-008**: Both studio commands read only, write nothing but `--out`, refuse an existing `--out` without `--overwrite`,
  and refuse holdout paths.

### Key Entities

- **Finding**: code, severity, phase, span, wording, excerpt.
- **Check result**: rules version, dialect, verdict, counts, findings (capped list plus total), range status, summary.
- **Lane manifest** (hook): version, kit revision, per lane: lowest and highest pitch and articulations, each optional.

## Success Criteria *(mandatory)*

- **SC-001**: 20 of 20 planted faults found with code and line; zero new errors on the 20 controls; zero errors from the
  three documented variants.
- **SC-002**: For every chart checked in the tests, the MCP result equals the studio result.
- **SC-003**: The 400-song table reports F1 acceptance of raw replies and effective sources as separate counts per dialect,
  with the controls of US2, and every row counted once.
- **SC-004**: The parity tests of MG-3570..3574 are unchanged and still pass.

## Assumptions

- Process outcomes only; no claim about music quality (RP-242 rule 13).
- Findings that the builder accepted (overlaps, unused patterns, empty bars) stay warnings or notes; the bookkeeping
  mismatches of C4 (hits against notes, steps against whole bars) are errors because the written chart and the built
  music disagree.
- Melody-craft observations (arpeggio-only leads, THEME loop length) are later notes, not part of this slice.
- The 400 corpus tables stay outside the repository (`C:/GIT/MidiGenesis-tmp/f1-corpus/`).
