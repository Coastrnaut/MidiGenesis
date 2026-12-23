# Feature Specification: The studio keeps a complete Claude Code reply even when the program does not end by itself

**Feature Branch**: `fix/recheck-studio-1`
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-4067 (dependency MG-1208; re-check MG-1208 G1). A Claude Code run that wrote its whole reply and then did
not end by itself (idle limit, wall limit, or Cancel after the last line) is reported as an empty failure; the studio saves
no reply file and no raw stream, so only a second paid send brings the song back.

## Clarifications

### Session 2026-12-22

- Q: Where is a reply kept unused after Cancel saved, and how can a reader tell it was not used? → A: In the same reply file
  as a used reply (the call's reply file in the provider folder); the call record says `reply_kept: unused_after_cancel`
  (a complete reply after the limit ended the program says `complete_after_end`).
- Q: Where is the raw stream of a send without a usable reply saved? → A: Next to the reply files in the provider folder,
  one file per call (the call's stream file), named in the call record as `stream_path`; it is local and never part of
  the portable archive.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A complete reply is kept when the program has to be ended (Priority: P1)

A person sends a request to Claude Code from the studio. The program writes its whole reply, including the closing result
line, and then stays alive until the studio's limit ends it. The person gets the whole reply, marked complete, with a note
that the program had to be ended; the reply is saved in the song's provider folder and nothing is sent again.

**Why this priority**: the usage is already spent; throwing the reply away costs a second paid send.

**Independent Test**: a stand-in program writes a complete reply and then hangs; the studio's limit is one second.

**Acceptance Scenarios**:

1. **Given** a stand-in that writes a complete reply and stays alive, **When** the studio sends through the Claude Code
   route and the idle limit ends the program, **Then** the send is a success with the stand-in's reply text, the reply file
   is in the provider folder, the call record says the program was ended at the idle limit and that the reply was complete,
   and the program was started once.

### User Story 2 - Cancel after the last line keeps the reply, unused (Priority: P2)

**Acceptance Scenarios**:

1. **Given** the program has written its complete reply, **When** the person cancels before it ends, **Then** the send
   reports cancelled (the reply is not used), and the reply is saved in the provider folder with the call record naming it
   as kept and unused.
2. **Given** the program has not written its result line, **When** the person cancels, **Then** it stays a plain cancel.

### User Story 3 - A reply cut off before its result line stays a failure, and what arrived is saved (Priority: P3)

**Acceptance Scenarios**:

1. **Given** the program writes part of a stream without the result line and then hangs, **When** the limit ends it,
   **Then** the send is a failure with the limit's code, and the raw stream that arrived is saved in the provider folder.

### Edge Cases

- A run that ended by itself is unchanged.
- A complete reply that the stream itself marks as an error (refusal, error result) stays that failure.
- A run that never started saves nothing.
- Nothing is sent again by itself in any of these cases: one start per send.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A reply is complete when its closing result line arrived and reports success (text from earlier lines alone
  does not count). When the stream holds such a complete, successful result and the program was ended by the idle or wall limit, the
  reply MUST be returned as a success with its text, and the call record MUST name how the run ended (`run_end`) and say
  `reply_kept: complete_after_end`.
- **FR-002**: When the person cancels after a complete, successful result, the send MUST report cancelled, and the reply
  MUST be saved in the call's reply file in the provider folder, with the call record saying `reply_kept: unused_after_cancel`.
- **FR-003**: When the stream has no complete result, the run's failure MUST be returned as today.
- **FR-004**: For every started send that does not return a usable reply, the raw stream that arrived MUST be saved in the
  song's provider folder as the call's stream file (local, never in the portable archive) and named in the call record as
  `stream_path`.
- **FR-005**: Nothing MUST be sent again by itself; each send starts the program at most once.
- **FR-006**: The acceptance test MUST go through the studio's Claude Code route with the fake stand-in program (never the
  real program), and a planted fault (the empty failure as before) MUST make it fail.

### Key Entities

- **Call record**: the studio's record of one Claude Code send; gains how the reply was kept (complete after the program was
  ended, kept unused after Cancel) and the path of a saved raw stream.

## Success Criteria *(mandatory)*

- **SC-001**: With a stand-in that hangs after a complete reply, 1 of 1 sends returns the full reply text and 1 reply file
  exists; the program is started exactly once.
- **SC-002**: With Cancel after the complete reply, the send reports cancelled and 1 reply file exists.
- **SC-003**: With a stream cut off before its result, the send fails and 1 raw stream file exists.
- **SC-004**: 0 automatic second sends in all cases.

## Assumptions

- The studio's idle limit value stays as it is (out of scope); the re-check's G2-G4 are out of scope.
- The provider folder is the existing local folder of the song's Claude Code calls; it is not part of the portable archive.
- The factory route already keeps its raw stream; it is unchanged.
