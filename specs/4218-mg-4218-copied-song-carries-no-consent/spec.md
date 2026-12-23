# Feature Specification: A copied, restored or archived song carries no provider consent

**Feature Branch**: `fix/mg-4218-copied-song-consent`
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-4218 (ledger scope and acceptance AC-1..AC-5). The command line page (docs/cli/README.md, consent section)
promises: "a copied or archived song carries no consent". Today a song grant of the studio command line (scopes `mock`
and `replay`, MG-896 consent store) is tied only to the song's project id and its consent anchor, and both live inside
the song. A folder copy, a restored backup or an unpacked archive keeps both, so the copy shows the consent as recorded
and a send from it is allowed. Lead default: the program keeps the page's promise (correcting the page instead would
need the owner's decision).

## Ways a song is copied (inventory)

| Id | Way | Today | After this change |
|----|-----|-------|-------------------|
| C1 | A plain folder copy (Explorer, `copy`, `robocopy`, Finder, `cp -r`) | copy shows consent | no consent (another database file) |
| C2 | `midigenesis_ws backup` then `restore --into` another folder | copy shows consent | no consent (another file) |
| C3 | The studio window's restore of a backup | copy shows consent | no consent (another file) |
| C4 | `midigenesis_ws export --format archive` then `import --format archive --into`, and the studio's archive import | copy shows consent | no consent (another file) |
| C5 | A backup or archive unpacked into the original's own folder after the original was removed | shows consent | no consent (same path, another file) |
| C6 | The song folder moved or renamed | shows consent | no consent, and the note says the song was moved |
| C7 | `mgproj` export and import (the old single-file format) | to be checked: the export may not carry the anchor | no consent either way |
| C8 | A new branch or a merge inside the same song | same song | consent kept (it is the same song) |

The studio window never uses song grants: its provider grants belong to the person, not to a song, so a copied song
has no song consent of its own to carry there. This feature binds the command line's song grants only.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A copy asks again (Priority: P1)

The person consents for one song, then copies its folder. The copy shows no consent, and a provider call from the copy
is refused until the person consents in the copy. The original keeps its consent.

**Why this priority**: it is the written privacy promise (AC-1).

**Independent Test**: record consent in song A, copy A's folder to B, run `studio consent show` in both and a mock
provider call in B.

**Acceptance Scenarios**:

1. **Given** consent for `mock` in song A, **When** A's folder is copied to B and `studio consent show --project B`
   runs, **Then** `mock` shows recorded false with a note that this song is a copy, restore or unpacked archive.
2. **Given** the same copy, **When** a provider call with the mock scope runs in B, **Then** it is refused with
   `studio.consent.required` (exit 8), the message names the reason, and nothing is sent or reserved.
3. **Given** the same copy, **When** `studio consent show --project A` runs, **Then** `mock` shows recorded true.
4. **Given** the person consents again in B, **When** both songs are checked, **Then** both show recorded true: the
   new consent is added for B and A's consent is left alone.

---

### User Story 2 - Restored and unpacked songs ask again (Priority: P1)

A song restored from a backup or unpacked from an archive, into a new folder or into the original's own folder after
the original was removed, shows no consent (AC-2).

**Independent Test**: C2, C4 and C5 of the inventory on a song with consent.

**Acceptance Scenarios**:

1. **Given** consent in song A and a backup of A, **When** the backup is restored into folder R, **Then** R shows no
   consent and A keeps its consent.
2. **Given** an archive of A, **When** it is imported into folder I, **Then** I shows no consent.
3. **Given** A was removed and its backup restored into A's own folder, **When** consent is checked there, **Then** it
   shows no consent.

---

### User Story 3 - A moved song asks again and says why (Priority: P2)

**Acceptance Scenarios**:

1. **Given** consent in song A, **When** A's folder is renamed to M and consent is checked in M, **Then** it shows no
   consent and the note says the song was moved since the consent was given (AC-3).

---

### User Story 4 - Ordinary work keeps the consent (Priority: P1)

**Acceptance Scenarios**:

1. **Given** consent in song A, **When** the person edits and saves A, the studio autosaves it, a crash is recovered
   and A is reopened, **Then** A still shows its consent (AC-4).
2. **Given** a consent recorded before this change (no place recorded), **When** the original song is used, **Then** the
   consent still covers it and from then on is tied to that song's place (AC-5).

### Edge Cases

- A song with no folder (a song read with `--input` and held in memory): it gets a new anchor on every run, so a
  consent never carries between runs; it records and matches as before.
- A dry run or a read-only open: it checks the place but writes nothing; an old consent without a place still covers
  and is tied to the place at the next run that may write.
- The database file's identity cannot be read (a damaged or vanished file): the song shows no consent (fail closed).
- A copy made before this change, of a song whose consent has no place yet: whichever of the two songs is used first
  by a command that may write keeps the consent (limitation, stated on the page).
- A tool that replaces the database file instead of writing into it (some sync tools): the song asks again.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A song consent recorded for a song that lives in a folder MUST also record the song's place: a one-way
  fingerprint of the folder's full path and a one-way fingerprint of the identity of the song's database file. The
  consent store MUST NOT hold the path itself or any other personal path.
- **FR-002**: A consent with a place MUST cover a song only when both fingerprints match the song's current place.
- **FR-003**: When a consent for the same song exists but does not cover it, the check MUST give a reason: "moved"
  when the database file is the same and the path differs, else "copy" (a copy, a restored backup or an unpacked
  archive).
- **FR-004**: `studio consent show` MUST report recorded false for that scope with a `note` (`moved` or `copy`, with
  the sentence of the Clarifications), and a
  provider call MUST be refused with `studio.consent.required` (exit 8) whose message names the reason; nothing is sent
  or reserved.
- **FR-005**: Recording consent again in a copy MUST add a consent for the copy's place and MUST NOT remove or change
  the original's consent. Recording again at the same place replaces only that place's consent.
- **FR-006**: A consent recorded before this change (no place) MUST still cover the song, and a command that may write
  MUST tie it to the song's current place the first time it covers it. A dry run or a read-only open writes nothing.
- **FR-007**: Saving, autosave, crash recovery, reopening and new branches of the same song MUST keep its consent.
- **FR-008**: A song held only in memory (no folder) MUST record and match as before; a check that is given no place
  matches as before the change.
- **FR-009**: When the song's place cannot be read for a folder song, the check MUST count as no consent.
- **FR-010**: The command line page MUST describe the rule: the consent is tied to the song's folder and file; a copy,
  restore, unpacked archive or moved song asks again; the limitation of FR-006.

### Key Entities

- **Song place**: the path fingerprint and the file fingerprint of one song folder (never stored as text).
- **Song consent**: scope, project id, consent anchor, and now the song place (absent for consents recorded before
  this change and for songs held in memory).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For each of the ways C1, C2, C4, C5 and C6, a song made that way from a song with consent shows no
  consent, 5 of 5, and the original still shows its consent, 5 of 5.
- **SC-002**: A provider call from each copy is refused with zero requests sent.
- **SC-003**: Save, reopen and a crash-recovered reopen of the original keep its consent, 3 of 3.
- **SC-004**: A consent written by the previous build still covers the original song.
- **SC-005**: The consent store file holds no folder path after any of these steps.

## Clarifications

### Session 2026-12-22

- Q: Should a moved song keep its consent? → A: No (AC-3): it asks again and the note says it was moved. Telling a move
  from a copy is only possible for the note; both ask again.
- Q: Which place identifies the song? → A: The folder's full path and the identity of its database file together. The
  path alone would let a backup restored into the original's own folder keep the consent (C5); the file alone would let
  a moved song keep it silently.
- Q: What happens to old consents? → A: They stay valid and are tied to the place where they are next used by a
  command that may write (AC-5), with the limitation for copies made before this change.
- Q: What exactly does the person see as the reason? → A: `studio consent show` gives `note` = `moved` ("this song
  was moved since the consent was given; consent again here") or `copy` ("this song is a copy, a restored backup or an
  unpacked archive of the song you consented for; consent again here"); the refusal message of a provider call carries
  the same sentence. No note when no consent for this song exists at all.
- Q: Which commands "may write" and so tie an old consent to a place? → A: any studio command on a project opened for
  writing without `--dry-run` (the same rule that already decides when an old version 1 consent row is imported).

## Assumptions

- The song database file is written in place by saves, autosave and crash recovery, so its identity stays the same for
  the life of the song folder (checked in the plan against every writer of that file).
- Tests run offline with stand-in providers (the mock scope); no real model, key or network, and never the person's
  real consent store.
- C3 (the window's restore) and C4's studio import use the same restore and import functions as the command line, so
  the command line tests cover them.
