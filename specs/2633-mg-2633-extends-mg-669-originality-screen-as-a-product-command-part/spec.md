# Feature Specification: The screen locates an inner-voice source and states its tolerance (MG-669 extension, AC-1)

**Feature Branch**: `feat/g-originality-perf`

**Created**: 2026-12-20

**Status**: Draft

**Input**: MG-2633 (rule-8 addition to the passed MG-669; source R8-360). The ledger lists 12 ACs; this feature
delivers AC-1 only and proposes a split for AC-2..AC-12 (see Scope). AC-1: "Reference screen locates inner-voice source
and tolerance; near-literal whole-piece hit alone does not. (residual after MG-669)".

## Scope

In scope: AC-1. Out of scope (proposed split, one new id each or grouped): AC-2 polyphonic piano-roll similarity
baseline in originality_screen.json; AC-3 approved-reference-only and provenance naming reference and version; AC-4
match locator and short-span minimum test; AC-5 false hits, misses, threshold and adjudication protocol; AC-6 measured
error rates with the versioned detector; AC-7 both matched spans with bar ranges and within-song reuse; AC-8 child b
alias; AC-9 all-voices combined fingerprint; AC-10 GUI reference picker and provenance audience; AC-11/AC-12 GUI export
path tests.

## Clarifications

### Session 2026-12-20

- Q: Does a voice location change the hit outcome? → A: No; locations explain hits and never change the outcome or the threshold (FR-005, Assumptions).
- Q: Is the studio command's answer schema extended with the new field? → A: Not in this feature: the output schema is open (no additionalProperties false), so the field passes through; documenting it in the catalog and the generated CLI reference is listed with the AC-7 follow-up (FR-001).
- Q: Which test name carries AC-1? → A: `backlog.r8_360.ac01` (the ledger names `backlog.r8_360.ac02` for AC-2), a mode of the existing Qt-free screen_modes_check program (FR-007).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A whole-piece all-voice hit names where the copied inner voice is (Priority: P1)

A person screens a song in the all-voice mode. When a reference line is hidden as an inner voice of one of the song's
tracks, the report says which song track and voice line carries it, which reference track and voice line it comes from,
the note span and bars in both songs, and the tolerance the locator used. A whole-piece representation hit with no such
located voice run is marked as not located, so a reader can tell a located copy from a set-level resemblance.

**Why this priority**: it is AC-1.

**Independent Test**: a reference line planted as the middle voice of a three-voice pad is located (song track PAD,
voice top2; reference track REF, voice top1, its bars) with the tolerance named; an unrelated reference has no location
and its entries say not located; the top mode report is unchanged.

**Acceptance Scenarios**:

1. **Given** a song whose pad's middle voice carries a reference line, **When** it is screened in all_voice mode,
   **Then** `voice_locations` has an entry naming the song track and voice, the reference track and voice, both spans
   (start and end tick, first and last bar) and the run length in notes, and the block states the tolerance.
2. **Given** a representation entry that hits on whole-piece containment, **When** no voice run of at least the minimum
   length was found for its source, **Then** the entry says `located: false` with the reason; with a run it says
   `located: true`.
3. **Given** the top mode, **When** the screen runs, **Then** its report is byte-identical to before (no new field).
4. **Given** the same inputs twice, **When** the screen runs, **Then** the reports are identical.

### Edge Cases

- Voice lines shorter than the minimum run are never located.
- Drum and percussion tracks are not screened (as in MG-669).
- Several equally long runs between one pair of voices: the earliest in the song is reported.
- More than 64 located pairs: the first 64 in report order are kept and the block says how many were dropped.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: In all_voice mode the report MUST carry `voice_locations` with a `tolerance` block and `entries`.
- **FR-002**: The tolerance MUST state: pitch compared as exact consecutive intervals, transposition invariant; rhythm
  ignored; voices are the MG-687 pitch-rank lines; minimum run of 6 notes (the MG-1243 minimum); 0 mismatches allowed.
- **FR-003**: Each entry MUST give source label, song {track, voice, start_tick, end_tick, bars [first, last]},
  reference {track, voice, start_tick, end_tick, bars}, and notes (run length); one entry per (song track and voice,
  reference track and voice) pair, the longest run, earliest song position on ties.
- **FR-004**: Every all_voice representation entry MUST carry `located` (true when its source has at least one voice
  location) and, when false, `located_reason`.
- **FR-005**: The top mode report MUST NOT change.
- **FR-006**: Entries are ordered by source order, then run length (longest first), then song track and voice, then
  reference track and voice; at most 64, with `dropped` counting the rest.
- **FR-007**: The screen stays read-only, deterministic, offline and Qt-free; tests use planted synthetic material only.

### Key Entities

- **Voice location**: source, song span, reference span, notes.
- **Tolerance**: pitch rule, rhythm rule, voices, min_notes, mismatches.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The planted inner voice is located in 1 of 1 cases with the right song track, voice and bars.
- **SC-002**: The unrelated reference has 0 locations and every one of its entries says not located.
- **SC-003**: The top-mode report of the planted song is unchanged (no voice_locations key).

## Assumptions

- The locator reuses the MG-687 voice lines and the MG-1243 run minimum; thresholds for the hit outcome are unchanged
  (the location explains a hit, it does not change the outcome).
