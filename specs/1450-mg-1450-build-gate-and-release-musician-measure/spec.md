# Feature Specification: A brief selects the preset of its own genre, offline

**Feature Branch**: `feat/specs-done-b-0101`

**Created**: 2027-01-01

**Status**: Done earlier under MG-634; this spec was written afterwards

**Input**: MG-1450, AC-1: "map brief genre preset offline: briefs map to matching genre presets, not one default" [fail:
every brief maps to the pop preset].

## Background

Nothing is built under this id. MG-634 ("prompt aliases and analysis profiles") did the work and has a spec of its own,
`specs/634-mg-634-prompt-aliases-and-analysis-profiles`. The ledger name ("build, gate and release, musician: measure")
names the wrong subject; the ledger notes say so too. This spec follows the acceptance text.

## Clarifications

### Session 2027-01-01

Autonomous run: recommended defaults taken, nobody was asked.

- Q: What counts as a matching preset? → A: The preset whose own name or listed everyday word stands in the brief. With several, the first in the text wins and the others are named.
- Q: May a brief without a genre word use a default? → A: Yes, if the person is told. AC-1 forbids one default for every brief, not a default as such.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Name a genre and get its preset (Priority: P1)

A musician writes a short brief without any AI connected, and the song is planned with the preset of the genre named.

**Why this priority**: with one preset for all briefs, every offline song would have the same style.

**Independent Test**: give three briefs of three genres and compare the presets chosen.

**Acceptance Scenarios**:

1. **Given** no AI provider, **When** the briefs "lofi", "boom bap" and "pop" are read, **Then** three different presets are
   chosen: lofi hip hop, boom bap and pop.
2. **Given** the brief "boom bap beat", **When** the offline planner makes the plan, **Then** the plan has the boom bap
   preset and the report names it.
3. **Given** a brief without a genre word ("a song about the sea"), **When** it is read, **Then** the default preset is
   used and a notice says that no genre word was found.

### Edge Cases

- A word that only contains a genre word ("popcorn", "trapped") selects nothing.
- Spelling differs ("Lo-Fi", "LOFI", "lo fi"): the same preset.
- Two genres in one brief ("jazz and rock fusion"): the first wins, the second is named as also matched.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A brief that names a genre MUST select the preset of that genre, without a network connection.
- **FR-002**: Every preset in the catalogue MUST be reachable by its own name.
- **FR-003**: The offline plan MUST use the selected preset and its report MUST name it.
- **FR-004**: A brief without a genre word MUST use the documented default and MUST say so.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Three briefs of three genres give three different presets.
- **SC-002**: 100% of the catalogued presets are selected by their own name.
- **SC-003**: If every brief gave the pop preset, the check would fail on the first brief of another genre.

## Assumptions

- The failure named in AC-1 isn't planted: this is none of the five areas that still need one (decision 494). SC-003 rests
  on reading the check.
- Whether the song then sounds like its genre is not part of this id.
