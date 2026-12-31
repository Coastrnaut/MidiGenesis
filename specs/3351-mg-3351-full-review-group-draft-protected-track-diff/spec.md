# Feature Specification: A locked track refuses a mute, solo, program or volume change, and tests prove it

**Feature Branch**: `feat/spec-ahead-9` (spec ahead)
**Feature id**: MG-3351 (Full-review group DRAFT-PROTECTED-TRACK-DIFF, 1 ask; scheduling group R7-G099, studio CLI)
**Created**: 2026-12-22
**Status**: Draft
**Input**: full-review ask codex-wave-028:62/child, test-only: no assertion was found that a mute, solo, program or
volume change on a locked track is refused.

## What exists on main (already implemented; this feature adds the missing proof)

- The workspace service refuses a commit that changes a locked track in any way: the lock check compares the whole
  track before and after (src/orchestration/state.cpp `lockViolations`, used by src/workspace/service.cpp), so mute,
  solo, program and control events (volume) are covered; the refusal code is `ws.service.locked`.
- The plan transaction `adjust_track`, used by MCP `arrangement.apply` for mute and program, refuses a locked track
  (src/mgl/transaction.cpp `adjustTrack`, code `mgl.tx.locked_track`).
- Partly covered: tests/unit/test_mcp_arrangement.cpp `applyRefusals` (CTest `test_mcp_arrangement`, a Qt test) asserts
  that `arrangement.apply` refuses a mute of locked LEAD when it is sent together with an unlocked part.
- Missing: tests that change exactly these four things on a locked track through the workspace service, a program
  change through `arrangement.apply`, and any of it in a Qt-free program. Other lock tests change notes, chords,
  sections and regions.

## Which source ask each criterion stands for

| AC | Source ask | What it adds | Covered by |
|----|-----------|--------------|------------|
| AC-1 | codex-wave-028:62/child | A mute, solo, program and volume change on a locked track is each refused, with nothing stored; the same change on an unlocked track is accepted. | US1, US2 |

## Clarifications

### Session 2026-12-22

Autonomous run; each answer is a recorded, reversible default.

- Q: Who proposes the changes in the workspace cases? → A: The person (an interactive user caller), the strongest case:
  even the person is refused until the track is unlocked. One extra case repeats the mute change as an agent caller.
- Q: What does "nothing is stored" mean in a test? → A: The head revision id, the number of versions and the SHA-256 of
  the stored song file are the same before and after the refused call.
- Q: Which refusal does unlock-and-mute in one step get? → A: With kind lock_change: `ws.service.lock_change_content`
  (a lock change may change only locks). With any other kind: `ws.service.locked` ("lock changes need kind
  lock_change"). Both are asserted.
- Q: How is the refusal of `arrangement.apply` identified? → A: By the error code the tool returns for the locked part
  (the transaction's locked-track refusal, passed through); the plan names the exact code from the source.
- Q (2026-12-31): Does this cover a person who mutes a locked track in the studio window? → A: No. That is allowed since
  MG-3938 (muting and soloing are listening aids there). The cases here ask as every other caller does; one more case
  shows the studio exception, and that even there the program stays protected.
- Q (2026-12-31): At which tick is the added volume event? → A: 960, as plan and tasks say; the song already has one at 0.
- Q: Does a change to channel, name or role get a case? → A: No; they are outside the ask (Assumptions).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The workspace keeps a locked track's mix settings (Priority: P1)

A person locks a track. Whatever proposes a change (an edit, an agent, a tool), a change of that track's mute, solo,
program or volume is refused and the song stays as it was.

**Why this priority**: the lock is the person's protection; a mix change slipping through a lock is silent damage.

**Independent Test**: a song with two tracks, Lead locked and Bass not; for each of the four changes a proposal
through the workspace service.

**Acceptance Scenarios**:

1. **Given** locked track Lead, **When** a proposal sets Lead muted, **Then** it is refused with `ws.service.locked` naming
   track Lead, and the head revision and the stored song bytes are unchanged.
2. The same for solo on, program 0 → 33, and a volume change (a controller 7 event added at tick 960 with value 64, and,
   in a second case, an existing controller 7 event's value changed from 100 to 64).
3. **Given** unlocked track Bass, **When** the same four proposals are made, **Then** each is accepted (control case, so
   the refusals are due to the lock and not to the proposal).

### User Story 2 - The plan tool keeps a locked part's sound (Priority: P1)

**Independent Test**: a two-track plan (parts LEAD and BASS) opened through the MCP tools, LEAD locked;
`arrangement.apply` with `mute: true` and, separately, `program: 33` on LEAD.

**Acceptance Scenarios**:

1. **Given** locked part LEAD, **When** `arrangement.apply` changes its mute or program, **Then** the tool fails with the
   locked-track refusal, no candidate is left, and the project head is unchanged.
2. **Given** unlocked part BASS, **When** the same calls are made, **Then** each succeeds.

### Edge Cases

- A proposal that changes the locked track and an unlocked one together: refused as a whole; neither change is stored.
- A proposal that unlocks the track and mutes it in one step: refused; with kind lock_change as
  `ws.service.lock_change_content`, with another kind as `ws.service.locked` ("lock changes need kind lock_change").
- The mute change proposed by an agent caller: refused with `ws.service.locked` like the person's.
- A volume change made as a controller 7 event outside the track's existing events (a new tick): refused like a change.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A test MUST change each of mute, solo, program and volume (controller 7, added and changed) on a locked
  track through the workspace service and assert the refusal code, the named track and that nothing is stored.
- **FR-002**: The same test MUST make each change on an unlocked track and assert it is accepted.
- **FR-003**: A test MUST call MCP `arrangement.apply` with mute and with program on a locked part and assert the
  refusal and an unchanged head, and on an unlocked part assert success.
- **FR-004**: The edge cases above (mixed proposal, unlock-and-mute with both kinds, agent caller) MUST each have one
  assertion. "Nothing is stored" is asserted as: same head revision id, same version count, same SHA-256 of the stored
  song file.
- **FR-005**: No product code, output or golden changes; if a test finds a path that lets such a change through, that
  is reported as a fault and fixed under this id before it passes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 5 refusals (mute, solo, program, volume added, volume changed) and 5 acceptances through the workspace.
- **SC-002**: 2 refusals and 2 acceptances through `arrangement.apply`.
- **SC-003**: Each of the four planted faults of the plan (the expectation swapped to an unlocked track for mute,
  program and volume, and the stored-bytes comparison run against a changed copy) makes the check fail; no fault
  touches product code.

## Assumptions

- "Volume" is controller 7 on the track, as the song model stores it (the track has no separate volume field).
- Channel, name and role changes are covered by the same whole-track rule but are not asked; they get no new case.
- The studio window's mixer is a split for the studio window slot (GUI).
