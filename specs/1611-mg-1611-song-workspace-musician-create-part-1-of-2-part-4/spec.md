# Feature Specification: Comp parts from several draft takes

**Feature Branch**: `feat/w1-g006-workspace`

**Created**: 2026-12-18

**Status**: Draft

**Input**: MG-1611 (ledger AC-4): "Parts from several draft takes can be combined, auditioned and edited before the person
accepts the comp, which then commits as one version. Test backlog.cap_0223.ac04_comp_takes_then_accept [fail: The comp
commits before audition, or loses edits made during comping.]"

A "draft take" is the head of a draft or alternative branch of the song (for example each generated or recorded attempt
kept on its own branch). A "comp" combines bar ranges of tracks from several takes into one song.

## Clarifications

### Session 2026-12-18

Answered with documented, reversible defaults (no owner question needed).

- Q: What is a take? → A: The head of a draft or alternative branch of the same song; 2..8 takes per comp, none equal to the target branch.
- Q: Does an edit after the audition need a new audition? → A: Yes; accept requires that the comp's current content was auditioned.
- Q: Which kind of version does accept store? → A: One version by the person, prepared against the head the session started from; the reason names the takes used.
- Q: Is an unfinished comp saved? → A: No; it lives in the studio session only (nothing is written before accept).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Comp the best parts (Priority: P1)

A musician has three draft takes of a song. They take the bass of bars 1-4 from take 1, the bass of bars 5-8 from take 3
and the lead of bars 1-8 from take 2. They audition the comp, fix one wrong note, audition again and accept. The main branch
gets exactly one new version holding the comp with their fix.

**Why this priority**: choosing the best parts of several attempts is the usual way to finish a part; doing it by copy and
paste loses track of what came from where.

**Independent Test**: build a comp from three planted takes, edit a note, audition, accept and read the stored version.

**Acceptance Scenarios**:

1. **Given** a comp session over 2..8 takes for a target branch, **When** the person picks a (track, bar range) from a
   take, **Then** the comp's notes of that track in that range become the take's notes there, and nothing is stored yet.
2. **Given** a comp, **When** the person edits it, **Then** the edit stays in the comp (later picks of other ranges keep it).
3. **Given** a comp that has not been auditioned in its current form, **When** the person accepts, **Then** it is refused
   ("audition the comp first") and nothing is stored.
4. **Given** a comp auditioned in its current form, **When** the person accepts, **Then** exactly one version is stored on
   the target branch, holding the comp with every edit, prepared against the head the session started from.

### User Story 2 - Nothing is lost or written early (Priority: P1)

**Acceptance Scenarios**:

1. **Given** any number of picks, edits and auditions, **When** they are made, **Then** no version, decision or event is
   written to the song.
2. **Given** a comp edited after its audition, **When** the person accepts, **Then** it is refused until the new form is
   auditioned.
3. **Given** the target head moved after the session started, **When** the person accepts, **Then** it is refused as stale
   and the comp stays in the session, so nothing is lost.

### Edge Cases

- Fewer than 2 or more than 8 takes, an unknown or archived take branch, or a take equal to the target: refused at start.
- A take without the picked track: refused, the comp unchanged.
- A bar range outside 1..1024 bars: refused, the comp unchanged.
- Locked notes of the target in the picked range stay; the take's notes are added beside them.
- An audition that cannot start (nothing to play) does not count as an audition.
- Accepting a comp equal to the target head: refused as "nothing to accept" (`ws.comp.noop`), nothing stored.
- Accepting through a view of another branch than the target: refused (`ws.bridge.branch`), nothing stored.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A comp session MUST start from a target branch head and 2..8 take branches, reading only.
- **FR-002**: A pick MUST replace the comp's unlocked notes of one track in one bar range by the take's notes that start in
  that range (track matched by its stable id); each pick is listed with its take, track and bars.
- **FR-003**: The person MUST be able to replace the comp by an edited copy; edits MUST stay in the comp through later picks
  and auditions.
- **FR-004**: Auditioning MUST load the comp as the candidate playback material identified by the comp's content, and record
  that this content was auditioned.
- **FR-005**: Accept MUST be refused unless the comp's current content was auditioned (`ws.comp.not_auditioned`).
- **FR-006**: Accept MUST store exactly one version on the target branch, prepared against the head the session started
  from, with the comp's content (edits included) and a reason naming the takes used; stale, locked and read-only cases
  follow the workspace rules and store nothing.
- **FR-007**: Nothing before accept MUST write to the song.

### Key Entities

- **Comp session**: target branch and start head, takes, the comp, the list of picks, the auditioned content key.
- **Pick**: take, track, first bar, number of bars.

## Success Criteria *(mandatory)*

- **SC-001**: In the acceptance test the accepted version's notes equal the expected comp (picks plus edit) exactly.
- **SC-002**: 0 versions are written before accept; exactly 1 after it.
- **SC-003**: 100% of accepts without an audition of the current comp are refused.

## Assumptions

- Takes are branches of the same song workspace, so tracks share stable ids.
- Audition uses the shared transport (one playback owner); the audio itself is out of scope for the test.
- The comp session lives in the studio session only; an unfinished comp is not saved across restarts.
