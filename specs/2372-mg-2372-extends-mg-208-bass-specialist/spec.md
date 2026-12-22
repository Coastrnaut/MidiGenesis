# Feature Specification: MG-2372 Extends MG-208 Bass specialist

**Feature Branch**: `feat/r7-g132-roles` (spec folder `2372-mg-2372-extends-mg-208-bass-specialist`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2372 Extends MG-208 Bass specialist. Rule-8 addition (source R8-099; units CX008-0054, RR02-0003). AC-1: keep deliberate timing rub under edit @ scope-preview, test backlog.r8_099.ac01. AC-2: align bass syncopated kick @ bass-track, test backlog.r8_099.ac02. Both with planted MG-208 reverts."

**Dependency and data ownership**: Extends MG-208 (pass). The MG-208 bass specialist reviews the bass against chords,
kick and other low tracks (a bass start a few ticks off a kick is a "flam" warning), and proposes regenerated bass lines
for one section, each dry-run on a private copy; user-locked notes survive every dry run. This feature adds two opt-in
requests: the person may name locked bass notes as deliberate timing rubs, and may ask the specialist to weigh the
syncopated (off-beat) kicks. Without them every MG-208 output stays byte-identical, so stored requests replay unchanged.
Proposals stay staged changes the person approves; no provider is called.

## Clarifications

### Session 2026-12-22

Autonomous run (group agent rules): documented reversible defaults, not owner approvals.

- Q: Does a deliberate rub stay a rub when the kick near it moves? → A: The rub rule is checked on each request against the current kicks; a note that is no longer near a kick is refused with `orch.bass.rub`, so the person sees that the rub lost its partner instead of a silent pass.
- Q: Which kicks count as syncopated in a metre change? → A: Each kick is judged against the beat of its own bar (the bar's metre denominator note), so a 6/8 bar uses eighth-note beats.
- Q: Does the syncopated term change the MG-208 kick-alignment term? → A: No; MG-208's term stays as it is and the syncopated share is added as a separate weighted term only when the switch is on.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - My deliberate rub survives an edit (Priority: P1)

A person has placed a bass note a little behind the kick on purpose and locked it. They name it as a deliberate rub. The
review reports it as a deliberate rub (information), not as a flam warning. When they ask for new bass lines in that
section, every proposal keeps the rub exactly (same start, pitch, length), says so, does not count it against the line,
and the change preview they approve does not touch it; after approval the rub is still in the song.

**Why this priority**: AC-1; a rule that "fixes" a deliberate feel destroys the person's intent.

**Independent Test**: backlog.r8_099.ac01 passes; backlog.r8_099.ac01_planted (rubs treated as MG-208 flams) fails its
oracle.

**Acceptance Scenarios**:

1. **Given** a locked bass note 10 ticks after a kick named as a deliberate rub, **When** the bass is reviewed, **Then**
   there is one `bass.deliberate_rub` information finding at its bar, no `bass.flam` for it, and the flam count
   excludes it.
2. **Given** the same request, **When** bass lines are proposed for its section, **Then** every candidate keeps the rub
   unchanged, lists it as kept, its flam count excludes it, and its rationale names the kept rubs.
3. **Given** the first candidate, **When** it is staged and the person approves it, **Then** the staged preview does not
   list the rub as changed and the approved song still holds it.
4. **Given** a named note that is unknown, not locked, or not within the flam window of a kick, **When** reviewed or
   proposed, **Then** the request is refused with `orch.bass.rub` and nothing is proposed.

### User Story 2 - The bass meets the syncopated kicks (Priority: P1)

A person asks the specialist to weigh the syncopated kicks: kick onsets that fall off the beat. The review counts them,
how many a bass start meets exactly, and lists each missed one as information. Proposals add that share to their ranking
and rationale.

**Why this priority**: AC-2; off-beat kicks carry the groove, and MG-208 weighs every kick alike.

**Independent Test**: backlog.r8_099.ac02 passes; backlog.r8_099.ac02_planted (the option ignored, MG-208 behaviour)
fails its oracle.

**Acceptance Scenarios**:

1. **Given** a drum part with 3 off-beat kicks of which the bass meets 1, **When** reviewed with the option, **Then** the
   measures show 3 syncopated kicks, 1 met, share 0.3333, and 2 `bass.syncopated_kick_missed` findings at their bars.
2. **Given** the option on a proposal, **When** candidates are ranked, **Then** each candidate's score equals the MG-208
   score times 0.8 plus 0.2 times its syncopated share (0.5 when the section has no syncopated kick), the order follows
   that score, and the rationale states the share.
3. **Given** no option, **When** reviewed or proposed, **Then** findings, measures, JSON, candidates, scores and rationales
   equal MG-208's byte for byte.

### Edge Cases

- A named rub whose kick has moved away is refused (`orch.bass.rub`) on the next request.
- A kick exactly on the bass start is aligned, not a rub; a named note there is refused (not within the flam window).
- A rub outside the proposed section is kept by MG-208's lock rule and listed as kept.
- A candidate whose dry run would lose a rub (never expected while locks hold) is dropped with "lost deliberate rub".
- No drum track: a named rub is refused (no kick); the syncopated share is not applicable (-1) and lists nothing.
- Duplicate ids in the named list count once.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The review and proposal requests MUST accept an optional list of deliberate rubs (bass note ids) and an
  optional syncopated-kick switch; both default to off.
- **FR-002**: A named rub MUST be a note of the reviewed bass track, locked by the person, starting within MG-208's flam
  window of a kick but not on it; otherwise the request MUST be refused with `orch.bass.rub` naming the note.
- **FR-003**: The review MUST report each named rub as an information finding `bass.deliberate_rub` at its bar and MUST
  NOT count it as a flam or report a flam for it; the measures MUST count the rubs.
- **FR-004**: Every proposed candidate MUST keep each named rub unchanged (start, pitch, length, velocity), MUST list the
  kept rubs, MUST exclude them from its flam count and score, and MUST state them in its rationale; a candidate that
  loses one MUST be dropped.
- **FR-005**: With the switch on, a syncopated kick MUST be a kick onset not on a beat of its bar (beat = the metre's
  denominator note); the measures MUST count syncopated kicks and those a bass start meets exactly, and their share
  (-1 when none); each missed one MUST be an information finding `bass.syncopated_kick_missed` at its bar.
- **FR-006**: With the switch on, a candidate's score MUST be 0.8 x the MG-208 score + 0.2 x its syncopated share (0.5 when
  not applicable), rounded to 4 places, and its rationale MUST state the share.
- **FR-007**: With both options off, every MG-208 output MUST be byte-identical; new JSON fields MUST appear only when an
  option is set.
- **FR-008**: The feature MUST call no provider, MUST change nothing until the person approves a staged proposal, and MUST
  keep the bass specialist's role tools unchanged.

### Key Entities

- **Deliberate rub**: a person-locked bass note named as intended timing friction against a nearby kick.
- **Syncopated kick**: a kick onset off the beat grid of its bar.

## Success Criteria *(mandatory)*

- **SC-001**: In the AC-1 fixture, 1 of 1 named rub is reported as deliberate, 0 flam warnings name it, 100% of
  candidates keep and list it, and it is present after approval.
- **SC-002**: In the AC-2 fixture, the syncopated measures equal an independent recount (3 kicks, 1 met), and every
  candidate score equals the stated formula.
- **SC-003**: Each planted fault fails its oracle (2 of 2 caught).
- **SC-004**: The existing MG-208 tests pass unchanged.

## Assumptions

- The flam window is MG-208's (an eighth of a quarter note), so the rub rule follows MG-208's own definition.
- Locking is the person's existing way to protect notes; the rub list is a label on top of locks, not a new lock.
- "Meets" means an exact common start, MG-208's alignment rule.
