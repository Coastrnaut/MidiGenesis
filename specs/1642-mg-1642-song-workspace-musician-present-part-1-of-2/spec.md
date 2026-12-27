# Feature Specification: Show where a change came from, label restored copies, report merge bases, compare by id

**Feature Branch**: `feat/spec-ahead-2`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-1642 (ledger, source CAP-0230, owner-start). AC-1: searching history for a change explains which merged
branch it came from (`backlog.cap_0230.ac01_search_names_change_source`). AC-2: a restored copy and the live original
are labelled differently and their histories can be compared (`backlog.cap_0230.ac02_restored_copy_labelled`). AC-3
(AC-4 merged into it): a merge reports its base; a criss-cross merge reports both candidate bases, and the comparison
shows both sides' changes since the base (`backlog.cap_0230.ac03_merge_reports_both_bases`). AC-5: the studio can name a
version, list branches and compare two versions chosen by id (`backlog.cap_0230.ac05_compare_two_versions_by_id`).

Already on main: history search with author, branch, section and decision filters (MG-387); a version diff by stable
identity between any two versions (MG-383); naming versions (MG-380); listing branches and `studio branch diff --from
--to`; the nearest common ancestor of two versions (MG-377); restore as a new song writes a `workspace.restored` record
(MG-349). Missing: the merge link in search results, a label for restored copies with a history comparison, all
candidate bases of a merge, and a check that comparing two chosen versions really uses those two.

Smallest testable readings (stated because the ledger wording is short): "the studio" in AC-5 is the `studio` command
line plus the core calls it uses; the window's commands are the GUI split. A "candidate base" is a common ancestor of
both sides that is not itself an ancestor of another common ancestor.

## Clarifications

### Session 2026-12-22

Decided with documented defaults under the standing rule for autonomous work (no owner question).

- Q: When does a merge "carry" a change into a branch? → A: Merge M (recorded on branch T) carries version V when V
  is reachable from M's second (or later) parent but not from M's first parent; the result lists each such M in
  version order with T.
- Q: How are versions matched when comparing a restored copy with its original? → A: By version id: a restore copies
  the stored history, so shared versions keep their ids; the song ids must be equal, otherwise refused as unrelated.
- Q: Where is the merge report produced? → A: As a read-only core report used before a merge (by the studio command
  line's merge preview and the window); this feature adds the core report and its test, and does not change the
  command-line output, so stored command outputs keep their meaning.
- Q: Which window commands are left to the GUI split? → A: Showing the merge link and the label, the history comparison
  view, and choosing two versions to compare; naming and listing branches already exist in the window.

### Session 2026-12-23

- Q: Which acceptance items does MG-1642 build (independent reader aa4d)? → A: Scope: MG-1642 builds AC-1, AC-2, AC-3
  and AC-5; the proposed size split into MG-1642b is withdrawn (the window commands stay the GUI split MG-1642-gui).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Search tells where a change came from (Priority: P1)

A musician searches the song's history for a bass change and finds it. The result says the change was made on the
"Bridge idea" draft and reached main in the merge at version 14.

**Why this priority**: AC-1; without it a merged change looks as if it was made on main.

**Independent Test**: a change recorded on a draft and merged into main is found by search; its result names the draft
and the merge version.

**Acceptance Scenarios**:

1. **Given** a change made on draft "B" and merged into main at version M, **When** the history is searched for it,
   **Then** the result names branch "B" and says "merged into main at version M".
2. **Given** a change made directly on main, **When** it is found, **Then** it names main and no merge.
3. **Given** a change merged twice (into an alternative, then into main), **When** it is found, **Then** both merges are
   listed in order.

---

### User Story 2 - A restored copy is labelled and comparable (Priority: P2)

The musician restores a backup next to the live song. The copy is labelled "Restored copy of backup <id>, made <time>";
the original stays "Original". They compare the two histories: shared versions, and versions only in one.

**Why this priority**: AC-2; two songs with the same name and no label are easy to confuse.

**Independent Test**: restore a backup, add 2 versions to the original afterwards: labels differ; comparison shows all
shared versions and 2 only in the original.

**Acceptance Scenarios**:

1. **Given** a restored copy, **When** its label is read, **Then** it names the backup id and its creation time; the
   original's label is "Original".
2. **Given** the original gained 2 versions after the backup, **When** the histories are compared, **Then** the result
   lists every shared version once and the 2 versions only in the original.
3. **Given** a song that was never restored, **When** its label is read, **Then** it is "Original".

---

### User Story 3 - A merge reports its base or bases (Priority: P1)

Before merging, the musician sees the version both sides started from and what each side changed since then. In a
criss-cross history (two branches that merged into each other) both candidate bases are reported, each with both sides'
changes.

**Why this priority**: AC-3/AC-4; one hidden base can hide one side's changes.

**Independent Test**: a criss-cross song: the merge report has 2 bases, and for each base both sides' changes.

**Acceptance Scenarios**:

1. **Given** a simple fork, **When** the merge report is made, **Then** it names one base and lists the changes of the
   current side and of the incoming side since that base.
2. **Given** a criss-cross history, **When** the merge report is made, **Then** it names both candidate bases, ordered
   by version number, each with both sides' changes.
3. **Given** two sides with no common version, **When** the report is made, **Then** it is refused as unrelated.

---

### User Story 4 - Compare two chosen versions (Priority: P1)

The musician names version 5 "first chorus", lists the branches, and compares version 3 with version 5 by their ids.
The comparison is of exactly those two versions, not of the newest one.

**Why this priority**: AC-5; the named fail is a compare that silently uses the newest version.

**Independent Test**: with 7 versions, compare 3 with 5 by id: the result's two content fingerprints equal those of
versions 3 and 5, and differ from version 7's.

**Acceptance Scenarios**:

1. **Given** versions 1-7, **When** 3 and 5 are compared by id, **Then** the reported fingerprints are those of 3 and 5.
2. **Given** a version named "first chorus", **When** it is compared by name with version 3, **Then** the same result as
   by id.
3. **Given** an unknown id, **When** a compare is asked, **Then** it is refused naming the id; nothing falls back to the
   newest version.

### Edge Cases

- A merge whose incoming side has been archived: the search result still names the branch, marked archived.
- A change found on a branch that was later deleted by history cleanup: the result names the branch as removed.
- Comparing histories of two unrelated songs (different song ids): refused as unrelated.
- A restored copy restored again: the label names the newer restore and that it came from a restored copy.
- More than two candidate bases: all are reported (no limit beyond the history size).
- Song kinds: workspace songs only; classic `.mgproj` files have no versions or branches.
- All four actions only read; none changes the song.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every history search result MUST name the branch its version was recorded on and every merge, in order,
  that carried it into another branch (merge version number and target branch); a merge carries a version when the
  version is reachable from the merge's second or later parent and not from its first parent. A branch that is
  archived, or that was removed by history cleanup, is still named and marked as such.
- **FR-002**: A song MUST carry a label: "Original", or "Restored copy of backup <id>, made <time>" when it was restored,
  with ", from a restored copy" appended when the restored backup was itself taken from a restored copy.
- **FR-003**: Comparing the histories of a restored copy and its original MUST list the shared versions and the versions
  only in each, and MUST refuse songs with different song ids.
- **FR-004**: A merge report MUST name every candidate base (ordered by version number) and, for each, both sides'
  changes since it; two sides with no common version MUST be refused.
- **FR-005**: Comparing two versions MUST use exactly the two versions named (by id or by version name); an unknown
  reference MUST be refused with its name and nothing MUST fall back to another version.
- **FR-006**: Naming a version and listing branches MUST stay as they are on main; the acceptance check uses them.
- **FR-007**: All four actions MUST only read, and MUST make no network or provider call.

### Key Entities

- **Merge link**: merge version number, target branch, source branch.
- **Song label**: kind (original or restored), backup id, backup time.
- **History comparison**: shared versions, versions only in the first, versions only in the second.
- **Merge report**: list of bases; per base the current side's changes and the incoming side's changes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the planted song, the merged change's search result names its branch and 1 merge; a direct change
  names 0 merges.
- **SC-002**: After a restore plus 2 later edits to the original, labels differ and the comparison lists exactly 2
  versions only in the original.
- **SC-003**: On the planted criss-cross song the merge report names 2 bases, each with a non-empty change list for both
  sides.
- **SC-004**: Comparing versions 3 and 5 of 7 reports the fingerprints of 3 and 5 (0 matches with version 7).

## Assumptions

- The window's merge-link and label display, the history comparison view and the two-version chooser are the GUI
  split MG-1642-gui (studio window slot).
- Scope: MG-1642 builds AC-1, AC-2, AC-3 and AC-5 (no size split; Clarifications 2026-12-23). The tests keep their ledger names.
- Changes since a base are the existing version diff between the base and each side.
