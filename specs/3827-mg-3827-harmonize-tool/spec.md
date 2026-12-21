# Feature Specification: Harmonize tool for AI sessions

**Feature Branch**: `feat/g-engines-4`

**Created**: 2026-12-21

**Status**: Draft

**Input**: MG-3827, follow-up of MG-1469. AC-1: given a melody and an open session, `melody.harmonize` called with the melody track proposes the same chords and chord track as `midigenesis harmonize`, and changes nothing until the proposal is accepted.

## Clarifications

### Session 2026-12-21

Decided with documented defaults (reversible); no question went to the owner.

- Q: Session songs are written plans. Does the proposal change the plan? → A: No. The chords and the chord track are added to the notes; the plan text stays, and the answer says so. Later changes to the candidate keep the track, but writing the song again from the plan text alone does not bring it.
- Q: How can the tool and the command never drift apart? → A: Both use one shared rule for the whole step, not only for the choice of chords, and the test compares the tool with the real command.
- Q: Which locks count? → A: Those of the command, then the check every candidate passes. A locked melody can still be harmonized, because it is not changed.
- Q: Is a taken track name solved by choosing another name? → A: No. It is refused as in the command, so a second call never adds a second chord track unnoticed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Ask an assistant for chords under a melody (Priority: P1)

A person has a song with a melody open in a session with an assistant and asks for chords under it. The assistant names the melody track and gets a proposal: the chords and a new chord track, the same as the command line would write.

**Why this priority**: It is the whole feature.

**Independent Test**: Run the command and the tool on the same song and compare the chord list and the chord track.

**Acceptance Scenarios**:

1. **Given** an open session with a song that has a melody track, **When** the tool is called with that track, **Then** the proposal's chord list and chord track equal those the command writes for the same song and options, and every other track is unchanged.
2. **Given** that call, **When** it returns, **Then** the open song has its old revision, notes and chords and no file was written; the proposal waits as a candidate that can be discarded.
3. **Given** the call, **When** it returns, **Then** the assistant is told the bars, the progression, how many strong melody notes the chords hold, and which other tracks still play the old chords.

---

### User Story 2 - A refused request says why (Priority: P2)

**Why this priority**: An assistant must be able to correct its request.

**Independent Test**: Make each wrong request and read the answer.

**Acceptance Scenarios**:

1. **Given** a track that does not exist, a drum track, an empty track, a chord-track name that is taken or a song without a free melodic channel, **When** the tool is called, **Then** it is refused with the same reason as the command, and nothing is stored.
2. **Given** a song that changed since the assistant read it, **When** the tool is called with the old revision, **Then** it is refused and nothing is stored.
3. **Given** a session without the permission to write candidates, **When** the tool is called, **Then** it is refused.

### Edge Cases

- Two tracks have the same name: the assistant can name the track by its id; the bare name is refused, never guessed.
- Locked chords, locked sections and locked chord regions keep what they have, as with the command.
- The song declares no key: the assumed key is named in the answer.
- No melody note falls on a strong beat: the answer says so instead of giving a share.
- The call names an earlier candidate: the proposal builds on that candidate.
- The call runs out of the time a tool call may take: it is refused as too slow and no candidate is left behind.
- A track name that came from a file holds line breaks or other control text: the answer shows it as one plain line.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: There MUST be a tool `melody.harmonize` that takes the session, the song, its revision and the melody track, and optionally a candidate to build on, the grammar, whether bars may be split, and the name of the chord track, with the command's defaults.
- **FR-002**: Its proposal MUST have the same chord list and the same chord track (name, role, instrument, channel, notes) as the command writes for the same song and options.
- **FR-003**: It MUST store the result as a candidate only: the open song and every file stay unchanged.
- **FR-004**: It MUST need the same permissions as the other tools that store candidates, and refuse a stale revision and any change of locked material.
- **FR-005**: Every refusal of the command MUST be a refusal of the tool with the same reason, with nothing stored.
- **FR-006**: The answer MUST name the candidate, the bars, the progression, the strong-note counts, the assumed key if any, and tracks that still play the old chords.
- **FR-007**: The command's output, notes and files MUST be the same as before.
- **FR-009**: Track names in the answer MUST be plain single lines, as in the other tools.
- **FR-008**: The answer MUST say that the chord track belongs to the notes and not to the written plan, if the song has a plan.

### Key Entities

- **Candidate**: the existing stored proposal of a session.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the test song and at least 3 option sets, 100% of the chords and chord-track notes equal the command's.
- **SC-002**: After a call the open song's revision is the same; a planted tool that writes at once and a planted tool with other chords are both caught.
- **SC-003**: Every refusal in User Story 2 leaves the number of candidates unchanged.

## Assumptions

- The tool is offered by the session server for assistants outside the studio. The tool subsets of the studio's own roles stay as they are, so no text sent to a provider changes.
- The key is the song's starting key, as in the command. Following a key change is MG-3828.
- Only the person accepts a candidate, in the way every other candidate is accepted; this tool cannot accept one, and that way is not changed.
- The tool itself sends nothing anywhere: it works on the open song on the same computer.
- Depends on MG-1469 (the harmonizer, on the same branch).
