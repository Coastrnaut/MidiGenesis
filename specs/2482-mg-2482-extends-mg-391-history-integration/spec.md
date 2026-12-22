# Feature Specification: History keeps a rejected alternate available, and shows the same history after a refresh (extends MG-391)

**Feature Branch**: `feat/r7-g028-song` (no own branch; spec folder `specs/2482-mg-2482-extends-mg-391-history-integration`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-2482, a rule-8 addition to the passed MG-391 (History integration), source R8-209, group R7-G028.
AC-1: "History no-loss test proves saved content, not availability of rejected musical alternate" (residual after
MG-391). AC-2: "History integration checks protect revision integrity, not presentation after refresh" (residual after
MG-391). Tests `backlog.r8_209.ac01` and `backlog.r8_209.ac02`, each failing when the MG-391 behaviour it guards is
reverted.

## Clarifications

### Session 2026-12-22

- Q: What does a "refresh" of the history mean for these tests? → A: Both kinds the person can meet: closing and reopening
  the song, which rebuilds every view from storage, and a view kept open across a change and brought up to date; the
  brought-up-to-date view must equal one rebuilt from scratch.
- Q: Where does the "rejected" mark of an alternate come from? → A: From the person's current rejection record of that
  alternate (reject and retain, MG-509): rejected after a rejection, not rejected after a reinstatement. It is not a
  decision on a proposal, so it never pins the alternate against an explicit cleanup.
- Q: How exactly is "identical" history compared? → A: The history description is compared in its full written form,
  byte for byte; a comparison of two versions by every listed change; a search by the ordered list of versions it
  returns. After an import, the comparison covers the alternate's fingerprint, mark and comparison, because an import adds
  its own record of the import.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A rejected alternate stays available (Priority: P1)

The person compares a musical alternate made by the assistant with the current song and rejects it. Later, after closing
and reopening the song, and after moving the song to another computer as a portable archive, they want to look at that
alternate again, compare it with the current version, and perhaps take it back. The music of the alternate must still be
there, unchanged, marked as rejected, until the person explicitly cleans it up.

**Why this priority**: MG-391 proves that saved versions are never lost, but a rejected alternate is exactly the material
a careless history could drop. Losing it silently breaks the "reject and retain" promise.

**Independent Test**: Create a song, an alternate from the assistant, reject it, reopen, export and import; check the
alternate's music, its rejected mark, its comparison with the current version and its reinstatement at every step.

**Acceptance Scenarios**:

1. **Given** a song with an alternate the person rejected, **When** the song is reopened, **Then** the alternate's music
   loads with its original content fingerprint, it is listed as rejected with the person's reason, and comparing it with
   the current version gives the same changes as before the rejection.
2. **Given** the same song exported as a portable archive and imported elsewhere, **When** the imported song is opened,
   **Then** the alternate is present with the same fingerprint and the same rejected mark, and it can be reinstated there.
3. **Given** the rejected alternate, **When** further edits are saved on the main line, an undo and a redo are made and
   the song is reopened again, **Then** the alternate is still present and unchanged.
4. **Given** the rejected alternate, **When** a cleanup is previewed and then confirmed with the preview's code, **Then**
   it is removed only then, the cleanup is recorded, and every other version is unchanged; an unconfirmed or wrongly
   confirmed cleanup removes nothing.

---

### User Story 2 - The history looks the same after a refresh (Priority: P2)

The person reads the song's history (branches, versions in order with their labels and names, which alternates are
rejected), compares two versions and searches the history. After closing and reopening the song, the history they see
must be the same; and after a new change the history must show it at once, never an old picture.

**Why this priority**: MG-391 checks that revisions keep their integrity, but not that what the person is shown is
rebuilt faithfully. A refreshed view that drops a name, a mark or a search hit misleads the person even when the data is
intact.

**Independent Test**: Build a song with branches, names, a rejection, a merge and a restore; record the history
description, a comparison and several searches; reopen; compare; then save one edit and check the new version appears in
every view.

**Acceptance Scenarios**:

1. **Given** a song with branches, named versions, a rejected alternate, a merge and a restore, **When** the song is
   closed and reopened, **Then** the history description (branches with heads and kinds, versions in order with labels
   and names, rejected marks), the comparison of two chosen versions and the results of each history search are identical
   to those recorded before.
2. **Given** the reopened song, **When** a new edit is saved, **Then** the history description, the search for the new
   version's change and the comparison with the previous head show the new version at once, and nothing from before the
   edit is shown as current.
3. **Given** a refused change (a stale approval or an edit of a locked note) after the reopen, **When** the history is
   read again, **Then** it is identical to before the refused change.

### Edge Cases

- An alternate rejected, reinstated and rejected again: the latest mark wins and both earlier records stay in its history.
- A comparison between the rejected alternate and a version made after the rejection.
- A search that matches only the rejected alternate.
- An import into an empty folder of a song whose only non-main branch is the rejected alternate.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A rejected alternate's music MUST remain loadable with its original content fingerprint after the
  rejection, after every reopen and after an export and import, until an explicitly previewed and confirmed cleanup.
- **FR-002**: A rejected alternate MUST be listed as rejected (with the person's reason) after every reopen and after an
  import, and MUST be reinstatable there; the mark follows the person's latest rejection or reinstatement record.
- **FR-003**: Comparing a rejected alternate with the current version MUST give the same result before and after a
  reopen and an import.
- **FR-004**: Only a cleanup confirmed with its preview's code MAY remove a rejected alternate; any other path MUST
  remove nothing.
- **FR-005**: After a reopen, the history description (compared byte for byte in its written form), chosen comparisons
  (every listed change) and history search results (the ordered versions returned) MUST be identical to those before it.
- **FR-006**: After a new saved change following a reopen, every history view MUST show the new version at once, and a
  view brought up to date across the change MUST equal one rebuilt from scratch.
- **FR-007**: A refused change after a reopen (stale approval, locked note) MUST leave every history view unchanged.
- **FR-008**: Each acceptance test MUST fail when the MG-391 behaviour it guards is reverted (planted controls recorded).

### Key Entities

- **Rejected alternate**: an assistant alternate version with a current rejection record (reason, actor, time); its music
  and fingerprint.
- **History presentation**: the history description, a chosen comparison and the results of history searches, as the
  person is shown them.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of checked steps (rejection, 2 reopens, export and import, later edits, undo and redo), the
  rejected alternate loads with its original fingerprint and is marked rejected.
- **SC-002**: The history presentation recorded before a reopen equals the one after it in 100% of compared parts
  (description, at least 1 comparison and at least 3 searches).
- **SC-003**: A new change after a reopen appears in all 3 history views on the first read.
- **SC-004**: Each of the 2 tests is shown to fail with a planted revert of the behaviour it guards.

## Assumptions

- Test-only feature: the existing reject-and-retain (MG-509), history description, comparison, search, archive and
  cleanup behaviour is expected to meet these requirements; a gap found is fixed in the smallest place and named.
- Real song files in a temporary folder, offline, no provider; the Qt-free core is unchanged.
- "Refresh" means closing and reopening the song (store and service), which rebuilds every view from storage, or bringing
  an open view up to date after a change (see Clarifications).
- Stale approvals, lock checks and atomic commits keep their MG-391 behaviour.
