# Feature Specification: All-voice rhythm-invariant screen mode

**Feature Branch**: `feat/mg-1241-1245-screen` (group branch; feature MG-1241)

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1241 (ledger scope): "studio screen gains an all-voice, rhythm-invariant mode built from the MG-687/MG-743
detector library, reported per representation." Source group PG-17 (product, reference screen); source keys P3-05,
CX015-0537. Nearest features: MG-669 (the screen command), MG-687 (all-voices lines), MG-743 (near-duplicate
representations), MG-675 (planted transforms).

## Context

The originality screen of MG-669 compares only the top line (highest note per onset) of each pitched track, with a
symbol that includes the rhythm. A reference melody hidden in the middle voice of a pad, or copied with a new rhythm,
is therefore clear today. The shared detector library already has the all-voices line split (MG-687) and the
near-duplicate representations (MG-743). This feature adds a screen mode that uses them, and reports the result for
each representation separately so a reader can tell which kind of copy was found. It is a measurement of shared
material, never a judgement of overlap risk or merit.

## Clarifications

### Session 2026-12-12

Autonomous run: each answer is a reversible lead decision (CLAUDE.md "work autonomously").

- Q: Which way is containment measured in a representation entry? → A: The share of the reference's set found in the
  candidate (shared / reference size), the same direction as the MG-669 overlap, so a short reference copied into a
  long song reaches 1 (FR-004).
- Q: Does the MCP tool `score.screen` gain the mode in this feature? → A: No; the mode is on the engine report builder
  and the studio CLI. MCP keeps its MG-669 contract (top mode); a later feature may add it (scope bound).
- Q: Does a representation hit change the outcome? → A: Yes, in `all_voice` mode the outcome is `hit` when any
  representation entry or the top-line overlap hits (FR-005); in `top` mode representations are not computed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A melody hidden in a middle voice is found (Priority: P1)

An experiment runner or agent screens a song whose pad carries a reference melody in its middle voice, under a
different top line. They run `studio screen --mode all_voice` and the report flags the reference in the all-voice
mode, naming the representation that found it.

**Why this priority**: it is the main gap of the top-line screen and the first acceptance row.

**Independent Test**: `core.screen_all_voice` builds the candidate from an MG-675 `inner_voice` planting of a
project-owned dev song and checks both modes.

**Acceptance Scenarios**:

1. **Given** a reference melody (the source passage of an MG-675 `inner_voice` planting of a synthetic dev song) and a
   candidate whose pad has an unrelated top voice, the planted inner-voice notes as its middle voice and a held bass,
   **When** the screen runs in `top` mode, **Then** the outcome is `clear` (the planted failure: today's screen misses it).
2. **Given** the same inputs, **When** the screen runs in `all_voice` mode, **Then** the outcome is `hit` and at least
   one representation entry for that source has `hit: true` with its representation named.

---

### User Story 2 - A re-rhythmed copy is named by the rhythm-invariant representation (Priority: P1)

A copy that keeps the pitches of a reference but changes the rhythm is flagged in the representation that ignores
rhythm, and the report says which representation that is.

**Why this priority**: second acceptance row; a combined score without the representation would not tell the reader
what kind of copy was found.

**Independent Test**: `core.screen_all_voice` uses an MG-675 `re_rhythm` level-4 planting (every inter-onset interval
changed).

**Acceptance Scenarios**:

1. **Given** a reference (the source passage) and a candidate holding the re-rhythmed planted notes, **When** the
   screen runs in `all_voice` mode, **Then** the representation entry `contour` (rhythm `invariant`) has `hit: true`
   and containment 1, and the report lists every representation separately (`interval` and `contour`), each with its
   own containment, never one combined number.
2. **Given** the same inputs, **When** the representation entries are read, **Then** each names `representation`,
   `rhythm` (`sensitive` or `invariant`), `transposition` (`invariant`), `n`, the library version and `voices: all`.

---

### User Story 3 - Unrelated material stays clear (Priority: P2)

A reference with no material in common stays clear in every representation, so the mode does not flag everything.

**Independent Test**: `core.screen_all_voice` and `cli.screen_all_voice`.

**Acceptance Scenarios**:

1. **Given** an unrelated dev reference, **When** the screen runs in `all_voice` mode on either candidate above,
   **Then** every representation entry for that source has `hit: false` and the source adds no hit to the outcome.
2. **Given** `studio screen --mode all_voice` on the MG-669 fixtures (song, transposed copy, unrelated), **When** it
   runs twice, **Then** the output is byte-identical, `mode` is `all_voice`, and the unrelated source is clear in every
   representation.
3. **Given** `--mode` with any value other than `top` or `all_voice`, **When** the command runs, **Then** it exits with
   the usage code 2 and prints no report.

### Edge Cases

- A reference or candidate line with fewer than n + 1 notes gives an empty representation set; its entry reports
  `known: false` and can never hit.
- Drum and percussion tracks are never screened in either mode.
- `top` stays the default; the default report keeps every MG-669 field and value, adding only `mode: "top"`.
- Voice crossing: each rank line follows the pitch rank, not the musical line (MG-687 known limit), and the report
  says so in its representation note.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The screen MUST accept a mode, `top` (default, the MG-669 screen unchanged) or `all_voice`; the CLI flag
  is `studio screen --mode top|all_voice`. Any other value is a usage error (exit 2, no report).
- **FR-002**: Every report MUST name its `mode`.
- **FR-003**: In `all_voice` mode the report MUST add one representation entry per source and per representation,
  computed by the shared detector library over every voice line of every pitched track (MG-687 voice lines,
  `voices: all`) of both the candidate and the reference: `interval` (pitch steps with rhythm class; rhythm
  sensitive) and `contour` (step directions; rhythm invariant).
- **FR-004**: Each representation entry MUST give `source`, `representation`, `rhythm`, `transposition`, `n`,
  `version`, `voices`, `known`, the reference set size, the shared count, `containment` (shared elements divided by
  the reference set size, rounded to 6 decimals; absent when `known` is false) and `hit` (containment at least the
  threshold).
- **FR-005**: In `all_voice` mode the outcome MUST be `hit` when the top-line screen or any representation entry hits,
  `clear` otherwise; the report's `representation_hits` lists the names of representations with at least one hit.
- **FR-006**: The same threshold (value and status) MUST apply to the top-line overlap and every representation.
- **FR-007**: The mode MUST stay read-only, offline (zero outbound connections, 0 USD), deterministic and Qt-free.
- **FR-008**: Reference files given to the CLI MUST be screened with all their tracks in `all_voice` mode (not only
  their top lines); inline references (MCP) are screened from the lines given.

### Key Entities

- **Screen mode**: `top` or `all_voice`.
- **Representation entry**: the per-source, per-representation measurement of FR-004.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The inner-voice candidate is `clear` in `top` mode and `hit` in `all_voice` mode.
- **SC-002**: The re-rhythmed candidate has contour containment 1 with `hit: true`, and the report lists the two
  representations separately.
- **SC-003**: The unrelated reference has `hit: false` in 100% of its representation entries.
- **SC-004**: Two runs of each check give byte-identical reports; this feature changes the default (`top`) report from MG-669's only
  by the added `mode` field.

## Assumptions

- The representations are the MG-743 library's `interval` and `contour` at their default n (6 steps); the pitch-free
  `onset` representation is not used, because rhythm alone is not copied material (reversible lead decision).
- The MG-675 `inner_voice` transform plants into a separate pitched track whose top line the `top` screen already sees,
  so the test places the planted inner-voice notes as the middle voice of a three-voice pad (reversible lead decision).
- All fixtures are synthetic or project-owned; no copied songs.
