# Feature Specification: Parts that no longer fit the song around them (MG-3050)

**Feature Branch**: `feat/g-reports`

**Created**: 2026-12-21

**Status**: Draft

**Input**: Ledger MG-3050: "New capability workspace-locks: proposal-staleness-check. Dependent stale parts flagged and disjoint stale proposals admitted; planted run where it does not hold (test must reject)." The ledger states this sentence three times (AC-1, AC-2 and AC-3, source rows CX013-0343, R-IDEA-30411 and R-IDEA-30717); it is one capability here, and FR-001 to FR-004 cover all three.

## Clarifications

### Session 2026-12-21

Decided with documented defaults under the standing rule for autonomous work.

- Q: Which rules decide "stale"? → A: The ones that already decide whether a proposal may be accepted onto a newer song; the check runs them without storing anything (FR-003).
- Q: Do stale parts block a merge? → A: No. A merge that worked before still works; the parts are named so that the musician can look at them (FR-005).
- Q: With which chords is a part compared when neither side changed its notes? → A: With those of the song that is merged into, because that is what the musician heard it with; chords brought in by the draft therefore flag it (FR-004).
- Q: Does a chord written another way but with the same notes count as a change? → A: No. Chords are compared by the notes they contain, their bass and their place (FR-004).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Know which waiting proposals still fit (Priority: P1)

Several proposals wait for the musician's decision while the song moves on. They run `studio proposals check` and see for
each one: it still fits the current song and can be accepted, or it was made around something that has changed since
(the chords in bars 5 to 6, for example) and should be looked at again. Nothing is decided for them.

**Why this priority**: It is the whole acceptance for proposals.

**Independent Test**: Two proposals wait, one that changes the bass in bar 5 and one that changes the lead in bar 1. The
musician changes the chord of bar 5. The check flags the bass proposal and names the chords of bar 5, and says that the
lead proposal still fits. Accepting the lead proposal works; accepting the bass proposal is refused.

**Acceptance Scenarios**:

1. **Given** a proposal made on an older version, and newer edits elsewhere in the song, **When** the check runs, **Then** the proposal is "fits" and accepting it onto the newer song works.
2. **Given** a proposal made around chords, key, metre, sections or notes that have changed since, **When** the check runs, **Then** it is "stale" with what changed and in which bars, and accepting it is still refused.
3. **Given** a proposal and the song that both changed the same notes, or a proposal that touches locked notes, **When** the check runs, **Then** it is "conflict" or "locked", and accepting it is still refused.

---

### User Story 2 - See the parts a merge leaves behind (Priority: P1)

A musician merges a draft into the song. The draft's bass was written over the old chords, and the song has new chords
in those bars. The merge report names the bass and the bars, so the musician knows what to play over again. The merge
itself keeps working as before.

**Why this priority**: The source asks name the merge of a draft explicitly.

**Independent Test**: Change the chords in the song and the bass in the draft, in the same bars; look at the merge report
before applying: the bass is listed under stale parts with those bars, and a part that plays in other bars is not.

**Acceptance Scenarios**:

1. **Given** a draft whose bass was written before the song's chords changed in the same bars, **When** the merge is prepared, **Then** the report lists the bass, the bars and "chords".
2. **Given** a draft that brings new chords under a part the song already has, **When** the merge of those bars is prepared (chords come with a bar range; a merge of the whole song takes notes and tracks), **Then** that part is listed for those bars.
3. **Given** a draft whose changes have nothing to do with the changed bars, **When** the merge is prepared, **Then** the list is empty and the report is as it was before this feature.

### Edge Cases

- No waiting proposals: an empty list, not an error.
- A drum part does not depend on chords or key; it is flagged only when the metre changed.
- A proposal whose starting version cannot be read: "unknown" with the reason; never "fits".
- The check itself accepts, rejects and records nothing, also not a refusal.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** (AC-1, AC-2, AC-3): The check MUST give every waiting proposal exactly one state: current (made on the current version), fits (older, but nothing it was made around has changed), stale, conflict, locked or unknown.
- **FR-002** (AC-1, AC-2, AC-3): A stale proposal MUST name what changed (chords, key, metre, form, own notes, or a clash it would now make) and the bars.
- **FR-003** (AC-1, AC-2, AC-3): A proposal shown as "current" or "fits" MUST be accepted by `studio proposals accept --merge-stale` on the same song, and one shown as "stale", "conflict" or "locked" MUST be refused by it. The check and the acceptance use the same rules.
- **FR-004** (AC-1, AC-2, AC-3): A merge report MUST list every part that would sound over chords, a key or a metre other than those it was next to in the version its notes come from, with the bars and what differs. Notes that neither side changed belong to the song merged into. Chords are compared by the notes they contain, their bass and their place, not by how they are spelled. When there is none, the report has no such list and is unchanged.
- **FR-005**: No refusal may get weaker: an acceptance without the merge option on a moved song, a conflict, locked notes and a missing approval are refused exactly as before, with the same codes. The flag of FR-004 is a warning; it does not block a merge that worked before, and allows none that was refused.
- **FR-006**: The check MUST be available as the studio command `studio proposals check` and the flags in the report of `studio branch merge` and of the merge tool for assistants, which share one report. The studio's merge window shows the same warning.
- **FR-007**: The check MUST change nothing: no version, decision or refusal record.

### Key Entities

- **Proposal state**: the proposal, its starting version, the state, and the reasons with bars.
- **Stale part**: a track of the merged song, the bars, and which of chords, key and metre differ.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In a song with one proposal of each state, 6 of 6 states are right (test `backlog.mg_3050.ac01_proposal_states`).
- **SC-002**: For every proposal of that song the acceptance agrees with the state: admitted when "current" or "fits", refused with the same code as before otherwise (test `backlog.mg_3050.ac02_conflicting_stale_refused`).
- **SC-003**: The planted merge lists the dependent part and its bars and no other part; the unrelated merge lists none (test `backlog.mg_3050.ac03_merge_flags_dependent_parts`).
- **SC-004**: The number of versions and events in the workspace is the same before and after the check.

## Assumptions

- "Dependent" is measured from the song: chords, key and metre in the bars where the part plays. Whether the part still sounds good over the new chords is the musician's judgement; the report says "look at it again", not "wrong".
- Taking over a whole candidate version (promote) is not a merge of two edited songs; its report does not list stale parts, and a waiting proposal is covered by the check.
- The rules for proposals are those of the merge option that already exists for accepting a proposal onto a newer song; this feature adds no new way to accept.
