# Feature Specification: A sent song can say which version it was made from (MG-4772)

**Feature Branch**: `feat/mg-4772-4773-made-from`

**Created**: 2026-12-25

**Status**: Draft

**Input**: User description: "An optional 'made from version' argument on the routes that take a whole song, album or plan text from the
caller. When it is given and names another version than the current one, the content is refused and what would be lost is named. Without
it, today's behaviour."

## Background

Several commands and tools take a complete song, album or plan. The caller also sends the token of the current version, which proves only
that the caller has *seen* that version. It does not say which version the sent content was *made from*. An assistant that reads the song
again to get a fresh token, and then sends the score it prepared an hour ago, replaces every note added since (research report R274). The
program accepts it, because it cannot know better. MG-4736 states this limit (FR-006); this feature closes it for callers who say where
their content comes from.

## Clarifications

### Session 2026-12-25 (autonomous defaults, recorded as reversible decisions)

- Q: Is content from another version refused, or taken and shown as a difference? → A: Refused, and the refusal shows the difference. A
  program that takes it first has already replaced the newer work (FR-002, FR-004).
- Q: What if the named version and the current one hold the same content, as after an undo? → A: It is stored; nothing can be lost (FR-002).
- Q: What if the named version cannot be found? → A: Refused; a check that silently did not happen would be worse than none (FR-005).
- Q: Which versions count? → A: The last 1000 of the branch the content is sent to, with the versions it was started from; all revisions
  of the album (FR-005).
- Q: What is the argument called? → A: As its neighbours are written: `madeFrom` in workspace commands, `made_from` in tools, `--made-from` on
  the command line. It takes the version's token; where the command names versions by id, it also takes the id (FR-001).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An old score with a fresh token is refused (Priority: P1)

A person's script or an assistant sends a complete score together with the version it was made from. The song has moved on since. The
program stores nothing, names both versions and says which newer notes the score does not have.

**Why this priority**: this is the way work gets lost today.

**Independent Test**: a score made from version 2 is sent to a song at version 3 with the newest token and "made from version 2".

**Acceptance Scenarios**:

1. **Given** a song at version 3 whose last version added two lead notes, and a score made from version 2, **When** it is sent as a change
   with the newest token and "made from version 2", **Then** it is refused, nothing is stored, and the answer names both versions and
   "Lead", the bar and the number of notes.
2. **Given** the same, **When** it is sent as a proposal by an assistant, **Then** it is refused in the same words and no draft is made.
3. **Given** the same score made again on version 3, **When** it is sent with "made from version 3", **Then** it is stored as today.
4. **Given** a preview of the change is asked for, **When** the score was made from version 2, **Then** the preview is refused too.

### User Story 2 - An old plan or album is refused (Priority: P2)

The same question can be answered for a plan text and for a whole album, because both replace what is there.

**Why this priority**: the loss is the same, but these routes are used less often.

**Independent Test**: a plan and an album made from an older version are sent with the newest token and their version.

**Acceptance Scenarios**:

1. **Given** a song whose plan got another tempo in version 3, and a plan text made from version 2, **When** the plan is applied, previewed or
   compiled as a proposal with "made from version 2", **Then** it is refused, nothing is stored, and the answer names both versions, the
   tempo and any newer notes.
2. **Given** an album whose second revision added a track, and an album file made from the first, **When** it is stored with the newest token
   and "made from" the first, **Then** it is refused, nothing is stored, and the answer names both revisions and the track.

### User Story 3 - Nothing changes for others (Priority: P1)

A caller who does not name a version gets exactly the answers of before.

**Why this priority**: scripts and assistants in use must go on working.

**Independent Test**: every route is used without the argument, and the answers and stored bytes are compared with before.

**Acceptance Scenarios**:

1. **Given** any of the routes without the argument, **When** content is sent, **Then** the answer, the stored version and its content hash
   are the same as before this feature.

### Edge Cases

- The named version has the same content as the current one, for example after an undo: nothing would be lost, so the content is stored.
- The named version is not in the history of the branch, or the text is not a version at all: refused, nothing stored, with a message that
  says how to name one. It is never ignored.
- The argument is given where no complete content is sent: refused as a wrong use, so that nobody believes a check took place.
- The score already has the newer notes although it was made from an older version: still refused, because other parts can be old. The
  answer names no notes.
- The caller's token is old as well: the existing refusal for an old token comes first.
- The older version cannot be read: refused; the answer names both versions and says that what changed since could not be read.
- Many tracks changed: all are named; a text answer stays on one line per sentence and its size is bounded.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: These routes MUST take an optional argument that names the version the sent content was made from: the workspace commands
  `change.commit` and `change.stage` with a score; `song.propose` with a score; `mgl.compile_candidate` for a song; `studio plan apply`;
  `midigenesis_ws album set`.
- **FR-002**: When the argument names another version than the current one of that branch or album, and the contents of the two differ, the
  route MUST refuse as stale and store nothing.
- **FR-003**: The refusal MUST use the sentence and the code of MG-4736 (`ws.service.stale`; for albums the album's own stale code), name both versions, and say
  how to go on.
- **FR-004**: The refusal MUST name what would be lost: for a score the newer notes it lacks (part, bars, number),
  the notes removed or changed since that it would bring back, and any changed tempo, metre, key, chords, sections or locks; when it can name
  nothing, it says "What changed since is not in the notes."; for a plan the changed
  parts of the plan and the notes added since; for an album the changed tracks and album settings.
- **FR-005**: A version that cannot be found among the last 1000 versions of that branch, or the revisions of that album, MUST be refused, with nothing stored;
  for a song the answer says that it "is not among the last 1000 versions of this song's branch main".
- **FR-006**: Without the argument every route MUST answer and store exactly as before; only the descriptions of the commands and tools gain
  the argument.
- **FR-007**: The argument MUST NOT become part of the score, the plan or the album: no text, stored format or hash changes.
- **FR-008**: The argument MUST be described where the route's other arguments are described: the tool's own description of its input, the
  command's usage text, and the command-line reference.
- **FR-009**: Giving the argument without complete content MUST be refused as a wrong use.

### Key Entities

- **Made-from version**: the version of the song or album that the sender changed to get the content; named by its token or its id.
- **What would be lost**: newer notes, changed plan parts or changed album entries, worked out from the stored versions.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On all 6 routes, content made from an older version and named so stores nothing (0 new versions, 0 new drafts).
- **SC-002**: On all 6 routes, the refusal names both versions and what would be lost.
- **SC-003**: Every existing check of these routes passes unchanged.
- **SC-004**: For each route, taking the check out again makes that route's test fail.

## Assumptions

- The answer is honest only when the caller is: a caller who names the current version for an old score is believed.
- Showing the difference in the refusal is enough; a merge by itself is not wanted, because a merge of an unknown intention can go wrong.
- MIDI files have their own way (`midigenesis_ws reimport --origin`, MG-4766).
- `midigenesis_ws candidate edit --from` is out of scope, although it takes a whole score: it names the candidate that the score was made from
  (`--id`), keeps the score as that candidate's child and does not change the song.
- A proposal kept by the program already remembers its version (MG-4736); nothing is asked there.
- New visible wording is listed for the owner.
