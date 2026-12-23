# Feature Specification: A local match is reported with its maximum run and places, under the global threshold (MG-3382)

**Feature Branch**: `feat/spec-ahead-9` (spec ahead; no implementation on this branch)
**Created**: 2026-12-22
**Status**: Draft
**Input**: Ledger MG-3382, full-review group DRAFT-07c (owner decision 297, group R7-G098). Six asks with one text,
"local match reported with maximum run and positions under global threshold": CX007-0010, CX008-0156, CX008-0196,
CX015-0020, CX016-0032, CX016-0245. Cluster draft DRAFT-07c "Local and transformed copies detected under the global
threshold" (docs/lab/engineering/idea-inventory/cluster-drafts/drafts-002.md).

## Clarifications

### Session 2026-12-22

Answered by the agent with the recommended option under the owner's standing rule for routine, reversible choices.

- Q: Where does the summary go in the report? → A: One new top-level list `local_summary` in the combined-mode report
  only (one entry per reference, source order); no other key changes.
- Q: How are places beyond the 64-entry cap counted? → A: `places` and `total_equal_notes` count every passage found
  for that reference before the cap; `places_listed` holds only the ones kept in `spans.entries`, and `places_dropped`
  says how many were left out.
- Q: What is the global value of a reference without top-line match rows? → A: 0 with the note "no top-line rows";
  the status then follows from the passages alone.
- Q: Which planted material shows "disjoint 8-note matches"? → A: Eight passages of 8 quarter notes each (8 beats,
  so each reaches the minimum), separated by 4 unrelated notes, so no two merge into one passage.

## Background: what exists on main

- `studio screen` (MG-669) gives a global number per reference: the share of the song's top-line 6-note sequences
  found in it, against the threshold 0.35 (uncalibrated).
- The combined mode (MG-3806) finds passages the song shares with a reference over all pitched tracks, with changed
  notes allowed and rhythm not compared, and lists each with its place in both songs. A passage counts from 8 equal
  notes over 8 beats with 3 different pitches.
- What no report gives is one statement per reference that puts the two side by side: "the global value is under its
  threshold, but there is a local match", with the longest passage, how many places there are, how many notes they
  hold together and where they are. Without it, eight separate 8-note passages and one 64-note passage both read as
  "64 notes in common".

## Which source ask each criterion stands for

| AC | Source ask | What it adds | Covered by |
|----|-----------|--------------|------------|
| AC-1 | CX007-0010 | A short shared motif inside otherwise different songs is reported with its run. | US1 scenario 1 |
| AC-2 | CX008-0156 | The report names the positions in both songs. | US1 scenario 1 |
| AC-3 | CX008-0196 | Local detection beside the global score (source S046). | US1 scenario 2 |
| AC-4 | CX015-0020 | Eight disjoint matches and one contiguous match read differently (maximum run vs total). | US2 |
| AC-5 | CX016-0032 | A tempo-changed copy is still found. | US1 scenario 3 |
| AC-6 | CX016-0245 | Same text; the summary is stated when the global value is under the threshold. | US1 scenario 2 |

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A local match under the global threshold is stated (Priority: P1)

A musician screens a song against references in the combined mode. For a reference whose global value stays under
the threshold but which shares a passage, the report states "local match under the global threshold" and gives the
longest passage (notes, beats, bars in both songs), the number of places, the total equal notes and every place.

**Why this priority**: it is the shared text of all six asks.

**Independent Test**: a planted song that shares one 2-bar motif (8 quarter notes) with an otherwise different
reference: global value under 0.35, summary "local_under_global" with maximum run 8 notes at the bars of both songs.

**Acceptance Scenarios**:

1. **Given** a song sharing one passage with a reference, **When** it is screened in the combined mode, **Then** the
   reference's summary names the maximum run (notes, beats), the places (song bars, reference bars) and the total.
2. **Given** the global value under the threshold and at least one passage, **When** it is screened, **Then** the
   summary's status is `local_under_global` and names the global value and the threshold.
3. **Given** a copy of the passage played at another tempo (same notes, durations scaled by 0.8), **When** it is
   screened, **Then** it is found as a passage and summarised the same way.

---

### User Story 2 - Disjoint and contiguous matches read differently (Priority: P1)

**Independent Test**: reference R1 shares eight disjoint 8-note passages (each 8 quarter notes, separated by
unrelated notes) and R2 one contiguous 64-note passage. R1: maximum run 8, 8 places, total 64. R2: maximum run 64,
1 place, total 64. Planted fault: a summary that reports only the total gives the same line for both and is rejected.

**Acceptance Scenarios**:

1. **Given** R1 and R2, **When** the song is screened, **Then** the two summaries differ in maximum run and number of
   places, and their statements say so in words.

### Edge Cases

- No passage for a reference: summary status `no_local_match`, maximum run absent, places empty.
- Global value at or over the threshold and passages too: status `global_and_local`.
- Global value over the threshold without a passage: status `global_only`.
- More than 64 passages: see FR-003 (`places` counts all, `places_listed` the kept ones, `places_dropped` the rest).
- Modes `top` and `all_voice`: unchanged (no summary).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: In the combined mode, the report MUST hold one summary per screened reference, in source order.
- **FR-002**: Each summary MUST give the reference label, the global value (the largest top-line overlap of that
  reference's match rows) and the threshold with its status, and a status: `local_under_global`, `global_and_local`,
  `global_only` or `no_local_match`.
- **FR-003**: Each summary with passages MUST give the maximum run (equal notes, beats and the bars in both songs of
  the passage with the most equal notes), `places` (every passage found for that reference), `total_equal_notes` (over
  all of them), `places_listed` (song bars, reference bars, equal notes of the passages kept in `spans.entries`, in
  that order) and `places_dropped`.
- **FR-004**: Each summary MUST carry one plain-English line, for example "local match under the global threshold:
  longest 8 notes (8 beats) in 8 places, 64 notes in all".
- **FR-005**: The outcome rule of the combined mode MUST NOT change (a hit only when a passage reaches the minimum).
- **FR-006**: The outputs of the modes `top` and `all_voice`, and of the bundle export, MUST stay byte-identical.
- **FR-007**: The screen stays read-only, offline, deterministic and makes no judgement of merit.

### Key Entities

- **Local summary**: source, global value, threshold, threshold status, status, maximum run, places, total, dropped,
  statement.

## Success Criteria *(mandatory)*

- **SC-001**: The one-motif fixture gives status `local_under_global` with maximum run 8 and both places correct.
- **SC-002**: R1 and R2 give (8, 8, 64) and (64, 1, 64); the planted total-only summary is rejected.
- **SC-003**: The tempo-changed copy (0.8 durations) is found (1 place).
- **SC-004**: Existing screen goldens of the modes `top` and `all_voice` are byte-identical.

## Assumptions

- "Global threshold" is the screen's top-line overlap threshold (0.35 or the caller's); "local match" is a passage of
  the MG-3806 combined mode.
- The test material is synthetic (FR-010 of MG-3806).
- The album guard (MG-746) is not changed here.
