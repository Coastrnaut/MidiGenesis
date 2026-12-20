# Feature Specification: Section overrides produce the planned track activity (MG-1967)

**Feature Branch**: `feat/g012-mgl`

**Created**: 2026-12-19

**Status**: Draft

**Input**: User description: "MGL section overrides realised (guard). AC-1: Mute, entry and density overrides on a section produce the planned track activity in the compiled song. Test mgl.section_overrides [fail: A muted track still sounds.]" Source CAP-0411 (part 1), actor system, artifact MGL plan and diagnostics. Dropped AC-4 (merged with CAP-0410).

## Clarifications

### Session 2026-12-19

- Q: What does "the same plan compiled without density" keep? → A: Everything else (seed, ARRANGE ENERGY, tension, themes, patches); only every track DENSITY and every IN-override DENSITY are removed, so the difference is the density alone.
- Q: When a section name repeats, which cell does an override belong to? → A: Overrides are by section name, so each repeat of the name is its own cell with the same planned state (lead default).
- Q: Does a planned-playing cell with no notes count as a violation? → A: No; an engine may rest, and the guard is about silences and thinning the plan asked for, not about notes it did not promise.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - What the plan says plays is what plays (Priority: P1)

A plan writer (a person or an AI) silences a track in one section (`IN VERSE { MUTE }`), lets a track enter only in later sections (`SECTIONS CHORUS, OUTRO`, or `PARAM energy_entry` under `ARRANGE ENERGY`), and thins a track in one section (`IN VERSE { DENSITY 0.5 }`). The product gives a per-track, per-section report of the planned activity next to the realised activity of the compiled song, and names every cell where they disagree. A muted track that still has a note starting in its muted section is a violation.

**Why this priority**: It is the whole guard; the planned arrangement must be the heard arrangement.

**Independent Test**: Planted plans with mute, entry and density overrides are compiled; the report has no violation and shows silent cells with zero onsets and thinned cells with fewer notes than unthinned (`mgl.section_overrides`).

**Acceptance Scenarios**:

1. **Given** a plan whose track LEAD has `IN B { MUTE }`, **When** the report is built, **Then** the cell (LEAD, B) is planned `silent` with reason `muted`, has zero realised onsets, and is not a violation.
2. **Given** a track with `SECTIONS B`, **When** the report is built, **Then** its cell in section A is planned silent with reason `not_in_sections`, zero onsets.
3. **Given** `ARRANGE ENERGY`, a section with ENERGY 0.2 and a track with `PARAM energy_entry = 0.6`, **When** the report is built, **Then** that cell is planned silent with reason `below_energy_entry`, zero onsets.
4. **Given** `IN B { DENSITY 0.5 }`, **When** the report is built, **Then** the cell is planned `playing` with density 0.5, and its realised notes are no more than the notes of the same cell compiled without density, and fewer when that compile has two or more notes; `DENSITY 0` gives zero notes.
5. **Given** a planted report in which a muted cell has a note starting in it, **When** violations are computed, **Then** the cell is a violation `silent_cell_sounds` (the test's fail case).

### Edge Cases

- A note that starts in an earlier section and is still sounding when a muted section starts belongs to the earlier section; it is counted as carried, never as a violation.
- A plan that does not compile: the report carries the compile diagnostics and no cells.
- A theme track (no ENGINE) with a density override: density applies only to ENGINE cells; the planned density is reported but not checked (reason `density_not_applied_to_theme`).
- Repeated sections with the same name are separate cells (by section position).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The report MUST list every (track, section position) pair of the plan with its planned state: `silent` with a reason (`muted`, `not_in_sections`, `below_energy_entry`) or `playing` with its planned density (absent = 1).
- **FR-002**: The report MUST give, per cell, the realised note count and onset count of notes starting inside the section in the compiled song (same seed), and the carried count (notes starting before the section and ending after its start).
- **FR-003**: For a playing ENGINE cell with planned density below 1, the report MUST give the realised note count of the same plan compiled without any density (same seed).
- **FR-004**: A cell MUST be a violation when: it is planned silent and has any note starting in it (`silent_cell_sounds`); its density is 0 and it has a note (`density_zero_sounds`); or its density is below 1 and it has more notes than the compile without density, or the same number when that compile has two or more notes (`density_not_thinned`).
- **FR-005**: The report MUST be deterministic for a plan and a seed, Qt-free and offline, and MUST NOT change any compile output or existing command output.
- **FR-006**: The report MUST offer a text form (one line per violation, or "no violations") and a JSON form.

### Key Entities

- **Activity cell**: track, section name, section position, planned state, reason, planned density, realised notes, onsets, carried, unthinned notes, violation code.
- **Activity report**: seed, cells, violations, compile diagnostics, ok flag.

## Success Criteria *(mandatory)*

- **SC-001**: On the planted plans, 100% of muted, not-entered and energy-rested cells have zero note starts and no violation.
- **SC-002**: Every thinned ENGINE cell has fewer notes than its unthinned compile (when that has two or more notes).
- **SC-003**: A planted report with a sounding muted cell yields exactly one `silent_cell_sounds` violation.

## Assumptions

- "Entry" covers both ways a track enters late in MGL: a `SECTIONS` list that leaves early sections out, and the `energy_entry` parameter under `ARRANGE ENERGY` (MG-3756).
- The report is a library function used by the guard test; a CLI or MCP surface is not part of this id (no existing MGL output changes, so no grammar or versioning change).
- Track names in the compiled song equal the plan's TRACK names.
