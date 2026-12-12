# Feature Specification: Screen report locates shared passages

**Feature Branch**: `feat/mg-1241-1245-screen` (group branch; feature MG-1244)

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1244 (ledger scope): "For each match the screen report locates the shared passage (bars or n-gram span)
in the candidate and the reference." Source group PG-20 (product, reference screen); source key CX015-0538-residual.
Nearest features: MG-669 (screen), MG-743, MG-746. Builds on MG-1243 (the longest exact shared run).

## Context

Today a screen match names only the tracks and an overlap share, so a reader must search both songs by hand to find
what is shared. This feature adds to every match the place of the shared passage in the song and in the reference:
the track, the first and last tick and the bars (1-based, first and last bar). The passage is the longest exact shared
run that MG-1243 already measures. It is attributed per source, from that source's own notes, so two sources that
score the same are never given each other's spans.

## Clarifications

### Session 2026-12-12

Autonomous run: each answer is a reversible lead decision (CLAUDE.md "work autonomously").

- Q: Should a passage be located with exact runs or with shared n-gram positions? → A: Exact runs (MG-1243), because
  they give a single contiguous span in both songs; a match that has only near-literal n-grams says "not located"
  with its reason rather than guessing a span.
- Q: Which song line gives the span when a track has more than one screened line? → A: The line holding the longest
  exact run with that reference line (ties: the first line), the same choice MG-1243 reports.
- Q: Do the swapped-label control sources need equal scores exactly? → A: Yes; the test builds the second source as
  the pitch mirror of the first, so both have the same rhythm and n-gram count and the two quotes give equal overlaps.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A quote is located in both songs (Priority: P1)

An experiment runner screens a song that quotes bars 9-10 of a reference at its own bars 17-18. The match says where:
song bars 17-18 and reference bars 9-10.

**Why this priority**: first acceptance row; today only a track-level overlap is reported.

**Independent Test**: `core.screen_passage`.

**Acceptance Scenarios**:

1. **Given** a synthetic reference and a song holding its bars 9-10 (transposed) at bars 17-18, **When** the screen
   runs, **Then** the match carries `passage` with `song` {track, start_tick, end_tick, bars [17, 18]} and `reference`
   {track, start_tick, end_tick, bars [9, 10]} (the planted failure "track-level overlap only" has no passage).

---

### User Story 2 - Each source gets its own span (Priority: P1)

**Independent Test**: `core.screen_passage`.

**Acceptance Scenarios**:

1. **Given** two sources with equal overlap scores, the song quoting source A's bars 9-10 at its bars 5-6 and source
   B's bars 25-26 at its bars 17-18, **When** the screen runs, **Then** A's match locates song bars [5, 6] and
   reference bars [9, 10], and B's match song bars [17, 18] and reference bars [25, 26] (the planted failure "span
   copied from the first source" gives B the span of A).
2. **Given** the same two sources with their labels swapped, **When** the screen runs, **Then** each span follows the
   notes, not the label order: the label now on B's notes gets bars [17, 18] / [25, 26].

---

### User Story 3 - Located on the command line (Priority: P2)

**Independent Test**: `cli.screen_passage`.

**Acceptance Scenarios**:

1. **Given** `studio screen` on the MG-1243 quote fixture (bars 9-10 of the long reference at song bars 3-4), **When**
   it runs twice, **Then** the outputs are byte-identical and the match's passage gives song bars [3, 4] and reference
   bars [9, 10].

### Edge Cases

- A match with no exact shared run of at least two notes (an n-gram share without an exact step in common) carries
  `passage` {located: false, reason: "no exact shared run"} instead of spans.
- A passage that ends exactly on a bar line ends in the bar before it (the last bar is the bar of the last sounding
  tick).
- A reference given without a whole song (lines only) is placed on a 480-per-quarter 4/4 grid.
- Ticks are reported in each song's own resolution; bars come from each song's own meter map.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every match MUST carry `passage` with `located` true and, for the song and the reference, the track, the
  first tick (onset of the first note of the run) and the end tick (end of the last note), and `bars` [first, last]
  (1-based).
- **FR-002**: The passage MUST be the match's longest exact shared run (MG-1243), taken from the matched source's own
  line, so each source's span comes from its own notes.
- **FR-003**: A match without a run of at least two notes MUST carry `located` false and a reason.
- **FR-004**: Existing fields keep their meaning and values; the outcome does not change.
- **FR-005**: Offline, read-only, deterministic, Qt-free.

### Key Entities

- **Passage**: located flag, song span, reference span (track, start tick, end tick, bars), or a reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The planted quote is located at song bars [17, 18] and reference bars [9, 10].
- **SC-002**: With two equal-score sources, each match's spans are its own (bars [5, 6]/[9, 10] and [17, 18]/[25, 26])
  in both label orders.
- **SC-003**: Reruns are byte-identical.

## Assumptions

- One passage per match (the longest exact run); several passages per match can follow later.
- All fixtures are synthetic or project-owned.
