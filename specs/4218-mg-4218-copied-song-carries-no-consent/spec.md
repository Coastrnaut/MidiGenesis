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
| C7 | `mgproj` export and import (the old single-file format) | no consent: this format does not carry the anchor (research R2) | no consent; nothing changes |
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
- The database file cannot be looked up or identified (the file system gives an error, or tells no type or identity): the
  song shows no consent (fail closed, FR-013). Only a file that is not there at all means "a song without a folder"; a
  command refuses such a folder before it asks for a consent, because it opens the song first.
- A song whose consent has no place yet (recorded before this change), copied at any time before that consent is tied:
  until it is tied, every copy carries it too, and whichever song uses it first (`consent show`, `provider show` or a
  mock or replay send, without `--dry-run`, on a song opened for writing) keeps it; the other asks again (limitation,
  stated on the page; accepted by the lead on 2026-12-22 because these scopes send nothing to anyone).
- Linux file systems that give no creation time: the place is matched on the folder and the device and inode number
  only, which a new file may get again; `consent show` flags it (`place_file` `unknown`) and nothing is refused.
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
  the original's consent, nor an old consent without a place (which may be the original's). Recording again at the
  same place replaces only that place's consent.
- **FR-006**: A consent recorded before this change (no place) MUST still cover the song, and the first of `studio
  consent show`, `studio provider show` or a mock or replay send (`provider send`, `song create`, `album bible`) that
  uses it without `--dry-run` on a song opened for writing MUST tie it to the song's current place. Until then a copy
  carries it too. A dry run or a read-only open writes nothing. The program does not ask again for these old consents
  (lead ruling 2026-12-22: asking would stop resumed mock or replay song runs, and these scopes send nothing).
- **FR-007**: Saving, autosave, crash recovery, reopening and new branches of the same song MUST keep its consent.
- **FR-008**: A song held only in memory (no folder) MUST record and match as before the change. A check of a song that lives
  in a folder MUST be given that folder: with no folder, or with a folder that holds no song database, the check of the
  studio window is refused with `ws.consent.place_required` and gives no consent. The check for a song held in memory is a
  separate one.
- **FR-009**: When the song's place cannot be read for a folder song, the check MUST count as no consent.
- **FR-010**: The command line page MUST describe the rule: the consent is tied to the song's folder and file; a copy,
  restore, unpacked archive or moved song asks again; exactly which commands tie an old consent and that until then a
  copy carries it too (FR-006); the rule of FR-011; the flag of FR-012.
- **FR-011**: Rule: a consent without a place MAY cover a song only for a scope that sends nothing to anyone (mock,
  replay). If a scope that reaches a real provider is ever added to song consents, a consent without a place MUST NOT
  cover it; the person is asked again.
- **FR-012**: The file fingerprint MUST include the file's creation time where the file system gives one (Windows: the
  volume serial and the file id; Linux: the creation time Linux gives; macOS: the birth time). Where none is given, the place
  is matched on the path and the device and inode number, `consent show` MUST report `place_file` `unknown`, and
  nothing is refused for it.
- **FR-013**: A song folder whose database file cannot be looked up (any file system error other than "not there") or cannot
  be identified MUST refuse `consent show`, provider sends and
  `consent record` with `studio.consent.place`, sending and recording nothing.

### Key Entities

- **Song place**: the path fingerprint and the file fingerprint of one song folder (never stored as text).
- **Song consent**: scope, project id, consent anchor, and now the song place (absent for consents recorded before
  this change and for songs held in memory).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For each of the ways C1, C2, C4, C5 and C6, a song made that way from a song with consent shows no
  consent, 5 of 5, and where the original is still there (C1, C2 and C4) it keeps its consent, 3 of 3. C5 and C6 leave no
  original.
- **SC-002**: A provider call from each copy is refused with zero requests sent.
- **SC-003**: Save, reopen and a crash-recovered reopen of the original keep its consent, 3 of 3. Tested: a write
  through the store and a reopen; and the song's writer (`midigenesis_ws_mcp --grant-propose`, started by the test
  alone) ended by the test while it composes a draft, then the song reopened by the next command. Not tested: a kill
  timed to a single page write inside the database, which cannot be staged reliably; the file identity does not change
  on any write, so the result does not depend on that timing.
- **SC-006**: Consenting again in a copy of a song with an old consent leaves that consent (planted: the first build's
  erase); the documented limit holds (a copy used first keeps it, the original asks again).
- **SC-007**: A database file that cannot be looked up (2 of 2 kinds of error) or identified refuses show, send and record
  with `studio.consent.place`, and a missing one does not; a file system
  with no creation time is flagged and not refused; the rule of FR-011 rejects every scope but mock and replay. The
  Linux and macOS creation-time code is compiled and run only by the Linux and macOS CI; on Windows the flag is reached
  through the test hook.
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
  command that may write (AC-5), with the limitation for copies made before that consent is tied (FR-006).
- Q: What exactly does the person see as the reason? → A: `studio consent show` gives `note` = `moved` ("this song
  was moved since the consent was given; consent again here") or `copy` ("this song is a copy, a restored backup or an
  unpacked archive of the song you consented for; consent again here"); the refusal message of a provider call carries
  the same sentence. No note when no consent for this song exists at all.
- Q: Which commands "may write" and so tie an old consent to a place? → A: any studio command on a project opened for
  writing without `--dry-run` (the same rule that already decides when an old version 1 consent row is imported).

### Session 2026-12-22 (lead rulings after the second reading)

- Q: Should the program ask again for an old consent when it cannot tell the original from a copy? → A: No. Item read
  first: asking would stop a song resumed with `studio song create --resume` on mock or replay. These scopes send
  nothing, so today's AC-5 stays; the erase in a copy is narrowed (FR-005), the page states exactly when an old consent
  is tied (FR-006, FR-010), and a real scope may never use a consent without a place (FR-011).
- Q: What if Linux gives no creation time? → A: Match on path and inode, flagged `file unknown` in `consent show`; not
  refused (FR-012).

## Assumptions

- The song database file is written in place by saves, autosave and crash recovery, so its identity stays the same for
  the life of the song folder (checked in the plan against every writer of that file).
- Tests run offline with stand-in providers (the mock scope); no real model, key or network, and never the person's
  real consent store.
- C3 (the window's restore) and C4's studio import use the same restore and import functions as the command line, so
  the command line tests cover them.
