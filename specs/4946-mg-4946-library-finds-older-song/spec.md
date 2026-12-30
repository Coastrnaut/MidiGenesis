# Feature Specification: The song library finds a song of an older format where it lies

**Feature Branch**: `feat/mg-4909-older-format-not-damaged` (ledger id MG-4946, spec folder `specs/4946-mg-4946-library-finds-older-song`)

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4946, the lead's brief of 2026-12-25; found while MG-4909 was built.

## Background (facts at e20ee84cff)

- The song library remembers for each song its identity, title, place and numbers of versions and branches. To fill or use it, the
  program opens each song for reading only. A song of an older format can't be opened that way before its upgrade.
- `library rebuild` therefore lists a healthy older song as unreadable.
- `library resolve` finds nothing at the remembered place. It calls the song missing, or, when one copy that it can read lies elsewhere,
  says that the song moved and makes the library point to that copy. Work then goes on in the wrong one of two songs.

## Clarifications

### Session 2026-12-25

Autonomous run: each question is answered with a documented default (reversible).

- Q: Does the library upgrade an older song so that it can read it? → A: No. Looking a song up never changes it; the person upgrades it by
  opening it or changing it.
- Q: Does an entry say that its song has an older format? → A: No. The person need not do anything about it, and `health` says it.
- Q: Is a song that is busy or damaged at its remembered place kept as well? → A: Not in this feature; MG-5016 covers both cases.
- Q: What do the numbers of an older song count? → A: Every stored version, also one that no branch reaches any more; for a song of the current
  format the library counts those that a branch reaches. The entry doesn't say "interrupted" from the last session's own record, because
  that record isn't read before the upgrade; a session that ended without closing the song is still named.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The library keeps pointing to the person's song (Priority: P1)

A person has a song of an older format in the library and an old copy of it in another folder. They ask the library where the song is.
It names the remembered folder.

**Why this priority**: today the library points to the copy, and the person may go on working in it.

**Independent Test**: put an older song at its remembered place and a copy beside it, resolve the song, and compare the folder.

**Acceptance Scenarios**:

1. **Given** a healthy song of any older format at its remembered place, **When** the person runs `library resolve`, **Then** the answer
   is "found" with that place.
2. **Given** the same song and one copy elsewhere that this program can read, **When** the person runs `library resolve`, **Then** the
   answer is still "found" with the remembered place, and the copy is only listed.
3. **Given** another song at the remembered place, **When** the person resolves, **Then** that song is never named in place of the one
   asked for, as today, also when it has an older format.

---

### User Story 2 - The library lists an older song like any other (Priority: P1)

A person builds the library anew over a folder with older songs. Each stands there with its title, its numbers of versions and branches
and the time of its last change.

**Why this priority**: today it stands there as unreadable, which looks like damage.

**Independent Test**: list the same song in the current and in an older format and compare the two entries.

**Acceptance Scenarios**:

1. **Given** a folder with a healthy song of an older format, **When** the person runs `library rebuild` and `library list`, **Then** the
   entry has the state "ok" and the same title, numbers and last change as the same song in the current format (for a song whose every version is
   reached by a branch; otherwise the older entry counts every stored version).
2. **Given** the same song, **When** the library has read it, **Then** no file in its folder has changed: no upgrade, no safety copy.

### Edge Cases

- An older song whose record cannot be read: listed as unreadable, as today.
- A song of a newer program version: as today.
- A song that is upgraded by another program while the library reads it: read once more in its new format.
- A song at its remembered place that is busy or damaged: as today it counts as not there. MG-5016 changes that.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `library rebuild`, `library list` and `library resolve` MUST read identity, title, numbers of versions and branches, position
  and last change of a song of any older format, and treat the song like one of the current format, except that its numbers
  count every stored version (Clarifications).
- **FR-002**: `library resolve` MUST answer "found" for an older song at its remembered place and MUST NOT point the library to a copy.
- **FR-003**: Reading an older song for the library MUST NOT change any file in its folder, apart from the two journal helper files (`-wal`,
  `-shm`) that any reader may make; they are no part of the song.
- **FR-004**: The command line guide MUST say that a song of an older format is listed and found without being upgraded. Accepted when its
  section on the song library says so.

### Key Entities

- **Library entry**: identity, title, place, state, numbers of versions and branches, position, last change.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the oldest and the newest older format, resolve names the remembered place in 100% of the tested cases, with and without a
  copy elsewhere; before this change it did in none.
- **SC-002**: For a tested song whose every stored version is reached by a branch, all 6 compared facts of an entry (state, title, versions,
  branches, position, last change) equal those of the same song in the current format.
- **SC-003**: 0 files of the older song's folder change, the two journal helper files left out.
- **SC-004**: Each planted fault of quickstart.md turns its named test red.

## Assumptions

- No new text appears; the library's answers keep their words.
- Whether the song is damaged is not the library's question; `health` and `validate` answer it (MG-4909).
