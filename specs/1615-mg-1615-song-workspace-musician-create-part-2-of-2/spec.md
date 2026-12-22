# Feature Specification: A long Unicode title gives a valid song folder

**Feature Branch**: `feat/spec-ahead-4` | **Created**: 2026-12-22 | **Status**: Draft
**Input**: MG-1615 (CAP-0224 AC-1): a long Unicode song title gives a valid folder name on every platform while the display title is kept
unchanged. Test `backlog.cap_0224.ac01_unicode_title_valid_folder` [fail: folder creation fails, or the display title is truncated to the
folder name].
**Source**: ledger MG-1615 (CAP-0224). Nearest: MG-448 (quick-start folder rule).

## Clarifications

### Session 2026-12-22

Answered with documented, reversible defaults (no owner question needed).

- Q: Is Unicode normalisation (macOS may store names decomposed) part of "valid"? → A: No change: the name is kept as given; the test
  finds the folder by listing its parent and comparing after the platform's own lookup (exists by the same name), which macOS resolves for
  both forms
- Q: Which byte limit is used? → A: 128 bytes, the quick start's title limit, well under the 255-byte name limit of Linux and macOS and
  the 255-unit limit of Windows, leaving room for " song" and " 99"
- Q: Which screens get the rule? → A: Every caller of the shared folder rule (the quick start and the AI new-song window); no screen code
  changes

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Any title makes a song folder (Priority: P1)

A musician names a new song with a long title in any script (Greek, Japanese, Arabic, emoji, accented letters). The song folder proposed
from the title can be created on Windows, Linux and macOS, and the song keeps the full title for display. Today the folder name is cut to
80 characters, but a character can take up to 4 bytes, so a long title in a 4-byte script gives a folder name over the 255-byte limit of
Linux and macOS file systems, and creating it fails there.

**Why this priority**: a song that cannot be saved because of its title loses the person's work at the first step.

**Independent Test**: for a set of long Unicode titles, the proposed folder is created in a temporary folder and found again, and the song
made with the title shows the full title.

**Acceptance Scenarios**:

1. **Given** a 256-byte title of 4-byte characters, **When** a folder is proposed, **Then** the name is at most 128 bytes, ends at a whole
   character, contains no character the platforms forbid, and the folder can be created and found.
2. **Given** a 128-byte title or shorter, **When** a folder is proposed, **Then** the name is the same as today.
3. **Given** a song created with the long title, **When** its title is read back, **Then** it is the full title, not the folder name.

### Edge Cases

- A title of only forbidden characters or spaces: the folder is "Untitled song", as today.
- A title that becomes a reserved device name after cutting: " song" is added, as today, and the whole result is still at most 128
  bytes and 80 characters.
- Combining marks (a letter plus accent): the cut never splits a character's bytes; a mark may end up alone at the end, which is a valid
  name.
- A numbered folder when the first is taken (" 2" .. " 99", added by the AI new-song window): at most 131 bytes, under the 255 limit
  of every platform.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A proposed song folder name MUST be at most 80 characters and at most 128 bytes, cut at a whole character.
- **FR-002**: A proposed name MUST be valid text, contain no forbidden character, not end with a space or period, and not be a reserved
  device name.
- **FR-003**: For every title of 128 bytes or less the proposed name MUST be unchanged from today, except a reserved device name whose
  name with " song" would pass 128 bytes (for example "CON." followed by 31 emoji), which is cut to fit.
- **FR-004**: The song's display title MUST be the full title the person gave, never the folder name.
- **FR-005**: Stored songs and existing folders are untouched; the rule applies only when a new folder is proposed.

### Key Entities

- **Proposed folder name**: derived from the title; separate from the display title.

## Success Criteria *(mandatory)*

- **SC-001**: Each of 6 long Unicode titles of about 256 bytes (Greek, Japanese, Arabic, Devanagari, emoji, Latin letters with
  combining accents) gives a folder that is created and found on the
  test platform; 0 failures.
- **SC-002**: 6 of 6 songs keep their full title.
- **SC-003**: The planted faults (byte limit removed; title replaced by the folder name) make the test fail.

## Assumptions

- 128 bytes equals the quick start's title limit, so every title the quick start accepts keeps today's folder name on every platform
  (Windows outputs unchanged); only longer titles (up to the song title limit of 256 bytes, reached through the AI new-song window) change.
- The test runs on each CI platform (Windows, Linux, macOS) and creates the folders in a temporary folder.
- Offline; no provider calls or spend; no metric registry rows.
