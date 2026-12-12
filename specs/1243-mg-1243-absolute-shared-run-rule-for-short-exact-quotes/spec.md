# Feature Specification: Absolute shared-run rule for short exact quotes

**Feature Branch**: `feat/mg-1241-1245-screen` (group branch; feature MG-1243)

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1243 (ledger scope): "A short exact quote from a long reference is flagged by an absolute shared-run rule,
not only by the share of the reference's n-grams." Source group PG-19 (product, reference screen); source key
R-IDEA-22537. Nearest features: MG-669 (screen), MG-743 (representations).

## Context

The MG-669 screen flags a match when the share of the reference line's n-grams found in the song reaches the threshold
(0.35 by default). For a long reference that share stays small even when the song copies two whole bars of it note for
note: two bars of a 64-bar line are about 3% of its n-grams. This feature adds an absolute rule: the longest run of
consecutive notes that the song and a reference line share exactly is measured, and a run at least as long as the
rule's length is flagged on its own, whatever share of the reference it is. The rule finds shared material only; it is
not a judgement of overlap risk or merit.

## Clarifications

### Session 2026-12-12

Autonomous run: each answer is a reversible lead decision (CLAUDE.md "work autonomously").

- Q: Must both the note count and the beat length reach the rule, or either one? → A: Both (FR-003): many short notes
  in one beat, or two long notes over two bars, are too little to call a quote.
- Q: Is the rule caller-adjustable in this feature? → A: No; the minimums are fixed and reported in `run_rule`, so a
  reader can re-judge from `shared_run`; a caller option can follow after E04.
- Q: Which ticks define a beat when the reference has its own resolution? → A: Both lines are put on a 480-per-quarter
  grid before comparing, and a beat is one quarter note (480 grid ticks) whatever the meter.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Two exact bars of a long reference are flagged (Priority: P1)

An experiment runner screens a song that copies two bars of a 64-bar reference exactly (at another pitch level) inside
its own material. The report flags the match by the run rule and gives the run's length.

**Why this priority**: first acceptance row; today such a quote is clear.

**Independent Test**: `core.screen_shared_run` on a synthetic 64-bar reference.

**Acceptance Scenarios**:

1. **Given** a synthetic 64-bar reference line and a song that holds its bars 9-10 (all notes of the two bars, same
   rhythm, transposed) between unrelated material, **When** the screen runs, **Then** the share-only overlap of that
   match is below the threshold (the planted failure: the share-only rule leaves it clear), the match carries
   `shared_run` with its length in notes and beats (8 beats for two 4/4 bars), `run_hit` is true, and the outcome is
   `hit`.

---

### User Story 2 - A shorter shared run is not flagged (Priority: P1)

**Independent Test**: `core.screen_shared_run`.

**Acceptance Scenarios**:

1. **Given** a song that shares only one beat of notes with the reference, **When** the screen runs, **Then** no match
   has `run_hit` true and the outcome is `clear` (the planted failure "flag any shared n-gram" would flag it).
2. **Given** a song sharing a run one note or one beat shorter than the rule's length, **When** the screen runs,
   **Then** `run_hit` is false for it.

---

### User Story 3 - The rule is visible in every report and on the command line (Priority: P2)

**Independent Test**: `cli.screen_shared_run`.

**Acceptance Scenarios**:

1. **Given** any screen, **When** the report is built, **Then** it contains `run_rule` with the minimum notes, the
   minimum beats, what "exact" means and the rule version, and every match carries `shared_run` and `run_hit`.
2. **Given** `studio screen` on a fixture song quoting two bars of a long fixture reference, **When** it runs twice,
   **Then** the outputs are byte-identical and the outcome is `hit` through `run_hit` while the overlap stays below
   0.35.

### Edge Cases

- A song line or reference line with fewer than two notes has no step and no run (`shared_run.notes` is 0).
- Ticks are compared on a 480-per-quarter grid, so songs stored at another resolution compare correctly; a tick that
  does not land on that grid is rounded to the nearest grid tick.
- The run rule uses the same lines as the MG-669 screen (the top line of each pitched track); drums are never screened.
- A match row exists when its overlap is above 0 or its run reaches the rule; a run that hits with overlap 0 (a quote
  shorter than one n-gram but long in time) still produces a row.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: For every pair of a song line and a reference line the screen MUST measure the longest run of consecutive
  notes shared exactly: each step between two neighbouring notes must have the same pitch interval, the same
  inter-onset time and the same two note lengths, at any pitch level and any start time.
- **FR-002**: The run length MUST be reported in notes and in beats (quarter notes from the first note's onset to the
  last note's end, measured on the reference line, rounded to 6 decimals).
- **FR-003**: A run MUST be flagged (`run_hit`) when it has at least 6 notes and lasts at least 8 beats (two bars of
  4/4); both values are reported in `run_rule`.
- **FR-004**: The outcome MUST be `hit` when any match's overlap reaches the threshold or any match's `run_hit` is true.
- **FR-005**: Every report MUST include `run_rule` (min_notes, min_beats, exact-match definition, version `mg-1243/1`);
  every match MUST include `shared_run` {notes, beats} and `run_hit`.
- **FR-006**: The existing overlap, threshold and hit fields MUST keep their MG-669 meaning and values.
- **FR-007**: Offline, read-only, deterministic, Qt-free; no new input is needed.

### Key Entities

- **Shared run**: the longest exact run between one song line and one reference line (notes, beats).
- **Run rule**: minimum notes, minimum beats, definition, version.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The two-bar quote of the 64-bar reference has overlap < 0.35, a shared run of at least 8 notes and 8
  beats, and outcome `hit`.
- **SC-002**: A one-beat overlap gives outcome `clear` with no `run_hit`.
- **SC-003**: Reruns are byte-identical.

## Assumptions

- Minimums 6 notes and 8 beats (two 4/4 bars) are a reversible lead decision; they are reported in every report so a
  reader can apply another rule, and E04 may calibrate them later.
- "Exact" is transposition-invariant, like the MG-669 screen; a quote at the original pitch is a special case.
- All fixtures are synthetic or project-owned.
