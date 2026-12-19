# Feature Specification: section texture trace (role entries and exits)

**Feature Branch**: `feat/w1-g014-evaluation`

**Created**: 2026-12-18

**Status**: Draft

**Input**: User description: MG-1467 "evaluation: form and tension, musician: measure" (source CAP-0144). AC-1: trace
role entries and exits per section: role entries and exits listed beside the count. Test
`backlog.cap_0144.ac01_trace_role_entrie_exit_section` [fail: a planted realised section texture where the trace step
is skipped, so "role entries and exits listed beside count" does not hold]. Carried into this feature from MG-1505 AC-1
(backlog review): show entering and dropped voices: part trajectories shown with entries and exits (test
`backlog.cap_0166.ac01_show_entering_dropped_voice`).

## Clarifications

### Session 2026-12-18

Autonomous run (CLAUDE.md: reversible choices take the recommended option and are recorded as lead decisions).

- Q: In what order are roles listed? → A: The order of the role list (drums, bass, piano, lead, pad, strings, arpeggio,
  guitar, winds, brass, chords, percussion, other), so the text is stable across songs.
- Q: What does the text line look like? → A: `<label> (bar <start+1>, <bars> bars): <count> roles | in: +a +b |
  out: -c`, with `in: none` / `out: none` when empty; a trajectory line is `<part> (<role>): <one mark per section,
  # sounding, . silent> | enters: <labels> | drops: <labels>`.
- Q: Does a part that sounds through to the last section "drop"? → A: No; a drop is only a sounding-to-silent change
  between two sections.
- Q: Are empty parts (no notes) listed in the trajectories? → A: Yes, all silent with no entries; they never add a role.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See which roles enter and leave at each section (Priority: P1)

A musician measuring a song's form wants to know how the texture builds and thins section by section. A bare count
("4 roles, then 4 roles") hides a swap: the pad may drop out while the strings come in. The section texture lists, for
each section, the number of roles sounding and, beside it, the roles that entered and the roles that left since the
previous section.

**Why this priority**: It is the acceptance item; the count without the entries and exits is the failure it names.

**Independent Test**: A planted song whose second section keeps the same role count but swaps one role for another;
the texture shows the same count with one entry and one exit.

**Acceptance Scenarios**:

1. **Given** a song with sections A (drums, bass, pad) and B (drums, bass, strings), **When** the texture is measured,
   **Then** A lists 3 roles with entries drums, bass, pad and no exits, and B lists 3 roles with entry strings and exit
   pad.
2. **Given** a section where nothing sounds, **When** the texture is measured, **Then** it lists 0 roles and every role
   of the previous section as an exit; the next section with roles lists them all as entries.
3. **Given** the texture's text form, **When** it is read, **Then** each section line shows the count followed by the
   entries (+role) and exits (-role), so a swap at an equal count is visible.

### User Story 2 - Follow each part through the song (Priority: P2)

The musician wants each part's trajectory: in which sections the part sounds, where it enters and where it drops out.

**Why this priority**: Carried from MG-1505 AC-1; it reads the same section measurements per part.

**Independent Test**: The same planted song; the pad's trajectory shows it sounding in A and dropping at B, the strings
entering at B.

**Acceptance Scenarios**:

1. **Given** the planted song, **When** the trajectories are measured, **Then** each part lists one flag per section
   (sounding or silent), its entry sections and its exit sections; the pad enters at A and drops at B, the strings
   enter at B.
2. **Given** a part that returns after a silent section, **When** the trajectory is measured, **Then** it lists both
   entries and the exit between them.

### Edge Cases

- A note that starts in one section and rings into the next sounds in both.
- A zero-length note sounds in the section where it starts.
- Several parts with the same role count once for the role (the role count); the part trajectories still list each part.
- A song without sections gives an empty texture and empty trajectories (nothing to trace), not an error.
- The first section has no exits; every role sounding there is an entry.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST measure, for each section in order, the set of roles sounding in it: a role sounds when at
  least one note of a part with that role overlaps the section's time span.
- **FR-002**: Each section entry MUST carry the role count, the roles that entered (sounding here, not in the previous
  section) and the roles that left (sounding in the previous section, not here); the first section's entries are all
  its roles.
- **FR-003**: A text form MUST put the count and the entries and exits on the same line per section, in role order.
- **FR-004**: The system MUST measure each part's trajectory: one sounding flag per section, the sections where it
  enters and the sections where it drops out (by the same rules as FR-002).
- **FR-005**: The measurement MUST be read-only (the song is unchanged), deterministic and part of the Qt-free core.

### Key Entities

- **Section texture**: section label, start bar, bars, role count, roles, entered roles, exited roles.
- **Part trajectory**: part name, role, sounding flags per section, entry sections, exit sections.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the planted swap, the texture shows the equal count with exactly one entry and one exit at the swap.
- **SC-002**: 100% of the parts in the planted song have a trajectory whose entries and exits match the planted plan.

## Assumptions

- Roles are the parts' declared roles (drums, bass, pad, ...); parts are tracks, named by their track names.
- Overlap uses note start and end times against the section's start and end; a note ending exactly at a section's start
  does not sound in it.
- This feature provides the core measurement and its text form; a command-line or studio view of it is a later step.
