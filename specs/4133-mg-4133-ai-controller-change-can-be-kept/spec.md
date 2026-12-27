# Feature Specification: A paid AI edit that changes only controllers or bends can be kept and applied (MG-4133)

**Feature Branch**: `fix/mg-4132-4133-candidates`

**Created**: 2026-12-22

**Status**: Draft

**Input**: re-check of MG-3578 (C:/GIT/MidiGenesis-tmp/rechecks/MG-3578.md, G2). The AI verb panel asks for edits of
controllers and bends, and the reply check accepts such a reply, but the store of kept candidates compares notes only,
calls it "unchanged" ("changes no note"), and the panel clears the paid reply.

## Clarifications

### Session 2026-12-22

- Q: What does "the reply's text stays available" show when the store refuses to keep it? → A: the panel keeps the
  preview of the checked reply (its changes per lane and its clauses) on screen with the line "Not kept (code): reason",
  Apply off and Cancel on; the reply is never sent again and nothing is written (lead default, reversible).
- Q: Which words name a controller-only change in the panel? → A: the kept line reads "Kept as candidate <id>
  (changes: controllers)"; the list of kinds is the fixed list of MG-4132 FR-002, with bends counted as controllers.
- Q: Which edits count as "nothing at all"? → A: a result equal to its base in everything except the song's id
  counter (the same whole-song rule as MG-4132).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A controller-only AI edit is kept, applied and undone (Priority: P1)

A person asks the AI verb panel for an edit such as "add a pedal to the piano in bars 5-8". The reply changes only a
controller curve (or only a bend). The result is kept as a candidate, the panel says that it changes controllers, the
person applies it, and Undo puts the old controllers back.

**Why this priority**: today the paid answer is lost and the person cannot use it.

**Independent Test**: the AI verb panel offscreen with a stand-in reply that changes only a controller curve: the panel
says "Kept as candidate ..." and names controllers, Apply writes the new curve, Undo restores the old one. The same with a
reply that changes only a bend.

**Acceptance Scenarios**:

1. **Given** a stand-in reply that changes only a controller curve, **When** it arrives, **Then** it is kept as a
   candidate and the panel says it changes controllers (no notes).
2. **Given** that candidate, **When** the person applies it, **Then** the song has the new curve; **When** the person
   then presses Undo, **Then** the old curve is back.
3. **Given** a stand-in reply that changes only a bend, **When** it arrives and is applied, **Then** the same holds for
   the bend.

### User Story 2 - A reply that changes nothing is still refused (Priority: P1)

**Independent Test**: a stand-in reply equal to the song is refused (`ai.verb.no_op` in the panel); a result equal to its
base is refused by the store with `candidate.unchanged`.

**Acceptance Scenarios**:

1. **Given** a reply that changes nothing at all, **When** it arrives, **Then** it is refused: in the panel by the reply
   check as today (`ai.verb.no_op`), and in the store (the core and `studio chart patch`) with `candidate.unchanged`,
   the reason saying it changes nothing in the song.

### User Story 3 - A reply that cannot be kept stays readable (Priority: P2)

**Independent Test**: a stand-in reply that is kept once and arrives again (refused as `candidate.duplicate`): the
panel still shows the reply with the reason, offers no Apply, and nothing is sent again.

**Acceptance Scenarios**:

1. **Given** a reply that the store refuses for any reason, **When** it arrives, **Then** the panel keeps showing the
   reply's text with the code and reason, Apply stays off, and no request is sent again by itself.

### Edge Cases

- A reply that changes notes and controllers: kept as today; the panel names both.
- A reply whose only change is the song's id counter: nothing changed (refused as unchanged; Clarifications).
- Records kept before this change keep their ids and hashes (no record from before can be controller-only, since the
  store refused those).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The store of kept candidates MUST keep a candidate whose result differs from its base in controllers or
  bends only (or any other part of the song), and MUST refuse with `candidate.unchanged` only a result equal to its
  base in everything; the reason then says it changes nothing in the song.
- **FR-002**: The record of a candidate that changes anything besides notes MUST carry a hash of its whole result (so two
  such candidates with the same details and notes are not one); records of candidates that change notes only, and every
  record saved before this change, MUST keep today's record text, id and hashes.
- **FR-003**: A saved candidate of FR-001 MUST be read back from the project, checked, applied and undone like any other.
- **FR-004**: The AI verb panel MUST name what a kept candidate changes (notes, controllers, and the other kinds of
  MG-4132 FR-002) when it says it was kept.
- **FR-005**: When the store refuses a reply for any reason, the panel MUST keep the reply's preview visible with the
  line "Not kept (code): reason", keep Apply off and Cancel on, and send nothing again by itself.

### Key Entities

- **Kept candidate**: as in MG-4132; for a candidate that changes anything besides notes the record also carries a hash
  of its whole result.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A controller-only and a bend-only stand-in reply are each kept, applied and undone (2 of 2).
- **SC-002**: A reply that changes nothing is refused as unchanged.
- **SC-003**: The planted fault "today's note-only comparison" makes the tests fail.
- **SC-004**: Records of candidates that change notes only, and saved records from before, have the same id and hashes as
  before, byte for byte.
- **SC-005**: A refused reply stays readable with its reason; the number of requests sent does not grow.

## Assumptions

- The reply check already accepts controller and bend edits; only the store and the panel change.
- MG-3939 (keeping the text of a reply that cannot be saved) is not built yet; FR-005 covers the panel's own case of a
  store refusal and leaves the rest to MG-3939.
- The change kinds and their words are those of MG-4132 FR-002 (one list for both features).
- Every test uses stand-in replies through the mock transport; no real model, provider or command-line AI is called.
