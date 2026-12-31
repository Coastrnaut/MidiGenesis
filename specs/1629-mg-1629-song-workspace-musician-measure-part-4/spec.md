# Feature Specification: Archive size estimate before export

**Feature Branch**: `feat/spec-ahead-4`
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-1629 (CAP-0227 AC-4): before export the studio estimates the archive size and names the assets that
dominate it. Test backlog.cap_0227.ac04_archive_size_estimate [fail: no estimate, or an estimate with no breakdown].

**On main today (not met)**: the studio measures what the song's history uses (MG-3813 storage use: one line per kind
of content, largest first, and the versions that added most), and a whole-song archive export reports its size only
after it is written. A dry run of the archive export names the file but gives no size. Nothing says, before the
archive is made, how large it will be or what makes it large.

**Smallest testable reading** (the ledger names no source text): "assets" means the parts of the archive a musician
can recognise: each kind of stored song content (notes and tracks, version records, check results, ...), the
listening copies of each branch's newest version, and each file the person attached to the archive. "Dominate" means
the parts that take at least a fifth of the estimate (at most three), or the largest part when none does.

## Clarifications

### Session 2026-12-22

Answered with documented, reversible defaults (no owner question needed).

- Q: Where is the estimate asked for? → A: In the studio's archive export: a dry run gives the estimate, and a real
  export also reports the estimate it made before writing beside the real size; the studio window shows it in the
  title of the save dialog, so no extra click is needed
- Q: How are the archive's own records counted? → A: As one part, "Archive records", a fixed allowance plus a small
  share of the content, so the breakdown still sums exactly to the estimate
- Q: Is the estimate kept anywhere? → A: No: it is worked out each time from the song and the export choices; nothing
  is stored

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Know the archive size before making it (Priority: P1)

A musician is about to export a song as a portable archive to send it. Before anything is written, the studio says
"about 3.1 MB" and that most of it is the attached file "cover-art.png" (2.0 MB) and the notes and tracks (0.7 MB).

**Independent Test**: a song with a 2 MiB attached file and a few versions; the estimate (asked without writing) is
within a quarter of the size of the archive written right after, its parts add up to it, and the attached file is named
first among the parts that dominate it.

**Acceptance Scenarios**:
1. **Given** a song with an attached file larger than everything else, **When** the musician asks for the export
   estimate, **Then** the estimate is given with a list of parts, largest first, and the attached file is named as
   dominating it.
2. **Given** a song with no attached file and many versions, **When** the estimate is asked, **Then** the stored song
   content parts are named, and no attached file appears.
3. **Given** the estimate is asked, **When** it is made, **Then** nothing is written to the export folder and the song
   is unchanged.
4. **Given** the archive is then exported, **When** it is written, **Then** its real size is within a quarter of the
   estimate (stored form).

### Edge Cases

- Stored AI transcripts and the texts of refused AI drafts, which the archive leaves out, are not counted. Every other stored draft,
  also one that is in no version, is in the archive and is counted.
- A refused AI draft that can't be read: the archive leaves it out, so the estimate does without it and the export runs as before.
- The estimate can't be made for another reason: the answer says that the size could not be worked out, and why; the export decides by its
  own checks.
- The compact form (MG-3851): the estimate is the stored size and says the compact archive may be smaller.
- No part reaches a fifth: the largest part alone is named as dominating.
- Listening copies turned off: they are not counted.
- An attached file that is missing or has no licence: the estimate gives the same reason, word for word, as the export, which refuses.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Before an archive export, the studio MUST be able to give an estimate of the archive's size without
  writing anything and without changing the song.
- **FR-002**: The estimate MUST come with a breakdown: one entry per part (kind of stored content, listening copies,
  each attached file, and the archive's own records), largest first, whose sizes add up to the estimate.
- **FR-003**: The estimate MUST name the parts that dominate it: those with at least a fifth of the estimate, at most
  three, largest first; or the largest part when none reaches a fifth.
- **FR-004**: The estimate MUST count only what the archive will hold under the same choices (transcripts and refused
  AI drafts left out, listening copies on or off, attached files).
- **FR-006**: File > Export Portable Archive in the studio window MUST show the estimate's sentence before the person
  chooses a file. When there is none, the save dialog comes all the same and the status line gives the reason.
- **FR-005**: The export itself MUST be unchanged: same archive bytes, same written export manifest, same refusals.

### Key Entities

- **Archive estimate**: total bytes, the parts (name for people, bytes), the dominant parts.

## Success Criteria *(mandatory)*

- **SC-001**: On the test songs, the estimate is within 25% of the size of the archive written right after.
- **SC-002**: The breakdown sums exactly to the estimate, and the attached 2 MiB file is named first as dominating.
- **SC-003**: Asking for the estimate writes 0 files and adds 0 versions.

## Assumptions

- Song kinds: workspace songs (only they can be exported as an archive); a classic `.mgproj` song has no archive.
- Offline; no provider calls or spend; no metric registry rows; no prompt or transcript content read.
- `midigenesis_ws export DIR --out FILE.mgarchive` has no estimate; `studio export --format archive` has it.
- Attached files: the studio's own archive export attaches none today, so there the stored content and listening
  copies make up the estimate (Scenario 2); attached files count wherever an export attaches them (Scenario 1).
