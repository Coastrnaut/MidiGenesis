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

- `studio screen` (MG-669) gives a global number per reference line: the overlap, shared 6-note sequences divided by
  the 6-note sequences of the reference line (a sequence is six steps from note to note, so it spans seven notes), against the threshold (0.35 uncalibrated by default, or the caller's).
  A match row is a hit when its overlap is at least the threshold.
- The combined mode (MG-3806) finds passages the song shares with a reference over all pitched tracks, with changed
  notes allowed and rhythm not compared, and lists each with its place in both songs. A passage counts from 8 equal
  notes over 8 beats with 3 different pitches.
- What no report gives is one statement per reference that puts the two side by side: "the global value is under its
  threshold, but there is a local match", with the longest passage, how many places there are, how many notes they
  hold together and where they are. Without it, eight separate 8-note passages and one 64-note passage both read as
  "64 notes in common".
- MG-1243/1244 already give each row its longest exact run and place, and MG-3348 an alert per hit; the summary adds the
  statement per reference and changes neither.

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
3. **Given** the song plays the reference's 8-note motif with onsets and durations scaled by 0.8 (a faster tempo;
   the reference passage keeps its 8 beats, and beats are counted in the reference as in MG-3806), **When** it is
   screened, **Then** it is found as one passage with maximum run 8 notes and 8 beats.
4. **Given** the song equal to a reference, **When** it is screened, **Then** that reference's status is
   `global_and_local`.
5. **Given** a reference whose 6-note sequences appear in the song only in pieces of 7 notes (each below the 8-note
   minimum), where the pieces overlap in the reference (notes 1-7, 3-9, 5-11 and so on), each set apart in the song by 3
   or more unrelated notes, so that every second 6-note sequence of the reference occurs in some piece and the
   overlap is about a half, **When** it is
   screened, **Then** its status is `global_only` and its maximum run is absent.
6. **Given** an unrelated reference, **When** it is screened, **Then** its status is `no_local_match`.

---

### User Story 2 - Disjoint and contiguous matches read differently (Priority: P1)

A musician reads at once whether a song shares many short passages with a reference or one long one.

**Why this priority**: the two mean different things and look alike in the total.

**Independent Test**: references R1 and R2 have 320 quarter notes each. R1 holds eight 8-note passages, pairwise
different in pitch, each followed by 4 unrelated notes; the song holds the same eight passages in the same order,
each followed by 4 other unrelated notes, so each passage matches only its own place. R2 holds one 64-note passage
that the song holds whole. All other notes of the song (320 quarter notes in all) and of the references are unrelated,
so the overlap of each reference stays under 0.35. Expected: R1 maximum run 8, 8 places, total 64; R2 maximum run 64,
1 place, total 64; both status `local_under_global`. Planted fault "total only": a summary built from the total alone
gives R1 and R2 the same (maximum run, places); the test asserts they differ, so this fault fails it.

**Acceptance Scenarios**:

1. **Given** R1 and R2, **When** the song is screened, **Then** the two summaries differ in maximum run and number of
   places, and their statements say so in words.

### Edge Cases

- No passage and the global value under the threshold: `no_local_match`; maximum run absent, `places` 0, lists empty.
- Global value at or over the threshold and passages too: `global_and_local` (US1 scenario 4).
- Global value at or over the threshold without a passage: `global_only` (US1 scenario 5).
- Two passages with the same number of equal notes: the maximum run is the first of them in the order of the
  passages (MG-3806 order: most equal notes, then song start, then reference start).
- More than 64 passages: see FR-003 (`places` counts all, `places_listed` the kept ones, `places_dropped` the rest).
- Modes `top` and `all_voice`: unchanged (no summary).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: In the combined mode, the report MUST hold one summary per screened reference, in source order.
- **FR-002**: Each summary MUST give the reference label, the global value (the largest overlap of that reference's
  match rows), the report's threshold value and its status (`uncalibrated` or `caller_set`, as in the report), and a
  status by this rule: global = value >= threshold; local = places > 0; local and not global `local_under_global`;
  local and global `global_and_local`; global and not local `global_only`; neither `no_local_match`.
- **FR-003**: Each summary with passages MUST give the maximum run (equal notes, beats and the bars in both songs of
  the passage with the most equal notes; beats counted in the reference, as in MG-3806). A passage may hold changed notes
  (MG-3806), so the maximum run also gives `notes_changed`; when it is not 0 the line says "longest N equal notes with C
  changed between them" (FR-004). It MUST also give `places` (every passage of
  that reference after the MG-3806 one-per-place rule and before the 64-entry cap), `total_equal_notes` (over those
  passages), `places_listed` (song bars, reference bars, equal notes of that reference's passages kept in
  `spans.entries`, in that order; the cap of 64 is shared by all references, as in MG-3806) and `places_dropped`
  (`places` minus the listed ones).
- **FR-004**: Each summary MUST carry one plain-English line, by status: `local_under_global` "local match under the
  global threshold: longest N notes (B beats) in P places, T notes in all"; `global_and_local` "global overlap at or
  over the threshold and a local match: longest N notes (B beats) in P places, T notes in all"; `global_only` "global
  overlap at or over the threshold, no passage reaches the minimum span"; `no_local_match` "no local match". Places
  read "1 place" in the singular. When the maximum run holds changed notes, "longest N notes" reads "longest N equal
  notes with C changed between them".
- **FR-005**: The outcome rule of the combined mode MUST NOT change (a hit only when a passage reaches the minimum).
- **FR-006**: The outputs of the modes `top` and `all_voice` (studio command and the tool `score.screen`) and the
  bundle's `originality_screen.json` MUST stay byte-identical. The combined-mode report gains only `local_summary`;
  no stored golden holds a combined-mode report today, so none changes; the top-mode golden
  tests/fixtures/r6_screen/golden_screen.json stays byte-identical.
- **FR-008**: The description of the command's output and its public page (docs/cli/README.md, `studio screen`) MUST name
  `--mode combined` and the summary.
- **FR-007**: The screen stays read-only, offline and deterministic (a rerun is byte-identical) and keeps its statement
  that it makes no judgement of merit.

### Key Entities

- **Local summary**: source, global value, threshold, threshold status, status, maximum run, places, total, places listed,
  dropped, statement.

## Success Criteria *(mandatory)*

- **SC-001**: The one-motif fixture gives status `local_under_global` with maximum run 8 and both places correct.
- **SC-002**: R1 and R2 give (8, 8, 64) and (64, 1, 64); the planted total-only summary is rejected.
- **SC-003**: The tempo-changed copy (onsets and durations 0.8) is found (1 place, maximum run 8 notes, 8 beats).
- **SC-005**: The fixtures of US1 scenarios 4-6 give `global_and_local`, `global_only` and `no_local_match`.
- **SC-006**: `studio screen --mode combined` on files gives the summary on the person's way, and a passage with one
  changed note says so in its line.
- **SC-004**: Existing screen goldens of the modes `top` and `all_voice` are byte-identical.
- **SC-007**: The description of the command's output and docs/cli/README.md (studio screen) name --mode combined and the summary (FR-008).

## Assumptions

- "Global threshold" is the screen's top-line overlap threshold (0.35 or the caller's); "local match" is a passage of
  the MG-3806 combined mode.
- The test material is synthetic (FR-010 of MG-3806).
- The album guard (MG-746) is not changed here.
