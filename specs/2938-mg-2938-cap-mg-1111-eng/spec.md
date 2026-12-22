# Feature Specification: Draft album review by album identity (MG-2938, capability of MG-1111)

**Feature Branch**: `feat/r7-g145-album` (group R7-G145; no branch of its own)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "Draft album review should resolve an album identity to inspect ordered draft tracks and duplicate pairs before promotion. Construct two drafts for the same main and confirm pair matches follow the selected draft; a planted run where it does not must be rejected."

The words used here: a **draft** is the album a `studio auto album` run stores (MG-1111): an album revision whose tracks
are songs on the run's own draft branches, not yet promoted to main; the **album identity** is that revision's token
(`a<N>-<sha>`); **main** is the project's main branch.

## Clarifications

### Session 2026-12-22

- Q: How is main's head read? → A: From `midigenesis_ws info <project> --json`: `branches[]` row with `name` "main", its `head`, recorded right after import and compared after every command.
- Q: What makes the two drafts different? → A: Seeds 1 and 2 with the same brief, stop rule and clock; the draft branches differ because each run makes its own, which FR-003 checks; the songs may or may not differ.
- Q: Where does the review's album order come from for comparison? → A: From `result.order` of `album duplicates --album T`; tracks rows must follow it, and `album check --album-revision T` must give the same order in `result.order.tracks[].track` (the arc report rows, by position).
- Q: What does "pairs in album order" mean exactly? → A: For tracks at positions i < j of the measured tracks, the pair has a = track i and b = track j, listed i-major then j; the test builds this list from the order and compares it with the report's pairs.
- Q: Which planted mismatches are run? → A: T2's pair list compared with the pair list expected from T1's order, and T2's branch list compared with T1's; both must be reported as different by the same comparison the real check uses.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Review the draft I choose (Priority: P1)

A musician has run `studio auto album` twice on the same project and has two drafts. Before promoting either, they open
each by its token and see that draft's tracks in its album order, each track's draft branch and song version, and that
draft's duplicate pairs, never a mix of the two drafts.

**Why this priority**: reviewing the wrong draft before a promotion would promote songs the person never checked.

**Independent Test**: CTest `cli.album_draft_review`: two offline runs, then `album duplicates --album T` and `album check
--album-revision T` for each token.

**Acceptance Scenarios**:

1. **Given** drafts T1 and T2 of the same main, **When** the musician runs `studio album duplicates --album T1`, **Then**
   it names T1, lists T1's tracks in T1's album order with their draft branches and song versions, and its pairs name
   only T1's track ids, in album order, n(n-1)/2 of them for n measured tracks.
2. **Given** the same drafts, **When** the musician runs it with `--album T2`, **Then** the same holds for T2, and the
   draft branches of T2's tracks are not those of T1's.
3. **Given** the same drafts, **When** the musician runs `studio album check --album-revision T`, **Then** it names T and
   its order equals the order that duplicates listed for T.

---

### User Story 2 - Nothing is promoted by reviewing (Priority: P1)

The musician's main branch stays exactly as it was: neither run nor any review command changes main's head.

**Why this priority**: review must be safe before an explicit promotion.

**Independent Test**: main's head revision recorded before the runs and after every command.

**Acceptance Scenarios**:

1. **Given** a project, **When** two auto album runs and all review commands have run, **Then** main's head revision is
   the one recorded before.

---

### User Story 3 - A mixed-up review is caught (Priority: P2)

A check that compares a review with its draft rejects a review that does not follow the selected draft.

**Independent Test**: planted inputs to the same comparison.

**Acceptance Scenarios**:

1. **Given** T2's duplicate pairs read against T1's track list, **When** the comparison runs, **Then** it is rejected.
2. **Given** T2's track branches read against T1's, **When** the comparison runs, **Then** it is rejected.

### Edge Cases

- An unknown token is refused (exit 2) and changes nothing.
- A draft track without a song version has null branch and version (MG-3008 rule) and takes part in no pair.
- With no `--album` option the commands read the newest album (T2), which the test also states.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio album duplicates --album T` MUST list T's tracks in T's album order, each with its draft branch and
  song version, and pairs whose a and b are T's track ids in album order (a before b), n(n-1)/2 for n measured tracks.
- **FR-002**: `studio album check --album-revision T` MUST name T and give the same track order.
- **FR-003**: For two drafts of the same main, the draft branches of their tracks MUST be disjoint.
- **FR-004**: Main's head revision MUST be unchanged by the runs and by every review command.
- **FR-005**: The comparison of a review with its draft MUST reject the planted mismatches of User Story 3.
- **FR-006**: An unknown token MUST be refused with exit 2.
- **FR-007**: Offline only (provider offline), 0 USD, no product change unless a check fails against MG-1111's contract;
  album checks advise and never reorder or change songs.

### Key Entities

- **Draft**: album revision token, album order, per track: id, draft branch, song version.
- **Review**: the duplicates output (tracks, pairs) and the check output (album token, order) for one token.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 2 of 2 drafts review to their own tracks, order and pairs.
- **SC-002**: 0 shared draft branches between the two drafts.
- **SC-003**: Main's head is unchanged after 100% of the commands.
- **SC-004**: 2 of 2 planted mismatches are rejected.

## Assumptions

- The clean-4 album brief of the MG-1111 tests (tests/r6/autonomy/album/albums/clean-4.json), offline provider, stop
  rule `max_iterations 2`, seeds 1 and 2, fixed clock.
- Test: `cli.album_draft_review` (real `midigenesis_ws`).
