# Feature Specification: MG-3323 Hook and theme return realised (DRAFT-03d)

**Feature Branch**: `feat/r7-g096-studio-cli`

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "Full-review group DRAFT-03d (3 asks, pg CX002-0021, CX011-0016, CX013-0294): matched bars from note content (not motif tags), list of sections searched, plan-label-only false positive. AC-1: a hook that returns is located (bars 1-2 recur in bars 17-18: the entry cites 17-18). AC-2: a hook that never appears is unrealised with the sections searched ("not found; searched verse, chorus")." Source draft: DRAFT-03d (docs/lab/engineering/idea-inventory/cluster-drafts/drafts-002.md at c16e2d982b). Residual of MG-3831 (pass), which already finds every place where a recorded theme or the declared hook is played, read from the notes (`studio melody recurrence`, report mg.hook_recurrence/1).

## Clarifications

### Session 2026-12-22

- Q: Which place is the "first" when a theme is played in several parts at once? → A: The place that starts earliest in the song (ties: lower track); a later place is one that starts in a bar after the first place's last bar (recommended default, autonomous run).
- Q: Which sections are "searched"? → A: Every section of the song, the one holding the first place included, named by type (recommended default).
- Q: Are the entries printed as text as well as in the report? → A: They are in the report only (the studio command prints the report); no new text output (recommended default).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A returning hook is located (Priority: P1)

A musician's plan says the hook returns. The recurrence report has one plain entry per theme and for the hook: found, and the bars where it comes back, read from the notes.

**Why this priority**: AC-1, and the first ask of all three traces: matched bars come from note content.

**Independent Test**: A song whose hook is played in bars 1-2 and again in bars 17-18: the hook's return entry is found with bars 17-18, and the summary reads `found in bars 17-18`.

**Acceptance Scenarios**:

1. **Given** a hook in bars 1-2 played again in bars 17-18, **When** the report is made, **Then** the hook's entry is found, its bars are 17 and 18, and its summary is `found in bars 17-18`.
2. **Given** the same song with every theme tag removed from the notes, **When** the report is made, **Then** the entry is still found in bars 17-18 (tags are not needed).

---

### User Story 2 - A hook that never comes back says where it was looked for (Priority: P1)

The plan says the hook returns, but the notes never play it again. The entry reads not found and lists the sections searched.

**Why this priority**: AC-2 and the second and third asks: the list of sections searched, and no "realised" from the plan label alone.

**Independent Test**: A song whose hook is played once, in a verse/chorus form: the entry reads `not found; searched verse, chorus`.

**Acceptance Scenarios**:

1. **Given** a hook played only in bars 1-2 of a song with sections verse, chorus, verse, chorus, **When** the report is made, **Then** the entry is not found and its summary is `not found; searched verse, chorus`.
2. **Given** a song whose later notes carry the theme's tag but whose pitches never restate it (the plan label only), **When** the report is made, **Then** the entry is not found (the draft's failing fixture: "realised" from the label).

### Edge Cases

- A theme or hook played only once is not found; played in several later places, its bars are listed once each, in order, as ranges ("found in bars 9-10, 17-18").
- Sections searched are named by section type, each once, in song order; a song without sections reads `not found; searched the whole song`.
- A hook that is not declared or not played (MG-3831 states not_declared, mark_empty, not_played) gets no return entry; the existing state says why.
- A theme that cannot be checked (fewer notes than the minimum) gets an entry not found with summary `not checked: <reason>`.
- The report stays read-only: the song is not changed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The recurrence report MUST add one return entry per recorded theme, in recorded order, then one for the declared hook when it is measured.
- **FR-002**: An entry MUST be found exactly when the notes play the theme (or hook) again after its first place: a place, as MG-3831 finds them from the notes, that starts in a bar after the last bar of the first place (the place that starts earliest; ties: lower track).
- **FR-003**: A found entry MUST list the bars (1-based) covered by every later place, each once, ascending, and a summary `found in bars a-b, c-d` (one range per run of consecutive bars).
- **FR-004**: A not-found entry MUST list the section types searched (every section of the song, each type once, in song order) and the summary `not found; searched <types joined by ", ">`, or `not found; searched the whole song` without sections.
- **FR-005**: Tags on notes MUST never make an entry found: only places read from the pitches and rhythm count.
- **FR-006**: The entries MUST be part of the report printed by `studio melody recurrence` as an added list; every existing field keeps its value.
- **FR-007**: Nothing is sent; the song is not changed.

### Key Entities

- **Return entry**: name (theme name or "hook"), kind (theme or hook), found, bars, sections searched, summary.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The bars 1-2 / 17-18 hook reads found in bars 17-18, with and without tags.
- **SC-002**: The once-played hook reads `not found; searched verse, chorus`; the label-only song reads not found.
- **SC-003**: Every field of the existing report is unchanged for the existing check songs (only the added list differs).

## Assumptions

- "Hook" is the hook MG-3831 declares (marked by hand, a theme named hook, else the first theme).
- The schema name mg.hook_recurrence/1 is kept: the list is added, nothing is renamed or removed.
- No golden file holds this report's output (checked in research); the studio command catalogue text changes for the added field.
