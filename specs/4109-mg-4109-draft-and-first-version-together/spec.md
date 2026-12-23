# Feature Specification: A refused suggestion leaves no draft branch behind (MG-4109)

**Feature Branch**: `fix/draft-merge-faults`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Found by the re-check of MG-2516 (T009) on batch P, 2026-12-22. When an assistant, a role or a tool offers a
suggestion (a candidate version of the song), it is stored on its own new draft branch. The draft branch is written first
and the suggestion second, as two separate steps. When the second step is refused, the draft branch stays behind with its
"branch created" record, although nothing was saved: a lock mark changed on one of two tracks (or sections) with the same
name, which the early check by names does not see but the version check by identity does; a failed write to the song's
storage; a failed new number. The empty suggestion (no change) was fixed in batch P. Predecessors MG-331 (refusals leave
nothing behind), MG-560 (a draft left by a stopped process is reused).

## Clarifications

### Session 2026-12-22

- Q: What counts as "a second program" reading the song for AC-3? → A: A second, independent opening of the same project folder's song file (its own connection, as another program has), made before the save and read after it; the program's own open copy is not used for the check.
- Q: Should a lock move between same-named tracks or sections be caught by the early check, before anything is written? → A: No new early check is needed, and the early checks stay as they are. Correction found on the q-try build (2026-12-22): such a suggestion never reaches the version check. Its lock list no longer matches the music, so the first early check (`encodeEnvelope` in `saveCandidate`) refuses it with `ws.envelope.locks` before any branch is made, as it did before this feature. AC-1 is therefore not a fault of today's code, and its test stays only as a guard.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A refused suggestion leaves nothing (Priority: P1)

A suggestion whose lock marks in the music differ from the lock list it carries (the second of two tracks called "Guitar"
marked locked while the list still names one "Guitar") is refused by the version check, because only the person may lock or
unlock. The list of branches and the song's history look exactly as before. Re-reading the code (analysis I1): every door
today rebuilds the lock list from the music (document_bridge.cpp:56, envelope.cpp:264, workbench_bridge.cpp:135) and the
early check refuses any lock moved or removed (state.cpp:447-476), so such a suggestion reaches the version check only
through a caller of the saving step that hands in its own lock list; the story guards that step for every caller.

**Why this priority**: every refused suggestion today leaves an empty draft branch in the person's branch list, and the
history records a branch that holds nothing.

**Independent Test**: count the branches and the history records, offer the suggestion to the saving step, see it refused,
count again: the same numbers. With the old order planted back (branch first, version second), one branch and one record
more (caught). The assistant's way (MCP `song.propose`) is tested with the storage failure of Story 2, which every door meets.

**Acceptance Scenarios**:

1. **Given** a song with two same-named tracks, one locked, **When** a suggestion marks the other one locked as well while its
   lock list still names one, **Then** it is refused (`ws.envelope.locks`, the lock list does not match the music; see the
   Clarifications correction), and the number of branches and of history records is unchanged.
2. **Given** a song with two same-named sections, one locked, **When** a suggestion marks the other one locked the same way,
   **Then** the same holds.

---

### User Story 2 - A storage failure leaves nothing (Priority: P1)

The song's storage fails while the suggestion is being written. The suggestion is reported as not saved, and nothing of it,
neither the draft branch nor its record, remains.

**Independent Test**: plant a storage failure at the moment of writing; the suggestion is refused with the storage error,
and the branches and records are as before.

**Acceptance Scenarios**:

1. **Given** a storage that fails at the next write, **When** a valid suggestion is offered, **Then** it is reported as not
   saved (an error, never a saved candidate), and the number of branches and records is unchanged.

---

### User Story 3 - Branch and first version appear together (Priority: P2)

Whoever looks at the song, the person's studio or a second program reading the same song at the same time, sees either no
new draft branch or a draft branch that already holds the suggestion; never an empty one.

**Independent Test**: save a suggestion into a song kept in a project folder; a second, independent opening of that song
file (Clarifications) sees the new branch with the suggestion as its head; after a refused suggestion it sees no new branch.

**Acceptance Scenarios**:

1. **Given** a song in a project folder opened by two readers, **When** one saves a suggestion, **Then** the other sees the
   draft branch with the suggestion as its newest version.
2. **Given** the same, **When** a suggestion is refused, **Then** the other sees no new branch.

---

### User Story 4 - Older leftovers stay (Priority: P3)

An empty draft left behind by an older version of the program (or a stopped process) stays readable. It is reused when a
suggestion of the same name is made on the same version (MG-560), and it is never deleted by itself.

**Independent Test**: plant an empty draft as the old order left it; open the song: the draft is listed and readable; a
new suggestion on the same version is stored on it; a refused one leaves it as it was.

**Acceptance Scenarios**:

1. **Given** an empty draft left by an older version, **When** the song is opened and suggestions are offered, **Then** the
   draft is still listed and readable, a matching suggestion is stored on it, and nothing deletes it.

### Edge Cases

- A suggestion that is refused before anything is written (invalid, empty, a lock change visible by name, changed locked
  music) keeps being refused early as today.
- Two suggestions offered at once for the same version get two different draft names, as today.
- The storage reports a failure although it stored the writes (uncertain outcome): the suggestion is reported as not saved;
  whatever is visible afterwards is a branch with its version, never a branch alone.
- A failed new number (identity) before anything is written: nothing is written.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Storing a suggestion on a new draft branch MUST write the branch, its "branch created" record and the
  suggestion's version in one step that is either stored whole or not at all.
- **FR-002**: When the version is refused (lock change, locked music, no change, stale base) or the storage fails, the
  number of branches and of history records MUST be unchanged and the caller MUST get the error, never a saved candidate.
- **FR-003**: Every door that stores a suggestion MUST get this behaviour through the one shared saving step: MCP
  `song.propose` and `mgl.compile_candidate`, `studio part`, the studio's composer session, the candidate store, the full-song
  workflow, parallel roles, critique revisions and partial acceptance.
- **FR-004**: A reader in another program MUST never see the new draft branch without its first version.
- **FR-005**: Empty drafts left by older versions MUST stay listed and readable, MUST still be reused as MG-560 decided, and
  MUST NOT be deleted by this feature.

### Key Entities

- **Draft branch**: a branch of kind draft holding one suggestion, named after its stem and the version it starts from.
- **History record**: the song's event list; "branch created" and "version committed" are the two records of a suggestion.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 2 of 2 refused lock-mark suggestions (track, section; the lock list as the caller handed it) leave the branch and record counts unchanged; with the
  old order planted back, 1 branch and 1 record more are found (caught).
- **SC-002**: 1 of 1 planted storage failures leaves the counts unchanged and returns an error; with the old order planted
  back, 1 branch and 1 record more (caught).
- **SC-003**: A second reader sees the branch with its version in 1 of 1 saved cases and no new branch in 1 of 1 refused cases;
  with the old order planted back, it sees an empty draft between the two steps (caught).
- **SC-004**: 1 of 1 planted old empty drafts stays listed, readable and reused, and a refused suggestion leaves it as it was
  (planted: the old draft removed before the check, the listing fails, caught).

## Assumptions

- The early checks before writing stay as they are (MG-331); the one-step write is the guarantee for everything they miss.
- Old leftovers are not cleaned up automatically (the person's history cleanup is the place for that, outside this feature).
- No MGL schema or grammar change; `theory::instrumentForTrack`, frozen hashes and paper deviations are untouched.
- The workspace service file is shared with another agent's approval work; this change stays in the branch-writing part.
