# Feature Specification: An unchosen network mode is said, never assumed (MG-4110)

**Feature Branch**: `fix/mg-4110-unchosen-mode` (from 8c27d6d4e2, which holds MG-4104)
**Created**: 2026-12-22
**Status**: Draft
**Input**: Found while building MG-4104. When no network mode was ever stored, the Models panel shows Offline, but Claude Code
still sends (MG-4104 keeps the old route until the person chooses a mode). Adding or removing a host or a LAN server in that
state stores the Offline shown as if the person had chosen it, which then stops Claude Code without the person choosing.

## Clarifications

### Session 2026-12-22

- Q: How does the panel show that no mode was chosen: a note beside the mode list, or a fourth "not chosen" entry in the list? → A: A note beside the list; the list keeps its three entries and still shows Offline (FR-001). Reason: a fourth entry would be a fourth mode that every provider gate would have to learn.
- Q: Does picking Local only or Approved remote also count as choosing? → A: Yes; any pick stores the mode and the notes go away (FR-003).
- Q: Does an unchosen mode change any provider other than Claude Code? → A: No; the other providers keep treating it as Offline, and the notes name Claude Code only (Edge Cases).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The panel and the preview say that a send goes online (Priority: P1)

A person who never chose a network mode uses Claude Code. The Models panel says that no network mode was chosen yet and that
Claude Code still goes online until one is chosen. The Claude Code send preview says the same before anything is sent.

**Independent Test**: offscreen studio window with a fresh settings file, Claude Code chosen with a planted fake program (nothing
started): read the panel note and the preview text.

**Acceptance Scenarios**:

1. **Given** no mode stored and Claude Code chosen, **When** the Models panel is open, **Then** it shows a note that no network mode
   was chosen and that Claude Code still goes online until one is chosen.
2. **Given** the same, **When** a send is prepared, **Then** the preview says that no network mode was chosen and that this send
   goes online.
3. **Given** a mode was stored, **Then** neither note is shown.

---

### User Story 2 - Choosing the shown Offline stores it, and Claude Code then refuses (Priority: P1)

**Acceptance Scenarios**:

1. **Given** no mode stored and the panel showing Offline, **When** the person picks Offline, **Then** Offline is stored, the note
   goes away and the next Claude Code send is refused `net.offline` with nothing started (MG-4104).
2. **Given** the same window is closed and opened again (restart), **Then** the stored Offline still applies and the note stays away.

---

### User Story 3 - Editing hosts or LAN servers stores no mode by the way (Priority: P1)

**Acceptance Scenarios**:

1. **Given** no mode stored, **When** the person adds or removes an approved host or a LAN server, **Then** the lists are stored,
   no mode is stored, the note stays and Claude Code still goes online.
2. **Given** an update to this version with no mode stored, **When** the studio opens, **Then** nothing changes for Claude Code
   until the person chooses (nobody is cut off).

### Edge Cases

- A stored mode other than Offline (Local only, Approved remote) keeps MG-4104's behaviour; the notes are not shown.
- A damaged stored mode keeps today's rule (treated as Offline by the adapters) and counts as stored.
- The other providers (Claude API, local models) already treat an unstored mode as Offline; their behaviour is unchanged.
- Once stored, a mode is never removed by the studio; only deleting the settings file returns to the unchosen state.

## Requirements *(mandatory)*

- **FR-001**: While no network mode is stored, the Models panel MUST show a note beside the mode list (which keeps its three
  entries) that none was chosen and that Claude Code still goes online until one is chosen.
- **FR-002**: While no network mode is stored, the Claude Code send preview MUST say that no mode was chosen and that the send goes
  online. The exact wording of both notes is in [contracts/notes.md](contracts/notes.md).
- **FR-003**: Picking any mode in the panel MUST store it, also when it is the mode already shown (MG-4104 FR-009); the notes
  then go away.
- **FR-004**: Adding or removing an approved host or a LAN server MUST NOT store a mode while none is stored.
- **FR-007**: MG-4104's offline refusal MUST no longer say that changing a host or LAN server stores the mode shown; the notes
  and the refusal use the panel's own names (contracts/notes.md).
- **FR-005**: A stored mode MUST survive a restart, and the notes MUST follow the stored state after a restart.
- **FR-006**: Checks use an offscreen window, a fresh settings file and a planted fake Claude Code program that is never started;
  each acceptance item has a planted fault that the checks catch (Offline shown without the note; nothing stored on the pick;
  today's whole-settings saving).

## Success Criteria *(mandatory)*

- **SC-001**: With nothing stored, 2 of 2 places (panel, preview) say a send goes online.
- **SC-002**: After picking the shown Offline, 1 of 1 send is refused with 0 programs started, also after a restart.
- **SC-003**: After adding and removing a host and a LAN server with nothing stored, 0 modes are stored.
- **SC-004**: All 3 planted faults are caught.

## Traceability

AC-1 → US1, FR-001, SC-001; AC-2 → US2, FR-003, SC-002; AC-3 → US3.2, SC-003; AC-4 → US2.2, FR-005, SC-002;
AC-5 → US3.1, FR-004, SC-003; AC-6 → US1.2, FR-002, SC-001. Planted faults → FR-006, SC-004.

## Assumptions

- "Stored" means the settings file holds a network mode entry; MG-4104 reads it the same way.
