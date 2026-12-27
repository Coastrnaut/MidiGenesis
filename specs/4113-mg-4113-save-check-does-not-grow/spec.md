# Feature Specification: A save's check does not grow with the song's history (MG-4113)

**Feature Branch**: `fix/recheck-studio-2` (spec folder `specs/4113-mg-4113-save-check-does-not-grow`)
**Created**: 2026-12-22
**Status**: Draft
**Input**: Lead brief (re-check of MG-564/MG-335, waiting-list row save-check-does-not-grow): every write command of
`midigenesis_ws studio` runs the whole-history integrity report before it writes, so a save gets slower as the song's
history grows. Built together with MG-4049 so the studio and the command line follow one rule.

## Background

Today every `midigenesis_ws studio` command that writes into a song folder first runs the song file's whole-history
integrity report: the database's own integrity and link checks, a fresh fingerprint of every stored object of every
version, and the record checks. The cost of that report grows with every version kept, so the hundredth save of a song
reads far more than the first. Each stored object is already checked against its fingerprint whenever it is read or
reused, so the whole-history report on every save mostly re-reads music the save never touches.

## Clarifications

### Session 2026-12-22

- Q: Where does the person read how many objects a write check read? → A: The write check the studio command line runs reports its count and problems; the command's own output stays unchanged (no new field in the studio envelope), and the test reads the count by running that same check on the same song folder the command writes into, next to the command's result.
- Q: What counts as one object read? → A: Each version record and each stored object (envelope or a part it names) the check reads; database pages are not counted.
- Q: Is damage in the database's own page structure checked before a write? → A: No; a damaged page the write reads stops it with the store's damage error (remembered by the write guard), and a damaged page it does not read is found by the next opening, health or backup.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A save of a long song checks only what it builds on (Priority: P1)

A person (or a script) saves into a song with 200 versions through `midigenesis_ws studio`. Before the write, the
command checks the current version of the song and everything the write uses, and nothing more, so the check after 200
versions reads about as many objects as after the first version.

**Why this priority**: it is the fault itself: a save that gets slower with every save made before it.

**Independent Test**: make a song folder with 1 version and another with 200 versions; run the same studio write on
each; both are stored; the number of objects the write check read on the 200-version song is at most 1.2 times the
number on the 1-version song.

**Acceptance Scenarios**:

1. **Given** a song folder with 1 version, **When** a studio write runs, **Then** it is stored as one new version and the
   write check run on that folder reports how many objects it read.
2. **Given** a song folder with 200 versions, **When** the same studio write runs, **Then** it is stored as one new
   version and the write check read at most 1.2 times the objects it read for the 1-version song.

---

### User Story 2 - Damage in an older version is still named (Priority: P1)

A song whose older version is damaged (one changed byte in its stored music) is still named as damaged by
`midigenesis_ws health`, by the studio when it opens the song (MG-4049), and by a backup, even though a studio
command-line write that does not use that version is no longer refused for it.

**Why this priority**: narrowing the save's check must not make damage disappear; it moves to the places that look at
the whole history.

**Independent Test**: damage one older version; `midigenesis_ws health` reports the problem and refuses writes in its
report; the studio opening names it (MG-4049's test); a backup refuses the damaged copy; a studio command-line write that
builds on the intact newest version is stored.

**Acceptance Scenarios**:

1. **Given** a song with a damaged older version, **When** `midigenesis_ws health` runs, **Then** it lists the problem
   and exits with the validation code.
2. **Given** the same song, **When** a studio command-line write builds on the intact newest version, **Then** the
   write is stored (the damage is found at the next opening, health or backup, not before this write).

---

### User Story 3 - A write never builds on a damaged object (Priority: P1)

A song whose newest version is damaged is refused on a studio command-line write, with the reason, and the song
folder's bytes do not change.

**Why this priority**: the narrowed check keeps the one promise that matters for a write: nothing new rests on damaged
music.

**Independent Test**: damage the newest version's stored music; run a studio write; it is refused with the damage code
and the database bytes are unchanged.

**Acceptance Scenarios**:

1. **Given** a song whose newest version is damaged, **When** a studio write runs, **Then** it is refused with
   `ws.health.corrupt` (or the read error that found the damage), names the damaged object, and the database file stays
   byte-identical.

---

### Edge Cases

- A song with several branches: the write check reads the current version of every branch (its cost grows with the
  number of branches, not with the number of versions).
- A write that uses an older version (restore, branch from a version): that version's objects are checked as the write
  reads them; damage there refuses the write before anything is stored.
- A write that stores an object whose fingerprint already exists in the file: the stored copy is checked before it is
  reused; a damaged stored copy refuses the write.
- The song file cannot be opened at all: refused as today.
- Damage inside the database's own page structure: a damaged page the write reads stops it with the store's damage
  error, remembered by the write guard; one it does not read is found by the next opening, health or backup.
- `--dry-run` and read commands: unchanged (they never write into the song folder).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Before a studio command-line write, the command MUST check the current version of every branch of the
  song (its record, its stored envelope and every object the envelope names) against the stored fingerprints, and MUST
  refuse the write before anything is stored when any of them is damaged.
- **FR-002**: The number of objects the write check reads MUST NOT depend on the number of versions in the song's
  history (1 version against 200 versions on one branch: at most 1.2 times), measured by the count the check reports.
- **FR-003**: Every object a write uses beyond the current versions (an older version, a stored object reused by
  fingerprint) MUST be checked against its fingerprint when the write reads or reuses it, and a damaged one MUST refuse
  the write before anything is stored.
- **FR-004**: The whole-history integrity report MUST still run on the studio opening (MG-4049), on
  `midigenesis_ws health` and on backup, and MUST still name a damaged older version there.
- **FR-005**: A refused write MUST leave the song folder's database bytes unchanged and say which object is damaged.
- **FR-006**: The rule is one rule for the studio and the command line: whole history at opening, health and backup;
  the current versions and what the write uses before each write. The studio window's own writes after its opening use
  verified reads in the same way.
- **FR-007**: The acceptance tests go the person's way through `midigenesis_ws studio` and `midigenesis_ws health` on
  song folders made by the test, with one planted fault: a write check that walks the whole history fails the count test.

### Key Entities

- **Write check**: the check made before a studio command-line write; lists problems found and the number of objects
  it read (each version record and each stored object; database pages are not counted). The studio envelope gets no new
  field.
- **Whole-history report**: the existing integrity report (database checks, every stored object, record checks), run at
  opening, health and backup.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The write check of a 200-version song reads at most 1.2 times the objects of a 1-version song, and both
  writes are stored.
- **SC-002**: A damaged older version is named by `midigenesis_ws health` in 100% of runs on the planted song.
- **SC-003**: A write on a song whose newest version is damaged is refused in 100% of runs and the database bytes are
  identical before and after.

## Assumptions

- "The current version" is the newest version of each branch; the studio command-line commands build on a branch's
  newest version unless they name another version, which they then read through the checked path.
- The studio command-line process opening the song for one command is not an "opening" in the sense of AC-2; the
  whole-history openings are the studio window's opening, `midigenesis_ws health` and backup (lead default: damage in an
  old version the write does not use is found at the next opening, health or backup).
- The other `midigenesis_ws` write commands outside `studio` (command, branch, restore, import) keep their current
  whole-history check; they are not named in this fault and the stricter check still meets the rule.
- Dependency: MG-564 and MG-335 (health guard), MG-4049 (the studio opening's whole-history check).
