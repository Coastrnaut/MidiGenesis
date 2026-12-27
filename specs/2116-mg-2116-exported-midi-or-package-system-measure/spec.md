# Feature Specification: Section-anchored velocity arc (MG-2116)

**Feature Branch**: `feat/spec-ahead-9`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-2116 (CAP-0500 split, actor system, artifact exported MIDI or package). AC-1: with the velocity arc option on,
the softest point of each arc falls on the first bar of each section; with the option off, the output is byte-identical to
before. Test `backlog.cap_0500a.ac01_velocity_arc_section_start` (fail: the arc minimum falls mid-section, or turning the option
off still changes the output).

Context found in the code (2026-12-22): song generation humanizes every non-drum track with a phrase arc of four bars counted
from the start of the song, so the arc's softest point falls on bars 1, 5, 9 and so on, whatever the sections are. A section
that starts on bar 7 starts in the middle of an arc.

## Clarifications

### Session 2026-12-22

Answered with documented, reversible defaults (autonomous spec-ahead run, no owner question).

- Q: What does "the softest point falls on the first bar" mean when notes tie? → A: The lowest arc value of the section is in
  its first bar and no note outside the first bar has a lower arc value; equal values later (rounding near the end of the arc)
  are allowed.
- Q: What is the command-line form? → A: `--velocity-arc section` on `midigenesis generate` (default `phrase`); any other value
  is a usage error (exit 2).
- Q: Does the option apply to drum tracks? → A: No; drums are not humanized today and stay unchanged.

### Session 2026-12-24 (research ruling R161, lead 2026-12-24)

- Q: Percussion-role tracks are humanized (only the drums role is skipped, src/generators/song.cpp at the humanize call). Does the
  section arc reach them? → A: Yes. The arc follows humanization: every humanized part, percussion included, takes the section arc;
  the drums role stays unhumanized and unchanged.
- Q: Where is the pre-feature file of SC-002 recorded? → A: `midigenesis generate --preset pop --seed 7 --form a:6,b:8,c:4` made
  by the gate-2 build fc642405e1 (no generator change between it and this branch's base) has sha256
  26d0a917cfcda95f024bfa4b473d80142b4cc591f49497fbf1829e77f7ecf59c; the part test of group 16 compares against it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Dynamics that breathe with the form (Priority: P1)

A person generating a song asks for the section velocity arc. Each section then starts soft and swells, and the softest point of
every arc is in the first bar of its section, so a chorus that starts on bar 7 starts quietly instead of mid-swell.

**Why this priority**: it is the whole feature; dynamics that ignore the form sound mechanical.

**Independent Test**: generate a song whose sections start on bars 1, 7 and 15 with the option on; for each section, no note
outside its first bar is softer than the softest note of its first bar (arc measured with the random velocity spread off).

**Acceptance Scenarios**:

1. **Given** sections starting on bars 1, 7 and 15, **When** the song is generated with the option on, **Then** each section's
   softest arc point is in its first bar.
2. **Given** the same request without the option, **When** generated, **Then** the song file is byte-identical to the one
   generated before this feature.
3. **Given** a song stored before this feature, **When** it is regenerated from its stored request, **Then** it is unchanged
   (the stored request has no velocity arc field and takes the old route).

### Edge Cases

- A one-bar section: its only bar holds the softest point.
- A section that shares the music of an earlier one (MG-2024 copies the earlier section's humanized notes to its start): it
  takes that section's arc with them, so it also starts soft; a copy cut short by a shorter section keeps the first-bar minimum.
- The final-chorus lift and the lyric edit run after humanization and may raise velocities; they are unchanged by this feature.
- Drum tracks: not humanized today; unchanged.
- Locked notes: never changed, as today.
- Sections that overlap or leave gaps: notes before the first section and in gaps keep today's four-bar arc; where sections
  overlap, the earliest-starting section containing the note is used.
- Humanize turned off (`humanize` false or amount 0): no arc either way; the option changes nothing.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The song request MUST accept a velocity arc option with the values "phrase" (today, default) and "section".
- **FR-002**: With "section", each humanized note's arc position MUST be its distance from the start of its section divided by
  the section's length, so the arc's softest point is at each section start.
- **FR-003**: With "phrase" or no option, generation MUST be byte-identical to today.
- **FR-004**: The option MUST be stored with the request only when it is "section", so stored requests without it replay as
  today and old readers are unaffected.
- **FR-005**: The option MUST be available from the generating command line and recorded in the generation report.
- **FR-006**: The option MUST NOT add a metric or change how any metric is computed (decision 325).

### Key Entities

- **Velocity arc option**: "phrase" (four-bar arc from bar 1, today) or "section" (one arc per section, softest at its start).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the fixture with sections starting on bars 1, 7 and 15 (6, 8 and 4 bars long), with the option on, 3 of 3 sections have their softest arc point in their first bar.
- **SC-002**: With the option off, the generated MIDI file's sha256 equals the pre-feature file for the same request and seed.
- **SC-003**: A stored request without the field regenerates byte-identically.

## Assumptions

- "Arc" is the humanizer's existing velocity multiplier (a sine over the phrase); only where the phrase starts and how long it is
  change. The random velocity spread is unchanged; the test measures the arc with that spread set to zero.
- Use of this option in CHART-scored experiment lanes needs a research ruling first: it moves the `expression.velocity_arc`
  descriptor, and the owner declined score-only velocity edits (2026-12-18). The product option itself is a musical feature,
  off by default.
- Stored projects and songs are unchanged; no provider is involved.
