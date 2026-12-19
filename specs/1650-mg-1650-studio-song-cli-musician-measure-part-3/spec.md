# Feature Specification: Command palette music-term synonyms and an exact selection target

**Feature Branch**: `feat/w1-g023-studio-song-cli`

**Created**: 2026-12-18

**Status**: Draft

**Input**: MG-1650 AC-3: Typing a music term or synonym in the command palette lists the matching command with its
shortcut, and keyboard selection names the exact target. Test `backlog.cap_0234.ac03_palette_music_term_synonyms`
[fail: A synonym finds nothing.] AC-4 is merged into AC-3 (same test).

## Clarifications

### Session 2026-12-18

Resolved by the agent with documented defaults (never asked; reversible).

- Q: Which music terms are added? → A: The song-structure and musical-view commands that had none: motif lane (motif,
  hook, riff, figure; "theme" is left out because it already names the colour themes), harmony lane (chord lane, changes, progression), energy curve (dynamics, intensity, build up),
  section inspector (verse, chorus, bridge, form, song structure), Import MIDI (import midi, load midi, smf) and Tuning
  (temperament, concert pitch, a440). Existing synonyms stay as they are.
- Q: What does "names the exact target" mean? → A: When the selection moves (arrow keys, Page keys, Home/End or a new
  query), the palette status line says what Enter will do: the entry's label, its menu path, its keys when it has any,
  and its exact target (the command id it runs, the panel it opens or the settings place it opens), plus the reason
  when it is unavailable. The same words are what a screen reader hears from the status line.
- Q: Where is the shortcut shown? → A: In the result row, as today (label - description - keys); the status line repeats
  it for the selected row.
- Q: Does a synonym outrank a label match? → A: No; the existing ranking stays (label first, then aliases), so adding
  synonyms changes no existing query's first result.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Find a command by the musical word I know (Priority: P1)

A musician opens the command palette and types "verse", "riff" or "dynamics". The matching command appears with its
keys, and moving through the results with the keyboard tells them exactly what Enter will run or open.

**Why this priority**: musicians think in song terms, not menu names; a synonym that finds nothing looks like a missing
feature, and a selection that does not say its target makes keyboard and screen-reader use guesswork.

**Independent Test**: in both shells, type each new synonym; its command is in the first three results with its keys
shown; press Down and Up; the status line names the selected entry's exact target each time.

**Acceptance Scenarios**:

1. **Given** the palette is open, **When** a music synonym from the list is typed, **Then** the matching command is in the
   first three results and its row shows its keys when it has any.
2. **Given** results are listed, **When** the selection moves by keyboard, **Then** the status line names the selected
   entry: label, menu path, keys (when any) and the exact target (command id, panel or settings place).
3. **Given** the selected entry is unavailable, **When** it is selected, **Then** the status line also gives the reason.

### Edge Cases

- No result: the status line says that nothing matches (as today) and names no target.
- An entry with no keys: the status line says so ("no keys") rather than leaving a gap.
- A synonym matching several commands: all are listed; ranking is unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The palette synonyms MUST include the terms listed in the clarifications, each pointing at an existing
  window command.
- **FR-002**: Every synonym MUST be lower case and point at a known command (as the existing alias rule requires).
- **FR-003**: A typed synonym MUST bring its command into the first three results in the window's full command list.
- **FR-004**: Each result row MUST show its keys when the entry has any (unchanged behaviour, now covered for the new
  synonyms).
- **FR-005**: Whenever the selected row changes, the status line MUST state the selected entry's label, menu path,
  keys (or "no keys"), exact target and, when unavailable, the reason.
- **FR-006**: Nothing is stored and no network object is created (unchanged).

### Key Entities

- **Target text**: one line describing the selected entry and what Enter does.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of the new synonyms find their command in the first three results.
- **SC-002**: After each of several keyboard moves, the status line names the selected entry's exact target.
- **SC-003**: Every existing music-term query still finds its command in the first three results.

## Assumptions

- The command list is the window's commands at open time (no new commands are added by this feature).
- Carried rows MG-1654 and MG-1656 are not part of this feature.
