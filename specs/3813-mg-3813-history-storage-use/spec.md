# Feature Specification: What uses storage in a large history (MG-3813)

**Feature Branch**: `feat/g-workspace-4` (group branch; spec folder `specs/3813-mg-3813-history-storage-use`)

**Created**: 2026-12-21

**Status**: Draft

**Input**: Ledger MG-3813 (split from MG-2255, source CAP-0614). AC-1: storage consumers shown; no implied undoable
cleanup. Test `backlog.cap_0614.ac02_show_storage_use_large_history` [fail: planted storage screen where the step is
skipped].

## Background

Tools > Storage and cleanup (MG-389) shows one total, internal content names ("envelope", "constraints") and the growth of
only the newest version. A musician with a long history cannot see what takes the space. Before a removal, only the last
question says that it cannot be undone; the rest of the window does not, while the studio has an Undo command.

## Clarifications

### Session 2026-12-21

Autonomous run; reversible lead defaults.

- Q: Which window shows it? → A: The existing Storage and cleanup window; no new window.
- Q: What does "large history" mean for the test? → A: 1,005 edits on a real song folder, as in MG-2255 AC-1.
- Q: Are the shares taken of the stored content or of the file on disk? → A: Of the stored content (sums to 100%); the
  file size on disk is a separate line, because a database file also holds indexes and free space.
- Q: Does the word "cleanup" stay in the window's name? → A: Yes (other pages and the settings map name it); the
  statement that removal is permanent stands next to the list of candidates.
- Q: How is a removal's wording checked? → A: By the words "permanent" or "cannot be undone" in the statement, the
  preview result and the question, and by the absence of any undo control in the window.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See what takes the space (Priority: P1)

A musician whose song has more than a thousand versions opens Storage and cleanup and sees, largest first, what the
history stores in words they know, which versions added the most, and how large the song file and its backups are.

**Why this priority**: It is the first half of the acceptance; without it a storage warning gives no reason.

**Independent Test**: `backlog.cap_0614.ac02_show_storage_use_large_history` on a real workspace of 1,005 edits.

**Acceptance Scenarios**:

1. **Given** a song with 1,005 edits, **When** Storage and cleanup opens, **Then** a list shows every kind of stored
   content with its size, share and number of items, largest first, and the sizes add up to the stored total.
2. **Given** the same song, **When** the list is read, **Then** the five versions that added the most are named with their
   version number and size, largest first.
3. **Given** a song with one backup, **When** the window opens, **Then** the size of the song file and of the backups with
   their number are shown.

### User Story 2 - Know that removal is permanent before choosing it (Priority: P1)

A musician who wants to remove assistant candidates reads, before previewing or removing, that a removal is permanent and
that Undo and Restore version cannot bring the candidate back.

**Why this priority**: It is the second half of the acceptance; an implied undo loses music.

**Independent Test**: Same test, second part.

**Acceptance Scenarios**:

1. **Given** the window is open and nothing is chosen, **When** it is read, **Then** it says that removal is permanent and
   names Undo and Restore version as not able to bring a removed candidate back.
2. **Given** a preview, **When** its result is shown, **Then** it repeats that the removal cannot be undone.
3. **Given** a candidate was removed, **When** the musician uses Undo, **Then** the candidate stays removed and the
   window's text never offered to undo it.

### Edge Cases

- A new song (one empty version): the list shows its small contents; fewer than five versions are listed as they are.
- Two kinds or versions of the same size: a fixed order (kind name; newer version first), so the list never jumps.
- Content of a kind the program does not know is listed as "Other content", so the sum still equals the total.
- A backup folder that cannot be read: its line says so; the rest of the window still works.
- A song opened read-only: everything is shown; nothing can be removed (as today).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The storage window MUST list every kind of stored content in musician words with its size, its share of the
  stored total in percent (one decimal) and its number of items, largest first; the sizes MUST add up to the stored total.
- **FR-002**: It MUST name the versions that added the most (at most five, only versions that added something), largest
  first, by version number.
- **FR-003**: It MUST show the size on disk of the song file (with its companion files) and of the song's backups, with
  the number of backups, and say when the backups cannot be read.
- **FR-004**: The window MUST state, before any choice or preview, that removing a candidate is permanent and that neither
  Undo nor Restore version brings it back; the preview result and the confirmation question MUST say so too.
- **FR-005**: No text of the window, and no control in it, may offer or suggest undoing a removal.
- **FR-006**: Showing storage use MUST write nothing and remove nothing.
- **FR-007**: The list and the statement MUST be reachable by keyboard, have accessible names, and use text, not colour.

### Key Entities

- **Storage consumer**: a kind of stored content, its musician name, size, number of items.
- **Large version**: version number and the size of what it added.
- **Files on disk**: size of the song file, size and number of the backups.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the 1,005-edit song the listed sizes add up to 100% of the stored total (difference 0 bytes).
- **SC-002**: 100% of the texts shown before a removal (statement, preview result, question) say that it is permanent.
- **SC-003**: The window opens on the 1,005-edit song in under 5 seconds on the record machine.
- **SC-004**: The stored content and the number of versions are the same before and after showing the window.

## Assumptions

- The figures are those of MG-389's storage report; budgets, eligibility and the removal itself do not change.
- Backups are the ones in the song's configured backup place; copies the musician made elsewhere are not searched for.
- Moved to other ids: import progress (MG-3814), action names (MG-3815), recovery (MG-3816).
