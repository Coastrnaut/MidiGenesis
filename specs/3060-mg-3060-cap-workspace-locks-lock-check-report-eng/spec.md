# Feature Specification: Lock check report flags a channel-only change (MG-3060)

**Feature Branch**: `feat/spec-ahead-2`

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger MG-3060: "New capability workspace-locks: lock-check-report. Channel-only change flagged; planted run where it does not (test must reject)." One acceptance sentence (AC-1, source row codex-wave-010:2).

## Clarifications

### Session 2026-12-22

Decided with documented defaults under the standing rule for autonomous work (no owner question).

- Q: Which channel is meant: the playback channel or the imported source route? → A: The playback channel (the track's channel, 0..15, shown to the person as 1..16). A change of the source route (port and channel the part came from) is named as "source route" in the locked-track text and is not part of the heard-as-before rule, since it does not change what is heard (FR-002, FR-003).
- Q: How are channel values shown? → A: As the person sees them, 1..16 (stored value + 1) (FR-002).
- Q: Does the merge question need its own change? → A: No: it asks the same entering-bars rule, so adding the channel there covers it; the test still checks it (FR-004).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A channel change to a locked track is refused and named (Priority: P1)

The musician locked the bass track. An edit (a command, an agent proposal or a manual change) moves the bass to another MIDI
channel and changes nothing else. Today the lock check (MG-3558) refuses it, but its report says only that the track's
"settings would change". The report keeps those words and adds the setting and both values: "track 'Bass' is locked (its settings
would change): channel 2 to 3". Every other changed setting of a locked track is named the same way (program, mute, solo, role, engine, group, name,
controllers), so the person sees exactly what the edit tried to change.

**Why this priority**: The acceptance sentence: a channel-only change is flagged, and the report says it is the channel.

**Independent Test**: A planted song with a locked bass track. A copy that only changes the bass channel is refused, and the
text names the channel with old and new values; a copy that changes channel and program names both; a copy that changes nothing
passes.

**Acceptance Scenarios**:

1. **Given** a locked track, **When** an edit changes only its channel, **Then** the lock check refuses it and the text names the track, "channel" and both values.
2. **Given** a locked track, **When** an edit changes its channel and its program, **Then** both settings are named, in a fixed order.

---

### User Story 2 - A channel change that reaches locked bars is flagged (Priority: P1)

The chorus is a locked section; the bass track itself is not locked but plays in the chorus. An edit moves the bass to another
channel. The chorus would then sound on another channel (another instrument or mixer strip), so the locked bars would not be heard
as before. The lock check flags it the same way it flags a program change entering locked bars today: "track 'Bass' would enter
bar 9 with another channel".

**Why this priority**: Without it a channel-only change slips past a section or region lock, which the acceptance names.

**Independent Test**: A locked section and an unlocked track with notes inside it: a channel-only change of that track is
refused with the "another channel" text; the same change on a track with no notes in the locked bars passes.

**Acceptance Scenarios**:

1. **Given** a locked section or region lock with controller protection and an unlocked track that sounds inside it, **When** an edit changes only that track's channel, **Then** the check refuses it and names the track, the first locked bar and "channel".
2. **Given** an unlocked track with no notes in any locked bars, **When** its channel changes, **Then** the check passes, as now.

### Edge Cases

- Undo, redo and restore go back to a state the person already had: the heard-as-before check is not asked for them, as now (lock_check.h).
- A merge that brings another channel for a track with notes in locked bars: flagged by the merge question in the same way.
- A track lock exempted because the person changed the lock itself: not flagged, as now.
- Region locks without controller protection: a channel change is not compared there, the same as other controllers.
- Stored projects replay unchanged: the check runs only on new changes; nothing stored changes.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** (AC-1): A change to a locked track whose only difference is its channel MUST be refused by the lock check.
- **FR-002** (AC-1): The refusal text for a locked track MUST name each changed setting with its old and new value where it has one (channel shown 1..16, program, muted, solo, role, engine, group, name, source route; controllers as before and after counts), in that fixed order, each as `<setting> <before> to <after>` joined with ", ", appended after the existing words "(its settings would change)" as ": <list>", so the existing words stay in the text.
- **FR-003** (AC-1): A channel change of a track that sounds in the bars of a locked section or a controller-protected region lock MUST be flagged as entering those bars with another channel, in the existing "would enter bar N with another ..." form.
- **FR-004**: The merge question (a track's incoming settings would change locked bars) MUST include the channel by the same rule.
- **FR-005** (AC-1): The test MUST include planted cases the oracle rejects: a lock check that ignores the channel, and a report that names a setting that did not change.
- **FR-006**: Everything the lock check passes or refuses today for other reasons MUST stay the same, with the same codes, and every existing refusal text MUST still contain its current words (new detail is only appended).

### Key Entities

- **Lock check report**: the refusal text of the lock check; this feature makes the setting names part of it.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A channel-only change of a locked track is refused with text naming "channel" and both values; a channel-and-program change names both; no change passes (test `backlog.mg_3060.ac01_locked_track_channel_flagged`).
- **SC-002**: A channel-only change of an unlocked track sounding in a locked section is refused with "another channel"; the same change outside locked bars passes (test `backlog.mg_3060.ac01_channel_entering_locked_bars_flagged`).
- **SC-003**: 2 of 2 planted cases are rejected by the oracle (test `backlog.mg_3060.ac01_planted_channel_blind_check_rejected`); the existing lock-check tests pass unchanged.

## Assumptions

- The lock check (orchestration/lock_check.h, MG-3558, MG-3561) is the single check every saving command and the workspace call; this feature changes its report and adds the channel to the heard-as-before rule.
- "Flagged" means refused with the named reason, as for every other lock violation; there is no separate warning path.
