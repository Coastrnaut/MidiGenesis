# Feature Specification: Every version listed after reopen (MG-2255, AC-1)

**Feature Branch**: `feat/g-workspace` (group branch; spec folder
`specs/2255-mg-2255-song-workspace-musician-present-part-2-of-2-continued-2-of-2`)

**Created**: 2026-12-20

**Status**: Draft

**Input**: Ledger MG-2255 "song workspace, musician: present" (source CAP-0614). AC-1: show revision across reopen: all
revisions listed after reopen; restore makes a new revision. Test `backlog.cap_0614.ac01_show_revision_across_reopen`
[fail: planted history screen where the step is skipped].

## Scope of this pass

AC-1 only. AC-2 (storage use of a large history), AC-3 (archive import progress and cancel), AC-4 (history action named
distinctly in menu and keyboard) and AC-5 (last approved take and its musical delta on the recovery screen) are proposed
to the lead as a split (together over 3 h; AC-3 changes the studio window, which another slot owns). They stay open on
the ledger and are not specified here.

## Background

The studio's version list (Edit > Restore version) shows the newest versions of the active branch, at most 200, so a song
with a longer history cannot show, or restore, its older versions once it is reopened.

## Clarifications

### Session 2026-12-20

Autonomous run; reversible lead defaults.

- Q: Is the service's 1,000-version cap per read kept? → A: Yes. The service gains a read that continues from a given
  version, and the list pages through it 1,000 at a time; no single read returns more than 1,000.
- Q: Does "after reopen" mean a new studio session on the same workspace folder? → A: Yes: the document is closed and
  the same folder is opened again (a new store connection), as on the next start.
- Q: Does the list include versions reachable only through a merge's second parent? → A: No. As today it follows the
  branch's line of versions (first parents), which is what Restore offers.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - After reopening, every version is listed and can be restored (Priority: P1)

A musician reopens a song workspace whose branch has more than a thousand versions. The version list shows every one,
newest first, and restoring the oldest adds one new version while every earlier version stays listed.

**Why this priority**: It is the whole acceptance; a version that cannot be seen cannot be restored.

**Independent Test**: `backlog.cap_0614.ac01_show_revision_across_reopen`.

**Acceptance Scenarios**:

1. **Given** a workspace with 1,005 versions on its branch, **When** it is closed and reopened, **Then** the version list
   has 1,005 entries, newest first, each version once, numbers strictly decreasing.
2. **Given** the reopened workspace, **When** the oldest version is restored, **Then** the list has 1,006 entries, the
   newest has the restored content, and all 1,005 earlier entries are unchanged.
3. **Given** a short history (3 versions), **When** reopened, **Then** the list shows exactly 3 (unchanged behaviour).

### Edge Cases

- A caller that asks for a limited number (for example the newest one) still gets exactly that many.
- A workspace with one version lists one.
- Versions of other branches are not listed (active branch only, as today).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The version list MUST list every version of the active branch, newest first, when no limit is asked for,
  however long the history.
- **FR-002**: A caller that asks for N versions MUST get the newest N (1 <= N <= 1,000), as today.
- **FR-003**: The list MUST be the same before and after closing and reopening the workspace.
- **FR-004**: Restoring a listed version MUST append exactly one new version and leave every earlier version listed.
- **FR-005**: Reading the history stays read only and goes through the one workspace service.
- **FR-006**: The workspace service MUST offer a history read that starts at a given version of the branch, with the
  same 1..1000 limit, so the list can page without a single unbounded read.

### Key Entities

- **Version list entry**: version id, text "Version <n>: <reason> (<names>)", version number.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the versions of a 1,005-version branch are listed after reopen.
- **SC-002**: A restore adds exactly 1 version and removes 0.
- **SC-003**: Lists with a limit return exactly the asked number when the history is long enough.

## Assumptions

- The test builds the long history itself (synthetic edits); no copied music.
- Listing a long history in one step is acceptable for the studio's restore dialog (a list of short text lines).
