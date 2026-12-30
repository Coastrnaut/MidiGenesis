# Feature Specification: A dry run names the content hash that the real run stores

**Feature Branch**: `feat/g18-audit-faults-3` (ledger id MG-5347, spec folder `specs/5347-mg-5347-dry-run-content-hash`)

**Created**: 2026-12-29

**Status**: Draft

**Input**: MG-5347; row MG-732 of the test audit (`audit-700/open-rows.tsv`). MG-732 FR-006 and SC-004 ask that the hash of a dry run equals the
stored one.

## Background (facts at 50381219bd)

A command that writes a song can be tried with `--dry-run`: it works on a scratch copy, and the answer names the content hash of the version that
the real run would store. A person or a script can so check beforehand what will be stored.

- `studio lyric fit --dry-run` stops before it makes the version. Its result has no hash, and the hash in the frame of the answer is the one of
  the song as it is now. So the answer says nothing about the new version, and the frame can be mistaken for it.
- `studio private add`, `remove` and `settle` do name the right hash, in the frame of the answer. Only the test never compared it; it compared the
  reports.

## Clarifications

### Session 2026-12-29

Autonomous run: each question is answered with a documented default (reversible).

- Q: How does the dry run of lyric fit get the hash? → A: It makes the version in the scratch copy, as the dry runs of the other commands do.
- Q: Does the result of the dry run then also name the new version? → A: No. The version's id, token and number exist only in the scratch copy; the
  result leaves them out as before. It gains the content hash and the score hash.
- Q: A real run would be refused when the version is made. What does the dry run say? → A: The same refusal. Before, it gave a report as if
  the run would succeed.
- Q: Is a hash of private marks a leak? → A: No hash is added for them. It is the hash that the store makes of every version anyway, and it is
  shown already.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The dry run of lyric fit names what would be stored (Priority: P1)

**Why this priority**: the answer names the wrong version's hash today.

**Independent Test**: dry run and real run of the same words on equal songs.

**Acceptance Scenarios**:

1. **Given** a song and words that fit, **When** lyric fit runs with `--dry-run` and then for real, **Then** both answers name the same content hash and
   score hash, it is the hash of the stored version, and the dry run changed nothing in the song.
2. **Given** a part that has these very words already, **When** lyric fit runs with `--dry-run`, **Then** it is refused with the code of the real run.

### User Story 2 - The test compares the hash of the private marks' commands (Priority: P2)

**Why this priority**: the program is right; only the proof is missing.

**Independent Test**: the repeat test of the command line.

**Acceptance Scenarios**:

1. **Given** a song, **When** a private mark is added, removed or settled with `--dry-run` and then for real, at the same fixed time, **Then** the frame of
   both answers names the same content hash, and it is the hash of the stored version.

### Edge Cases

- Without a fixed time, the hashes of two runs that add a private mark differ, because a mark holds the time it was made. MG-732 FR-006 asks for a
  fixed time.
- The words can't be read, or the part is unknown or has no notes: refused as before.
- `--dry-run` without `--base-revision`: allowed as before; the newest version of the branch counts.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The result of `studio lyric fit --dry-run` MUST name the content hash and the score hash that the real run on the same song stores.
- **FR-002**: The frame of that answer MUST name the same content hash.
- **FR-003**: The dry run MUST change nothing in the song's folder, and its result MUST NOT name a version id, token or number.
- **FR-004**: Where the real run is refused when the version is made, the dry run MUST be refused with the same code.
- **FR-005**: The report of lyric fit MUST stay the same, in text and in fields.
- **FR-006**: The repeat test MUST compare the content hash of dry run and real run for lyric fit and for private add, remove and settle, and still
  compare their reports.
- **FR-007**: Nothing of a private mark MUST enter a new hash, a log or a new field of an answer.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 4 of 4 commands (lyric fit; private add, remove, settle) the hash of the dry run equals the stored one, and equals the hash before
  the run in 0 of 4.
- **SC-002**: 0 changes in the song after a dry run.
- **SC-003**: A dry run of words that the part has already gives the code of the real run in 1 of 1 tries.

## Assumptions

- The host gives every dry run a scratch copy (MG-732, the studio's host contract).
- Other writing commands without a dry-run comparison (MG-2693 lists them) aren't part of this feature.
- Nothing is sent or asked.
