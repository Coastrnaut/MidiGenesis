# Feature Specification: Import preview shows the parts' roles and lets the musician choose the lead

**Feature Branch**: `feat/g-audio-export`

**Created**: 2026-12-20

**Status**: Draft

**Input**: MG-2995, AC-1: "musician chooses lead track; role mapping shown; oracle: pass when that holds; planted run where
it does not (test must reject)" (source CX012-0037). The acceptance names no test; this spec names
`midi.import_preview_lead` and `gui.import_preview_lead`.

## Clarifications

### Session 2026-12-20

- Q: Is a lead chosen for the musician at the start? → A: No; the roles stay as read until a part is picked. The rule's suggestion is shown as text.
- Q: What becomes of parts already read as lead when another is picked? → A: Their role becomes Other, visibly in the list, because the melody measures read the first lead.
- Q: Does every way to open a MIDI file show the preview? → A: Every way in which a person picks the file in a dialog of the studio. Tests that hand over a path say themselves whether the preview appears.
- Q: When does the preview come relative to the question about unsaved changes? → A: After it: first whether the present song may go, then the new song's roles.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See the roles and pick the melody before the song opens (Priority: P1)

A musician imports a MIDI file of another program. Its tune is on a flute, so the studio reads it as a wind part and
later looks for the melody in the wrong place. Before the song opens, a preview lists every part with the role it was
given. The musician picks the flute as the lead, sees the list change, and imports.

**Why this priority**: the lead decides what the studio treats as the melody when it scores, develops and arranges.

**Independent Test**: import a file with four parts, pick a part that was not read as lead, and read the roles in the
preview and in the opened song.

**Acceptance Scenarios**:

1. **Given** a MIDI file with several parts, **When** the musician chooses it in File > Import MIDI, **Then** a preview
   lists every part with its name, number of notes and role before the open song changes.
2. **Given** the preview, **When** the musician picks a part as the lead, **Then** the list shows it as Lead at once, and
   after Import the opened song has exactly the roles the list showed.
3. **Given** the preview, **When** the musician changes nothing and imports, **Then** the song opens exactly as it did
   before this feature.
4. **Given** the preview, **When** the musician cancels, **Then** the open song is unchanged and the status line says so.

---

### User Story 2 - Work without a mouse (Priority: P2)

A musician using the keyboard or a screen reader reaches the list, the lead choice and both buttons, and hears the
role of each part.

**Why this priority**: the studio's windows promise an accessible keyboard route.

**Independent Test**: drive the preview with keys alone and read the accessible names.

**Acceptance Scenarios**:

1. **Given** the preview, **When** only keys are used, **Then** a lead can be chosen and the import confirmed or cancelled.

### Edge Cases

- A part of drums or percussion is listed but cannot be the lead.
- Several parts already read as lead: the first one is shown as the choice; picking another makes that one the only
  lead, and the list shows the former leads with the role Other.
- No part was read as lead: the choice stands on "No lead", with a suggestion beside it; nothing changes unless picked.
- Two parts with the same name are told apart by their number.
- A damaged file asks its own question first; a song text (.txt) has no such preview.
- Names come from a foreign file: they are shown as plain text, never as markup, and a long name is cut only on screen
  with the whole name in the tool tip.
- Many parts: the list scrolls; no part is left out.
- A part without notes is listed with 0 notes and cannot be the lead.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: File > Import MIDI, and the studio's other commands that choose a MIDI file to open, MUST show the preview
  before the open song is replaced.
- **FR-002**: The preview MUST list every part of the file with number, name, notes and role, as text.
- **FR-003**: The musician MUST be able to choose any part with notes that is not drums or percussion as the lead, or
  leave the roles as read, which is the starting choice.
- **FR-004**: The list MUST follow the choice at once, and the opened song MUST have exactly the listed roles. After a
  choice the song has one lead.
- **FR-005**: Without a choice the opened song MUST be the same as before this feature.
- **FR-006**: Choosing a lead MUST change roles only: no note, channel, instrument, name or order.
- **FR-007**: When no part was read as lead, the preview MUST name the part that the declared lead rule suggests, or say
  that there is none.
- **FR-008**: Cancel (button or Escape) MUST leave the open song, its undo history and its file unchanged.
- **FR-009**: The preview MUST be usable by keyboard and give each control and the list an accessible name.

### Key Entities

- **Part line**: number, name, count of notes, role, whether it can be the lead.
- **Lead choice**: none, or the number of one part.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the test file, the roles listed after the choice and the roles of the opened song agree in 100% of the
  parts, and the chosen part is the only lead (`midi.import_preview_lead`, `gui.import_preview_lead`).
- **SC-002**: Two planted runs are rejected by the same check: one that ignores the choice, one that shows other roles
  than the song has.
- **SC-003**: An import without a choice gives a song with the same content as the import before this feature.

## Assumptions

- The preview is about roles and the lead. Editing the role of every part is a different wish and stays with the track
  settings after the import.
- "The studio's lead" is the role Lead; the melody measures read the first part with it.
- The command-line and MCP imports have no window and stay as they are.
- The suggestion uses the lead rule the product already declares (highest middle pitch among parts that sound in at
  least 30% of the bars); it is a suggestion, not a finding about the music.
