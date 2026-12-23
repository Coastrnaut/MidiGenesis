# Feature Specification: A detached plan stays detached after a candidate is applied

**Feature Branch**: `fix/recheck-studio-2`
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-4053 (dependency MG-320). Applying a kept candidate, a re-imported candidate, a MIDI re-import or a proposed
score marks the song's plan as detached but leaves the plan's text inside the stored music. The workbench reads that text, so
it still treats the song as attached to a plan that no longer describes its notes, offers plan proposals from it, and a later
version can be stored as attached to that plan. Editing the music in the studio already removes the text; these other ways do
not.

## Clarifications

### Session 2026-12-22

- Q: When an applied candidate leaves the notes exactly as they were, does the plan stay attached? → A: Yes, the same rule as
  a studio edit: the same music keeps the plan attached with its text; only changed music detaches it.
- Q: What does Undo of an apply bring back? → A: The whole version before the apply (its music, plan, attached state and plan
  text), stored as a new version; Redo brings the detached version back.
- Q: Which reason does the detached version record? → A: The reason each way gives today: "candidate <id> applied", the
  re-import's reason, the command-line reason or "manual edit" when none is given.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - After a candidate is applied the workbench says the plan is detached (Priority: P1)

The person has a song made from a plan (the plan is attached). In Approvals they apply a kept candidate that changes notes.
The workbench now says that the plan is detached and why (the candidate was applied), offers no plan proposals, and keeps the
music as applied. Only loading the plan again (an explicit attach) makes the song attached to a plan once more.

**Why this priority**: a plan that no longer describes the notes must not drive proposals or be recorded as the song's plan.

**Independent Test**: the studio window offscreen, a song with an attached plan, a candidate stored and applied from
Approvals; the workbench's status and plan view are read; the newest version's plan state and stored music are read.

**Acceptance Scenarios**:

1. **Given** a song with an attached plan and a stored candidate that changes notes, **When** the person applies the
   candidate, **Then** the workbench says the plan is detached with the reason, shows no plan text as live, and the newest
   version is stored as detached without the plan text in its music.
2. **Given** that song, **When** the person makes another edit, **Then** the new version is still stored as detached; nothing
   makes it attached again by itself.
3. **Given** that song, **When** the person loads the plan again (explicit attach), **Then** the song is attached to the plan
   once more and the workbench shows it as live.

### User Story 2 - Undo brings back the attached plan (Priority: P2)

**Acceptance Scenarios**:

1. **Given** a candidate applied to a song with an attached plan, **When** the person undoes the apply, **Then** the song is
   back on the version before it, the plan is attached again and the workbench shows it as live.

### User Story 3 - Other ways of applying music and old songs (Priority: P2)

**Acceptance Scenarios**:

1. **Given** a song with an attached plan, **When** a score is proposed and committed from the command line or MCP (a
   variant), or a candidate or a MIDI file is re-imported, **Then** the new version is detached and its music holds no plan
   text, the same rule as an edit in the studio.
2. **Given** an older song stored before this change (a detached version that still holds the plan text), **When** it is
   opened, replayed or reproduced, **Then** its stored versions are unchanged byte for byte and replay gives the same notes;
   the only difference is named: a new version made from it no longer carries the plan text.

### Edge Cases

- A candidate that changes no notes (same music): the plan stays attached and its text stays, as for a studio edit of the
  same music (today such an apply detaches the plan; this changes to the studio's rule).
- A song without a plan: nothing changes; no plan text is added or removed.
- A song whose plan is already detached: any plan text still in the music is removed at the next new version, and the
  version keeps its first detach reason.
- A plan carried in by imported material but never compiled in this workspace: handled as the studio edit already does
  (kept as a detached reference, the text removed).
- Locked material and a stale base version are still refused, before anything is stored.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When applying music (a kept candidate, a re-imported candidate, a MIDI re-import, or a proposed score from
  the command line or MCP) makes the plan detached, the new version's music MUST NOT hold the plan text.
- **FR-002**: Every way of applying music MUST follow the same rule as an edit in the studio: attached and changed music
  becomes detached with the reason; attached and the same music stays attached with its text; already detached loses any
  plan text left in the music; no plan stays as it was.
- **FR-003**: After such an apply the workbench MUST say that the plan is detached with the reason and MUST NOT offer
  proposals from the old plan. The reason is the one each way gives today ("candidate <id> applied", the re-import's reason,
  the command-line reason, or "manual edit" when none is given).
- **FR-004**: Only an explicit attach (loading the plan again) MUST make the song attached again.
- **FR-005**: Undo of the apply MUST bring back the whole version before it (music, plan, attached state and plan text) as a
  new version; Redo MUST bring the detached version back.
- **FR-006**: Stored versions of older songs MUST stay unchanged; replay and reproduce of them MUST give the same notes. The
  differences MUST be named in this feature's notes: (a) new detached versions no longer carry the plan text, so an older
  detached version keeps it only until its next version, and an exported package of a new detached version names no plan;
  (b) applying a candidate with the same music now keeps the plan attached, as a studio edit does.
- **FR-007**: Locks and stale base versions MUST still be refused as today.
- **FR-008**: The acceptance test MUST go the person's way: the studio's own panels (the composer workbench and the kept
  candidates list) on a song workspace, offscreen, with no provider and no network; a plan loaded, a kept candidate applied,
  the workbench read; a planted fault (the plan text kept) MUST make it fail.

### Key Entities

- **Plan state** of a version: none, attached (the plan describes the notes) or detached (kept as a reference, with a reason).
- **Plan text in the music**: the copy of the plan that the workbench and plan-driven paths read; present only while attached.
- **The same music**: two versions whose songs are equal in every part (tracks, notes, sections, tempo, metadata) apart
  from their locks; the same comparison a studio edit uses.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After a kept candidate is applied to a song with an attached plan, 1 of 1 workbench reads says detached, and
  the newest version holds 0 copies of the plan text.
- **SC-002**: After Undo, the workbench says attached and the version shown is the one before the apply.
- **SC-003**: The four ways of applying music (kept candidate, re-imported candidate, MIDI re-import, proposed score) give
  the same plan state and plan-text presence as a studio edit of the same music, in 4 of 4 cases.
- **SC-004**: 0 stored versions of existing songs change.

## Assumptions

- "A variant applied" is a proposed score committed from the command line or MCP; the studio's variant panels already go
  through the studio edit path.
- Undo is the studio's version undo (back to the version before), not a separate plan restore.
- New songs only: existing stored versions are never rewritten (no migration).
- Dependency MG-320 (plan attach and detach) is passed; its rule for a studio edit is the reference.
