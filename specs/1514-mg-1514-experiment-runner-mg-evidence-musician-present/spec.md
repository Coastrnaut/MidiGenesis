# Feature Specification: The song report says, per section, who wrote it, what changed and what is unknown

**Feature Branch**: `feat/w1-g004-evidence` (ledger id MG-1514)

**Created**: 2026-12-18

**Status**: Draft

**Input**: User description: "MG-1514 AC-1: The song report names, for each section, whether it was authored or written by
an engine, and lists the section's edit deltas and any unknowns. Test backlog.cap_0171.ac01_section_source_and_deltas
[fail: Sections have no source, or deltas are missing.] AC-3: merged into AC-1, no separate acceptance."

## Background

A factory song is an MG Chart: sections that place written patterns, literal takes, and lines that let the chart builder
make further notes from them (a DERIVE line in a section, a LAYER over sections). The builder already traces where each
built note came from (MG-3595). A musician reading a song cannot see, section by section, which notes were written in the
chart and which the builder made, nor what changed in each section since an earlier version of the chart.

## Clarifications

### Session 2026-12-18

Autonomous defaults (reversible decisions, nobody was asked).

- Q: What counts as "written by an engine"? → A: A note the chart builder makes on its own from another note (DERIVE lines
  and LAYERs). Written events and literal takes are authored.
- Q: A section with both? → A: Source `mixed`, with both counts; the two counts always add up to the section's notes.
- Q: What is compared for edit deltas? → A: Two chart versions the musician names (`--chart` and `--before`), section by
  name and occurrence, notes as (lane, position from the section start, pitch, length) on the written grid.
- Q: What is an unknown? → A: A fact the report cannot give: `no_earlier_version`, `new_section`, and at song level
  `unplaced_notes` and `removed_sections`. Unknowns are listed, never filled with a guess.
- Q: Is the chart's own syntax checked? → A: Only as far as the builder needs; a chart it cannot build is refused.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Read each section's source and changes (Priority: P1)

A musician runs the song report on a chart, optionally with an earlier version of the same chart. For every section the
report names the source (authored, engine, mixed or empty) with the number of authored and engine notes, the edit deltas
against the earlier version (notes added and removed, bar count changed) and the unknowns (what the report cannot tell).

**Why this priority**: it is the whole feature.

**Independent Test**: CTest `backlog.cap_0171.ac01_section_source_and_deltas`.

**Acceptance Scenarios**:

1. **Given** a planted chart with one section of written patterns only, one section that is a literal take and one
   section with a layer made from another lane, **When** the report runs, **Then** the first two sections are
   `authored`, the third is `mixed` with its engine-note count equal to the layer's notes, and every section has a source.
2. **Given** the same chart and an earlier version where one section had one note less and another section did not exist,
   **When** the report runs with the earlier version, **Then** the changed section lists 1 note added and 0 removed, the
   unchanged sections list 0 and 0, and the new section lists the unknown `new_section`.
3. **Given** no earlier version, **When** the report runs, **Then** every section lists the unknown
   `no_earlier_version` and no deltas are invented.

### Edge Cases

- A section without notes: source `empty`.
- Two sections with the same name: matched with the earlier version by name and occurrence (the second "Verse" with the
  second "Verse").
- A section of the earlier version that is gone: listed under `removed_sections` at song level.
- A chart the builder cannot build: refused with the builder's problem (`evidence.song_report.chart`).
- Notes whose section cannot be found from their trace: counted at song level as unknown `unplaced_notes`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mg_evidence song-report --chart FILE --dialect funk|industrial [--before FILE]` MUST build the chart with
  the product's chart builder and note traces, read-only, and report every section in chart order.
- **FR-002**: A built note MUST count as `authored` when it is a written event placed by a section statement or a literal
  take note, and as `engine` when the builder made it from another note (a DERIVE line or a LAYER).
- **FR-003**: Each section's source MUST be `authored` (only authored notes), `engine` (only engine notes), `mixed` (both)
  or `empty` (none), with both counts.
- **FR-004**: With `--before`, each section MUST list `deltas` {notes_added, notes_removed, bars_before, bars_after},
  notes compared as (lane, position from the section start, pitch, length) on the written grid (the builder's random
  timing looseness and loudness spread are a performance, not an edit, so velocity is not compared); a section missing
  from the earlier version gets the unknown `new_section` and no deltas.
- **FR-004a**: When the earlier chart cannot be read or built, the whole report MUST be refused
  (`evidence.song_report.chart`, naming the earlier chart); deltas are never given against a partial build.
- **FR-005**: Each section MUST list `unknowns` (empty when nothing is unknown); without `--before` it is
  `no_earlier_version`.
- **FR-006**: The report (schema `mg.evidence.song_report/1`) MUST be printed as a table without `--json`, as the envelope
  with it; nothing is written and nothing is sent.

### Key Entities

- **Section row**: name, occurrence, bars, source, authored_notes, engine_notes, deltas, unknowns.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Every section of the planted chart has a source (3 of 3), with counts that add up to the section's notes.
- **SC-002**: The planted one-note change is reported as exactly 1 added note in that section and 0 elsewhere.

## Assumptions

- "Engine" here is the chart builder that writes notes on its own from DERIVE and LAYER lines; notes of generator engines
  outside a chart are out of scope (the song is a chart).
- "Edit deltas" compare two chart versions the musician names; reading them from a factory record's attempts is a later
  step.
