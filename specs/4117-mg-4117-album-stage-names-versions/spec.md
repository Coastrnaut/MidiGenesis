# Feature Specification: The album stage record names each song's version and the bible it was made under (MG-4117)

**Feature Branch**: `fix/album-job-faults` (spec directory `4117-mg-4117-album-stage-names-versions`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-4117 (predecessor MG-1161; re-check C:/GIT/MidiGenesis-tmp/rechecks/MG-1161.md, findings G1-G3). Ledger scope:
"album stage says every song was made under today's album bible (album_stage.cpp:203-205); the record does not name the
measured song versions, --album OLDER silently shows today's songs (album_store.cpp:252, 290), and nobody but the tests
can check a record (album_stage.cpp:313)". Acceptance (ledger):

- AC-1: after a bible change an old song's receipt names the old bible or unknown [planted: today's bible in every receipt].
- AC-2: each receipt names the song version, and `--album OLDER` says that the songs are today's.
- AC-3: `studio album stage --check FILE` accepts a good file and refuses a cut and a changed one, each with its reason.
- AC-4: records of versions 1 and 2 stay readable.

All three faults are still present: every receipt names today's bible, no receipt names a song version, and no command
checks a file.

## Clarifications

### Session 2026-12-22 (autonomous, reversible defaults)

- Q: Which exit code does `--check` give for a refused file? → A: 5 (validation), with the reader's code
  `album_stage.<reason>` (truncated, digest_mismatch, unknown_version, ...) and its message; a file that cannot be read
  is exit 3 (io). A readable file answers outcome "readable" with its schema and exit 0.
- Q: Where do the version 1 and 2 records of AC-4 come from? → A: The test writes them with the version 1 and 2 writers,
  which this change leaves as they are (the program keeps writing version 3 only). No record is rewritten. A hand-made
  file was dropped: its sha256 must equal the program's canonical text, which only the program can produce.
- Q: May a version 3 receipt name a bible other than the record's? → A: Yes: an earlier bible's sha256 or "unknown" is
  accepted for version 3 and reported as such; for versions 1 and 2 the old rule (every receipt names the record's bible,
  else other_bible) stays.
- Q: What does `--album OLDER` write? → A: The same newest song versions as today, plus `album_head` (the head token) and
  `songs_read` = "newest version of each song"; the answer's note says "the songs are today's newest versions, not those
  of album revision OLDER" whenever OLDER is not the head.

### Session 2026-12-23

Answers are the independent reader's repair sentences (reader ae11, 2026-12-23).

- Q: Where are the source names of the fault re-read kept? → A: In plan.md; the spec says: all three faults are still present: every receipt names today's bible, no receipt names a song version, and no command checks a file.
- Q: Are the old version 1 and 2 records kept as files? → A: No: given records of versions 1 and 2, written by the test with the unchanged version 1 and 2 writers, when they are checked, then both are accepted with their version (US4).

### Session 2026-12-25

Checklist repair (requirements review of 2026-12-25, gate 6), wording only; a reversible lead decision, no one asked.

- Q: What do User Stories 2 to 4 say to a person, why their priority, and how is each tested on its own? → A: Each gets a
  narrative, "Why this priority" and an Independent Test drawn from its own scenarios (User Story 1 gets its missing "Why
  this priority" too). No requirement or scenario changes.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The receipt names the bible the song was made under (Priority: P1)

A musician adds a song, then changes the album bible, then writes the album stage record. The song's receipt names the
bible that was in force when its version was stored (or says unknown), not today's.

**Why this priority**: today every receipt names today's bible, so the record says something false about every song made
before a bible change.

**Independent Test**: add-track, change the bible (`studio album create --file` of a new revision or the bible command),
`studio album stage`.

**Acceptance Scenarios**:

1. **Given** song one added under bible B1 and the bible then changed to B2, **When** the record is written, **Then** one's
   receipt names B1, and a song two added after the change names B2.
2. **Given** a song whose measured version is newer than the version stored when it was added, **Then** its receipt says
   the bible is unknown.
3. **Given** the record of scenario 1, **When** it is read back, **Then** it is accepted and B1 is reported as an earlier
   bible, not refused.
4. **Given** a planted record with today's bible in every receipt, **Then** the test's check rejects it.

### User Story 2 - The receipt names the song version (Priority: P1)

A musician writes the album stage record and later wants to know which version of each song it measured. Each receipt
names that song version, and a record written for an older album revision says plainly that it measured today's songs.

**Why this priority**: without the version a record cannot be matched to the songs it judged, and an older revision
silently shows today's songs.

**Independent Test**: write the record, edit one song, write it again: the two records name different versions for that
song only; write it with `--album OLDER` and read the note that the songs are today's newest versions.

**Acceptance Scenarios**:

1. **Given** an album with songs, **Then** every receipt with a realised song names the song version it measured.
2. **Given** one song edited after a first record, **When** the record is written again, **Then** the two records name
   different versions for that song and the same for the others.
3. **Given** `--album OLDER` (not the head), **Then** the record and the answer say that the songs are today's newest
   versions, and name the head album revision beside the older one.
4. **Given** a planted record without song versions, **Then** the check rejects it.

### User Story 3 - A person can check a record (Priority: P2)

A person who was sent an album stage record file checks it with one command and learns whether it is whole and unchanged,
and if not, why.

**Why this priority**: today only the tests can check a record; it matters once the record itself says the right things
(P1).

**Independent Test**: write a record to a file, check it (readable), cut one character (refused, `truncated`), change one
value (refused, `digest_mismatch`).

**Acceptance Scenarios**:

1. **Given** a file written by `studio album stage --out FILE`, **When** `studio album stage --check FILE` runs, **Then**
   it answers readable with the record's version and exit 0.
2. **Given** that file cut by one character, **Then** it is refused with reason `truncated` and a non-zero exit.
3. **Given** that file with one value changed, **Then** it is refused with reason `digest_mismatch`.
4. **Given** `--check` with a project, `--album` or `--out`, **Then** the usage is refused (check reads one file only).

### User Story 4 - Old records stay readable (Priority: P2)

A person who kept records written before this change checks them and they are still accepted, each with its own version.

**Why this priority**: it protects records already kept; nothing new is shown, so it follows the P1 stories.

**Independent Test**: records of versions 1 and 2, written by the test with the unchanged version 1 and 2 writers, are
checked and accepted with their version.

**Acceptance Scenarios**:

1. **Given** records of versions 1 and 2, written by the test with the unchanged version 1 and 2 writers, **When** they
   are checked, **Then** both are accepted with their version.

### Edge Cases

- A song that has no version yet: receipt `realised` stays "missing", it has no song version and keeps the record's
  bible (as in version 2; nothing was made yet).
- A song added before MG-4154 (no stored song version): bible unknown.
- The bible changed twice: the receipt names the bible of the album revision that stored the song's version.
- A version 3 record whose receipt names a bible that is neither the record's bible nor "unknown" is accepted (an
  earlier bible); a second full bible inside a receipt is still refused.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** (AC-1): For each song with a realised version, the receipt MUST name the bible of the album revision that
  stored that version, or "unknown" when that revision cannot be found.
- **FR-002** (AC-2): Each receipt with a realised song MUST name the song version it measured.
- **FR-003** (AC-2): A record of an album revision that is not the head MUST name the head revision and say that the
  songs are the newest versions; the command's answer MUST say it in words.
- **FR-004** (AC-3): `studio album stage --check FILE` MUST read one file, answer readable with its version (exit 0) or
  refuse with the reader's reason code `album_stage.<reason>` and message (exit 5; an unreadable file exit 3), and open
  no project.
- **FR-005** (AC-4): Records of versions 1 and 2 MUST stay readable with their meaning unchanged (including the
  other_bible rule for them).
- **FR-006**: A record written after this change is version 3 (mg.album.stage/3); the help lists its fields and says
  what the song version and the bible of a receipt mean.
- **FR-007**: Each acceptance test MUST reject its planted fault (AC-1 today's bible in every receipt; AC-2 a receipt
  without song version and a record of an older revision without the head named; AC-3 a --check that accepts a cut
  file; AC-4 a version 1 record re-labelled as version 2, which must be refused).
- **FR-008**: Tests run offline on synthetic songs; no provider.

### Key Entities

- **Receipt (version 3)**: as version 2 plus `song_version` (the measured version, only when realised) and
  `bible_sha256` that may be an earlier bible or "unknown".
- **Record (version 3)**: as version 2 plus `album_head` (the head album revision when written) and `songs_read`
  (the words "newest version of each song").

## Success Criteria *(mandatory)*

- **SC-001**: After one bible change, 2 of 2 receipts name the right bible (old for the old song, new for the new one).
- **SC-002**: 100% of realised receipts name their song version; an edit changes exactly one.
- **SC-003**: `--check` gives 3 of 3 expected answers (good, cut, changed) with their reasons.
- **SC-004**: 2 of 2 old-version records are accepted.
- **SC-005**: 5 of 5 planted faults are rejected.

## Assumptions

- "The bible a song was made under" = the bible of the album revision written with the song's version. With MG-4154 the
  album stores the version read at add-track, so the revision that first holds that version is exact; other versions
  (edited later on the branch) are "unknown". No time-stamp guessing.
- `--album OLDER` keeps reading the newest song versions (as today) and says so; reading the versions of that date is
  not in scope.
- Depends on MG-4154 (same branch): the stored song version per track.
- The MGL schema and grammar are not changed; the record is the album's own JSON format.
- Song kinds covered: every track of the album that has a song branch, whatever added it (`studio album add-track` with
  `--mgl` or `--song`, the workspace CLI, the studio window's album panel); tracks without a song are planned only.
