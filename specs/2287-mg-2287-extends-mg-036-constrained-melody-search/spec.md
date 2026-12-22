# Feature Specification: MG-2287 melody conflict set and tied repeat pattern

**Feature**: `2287-mg-2287-extends-mg-036-constrained-melody-search` · **Created**: 2026-12-22 · **Status**: Draft
**Input**: ledger MG-2287 (rule-8 addition to the passed MG-036, source R8-014), AC-1..AC-3, tests backlog.r8_014.ac01..ac03.

## Clarifications

### Session 2026-12-22

- Q: Is the minimal conflict set the smallest possible set, or minimal in the sense that no named constraint can be
  dropped? → A: Minimal (no named constraint can be dropped), found in the fixed order of FR-001; not guaranteed smallest.
- Q: Does a tied note keep the velocity of the first strike? → A: Yes; the merged note keeps the first note's start, pitch
  and velocity and ends where the last tied position ends.
- Q: Is a request "satisfiable" when only the exact check finds a line though the beam does not? → A: Yes; feasibility is
  the exact check's answer, and the refusal then says a line exists.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Why can't this melody be made? (Priority: P1)

As a composer asking for a constrained melody that cannot exist, I want a conflict report naming a minimal set of my
constraints that clash, so I know which one to loosen (backlog.r8_014.ac01).

**Independent Test**: a request with range C4..E4, max leap 1 and end on G gives a conflict set that includes `range`
and `end_pitch`; loosening any one named constraint makes it satisfiable; each named one is needed (dropping it from the set
leaves a satisfiable request with the rest kept).

**Acceptance Scenarios**:

1. **Given** an infeasible request, **When** explained, **Then** the report says infeasible and names a non-empty set from
   {range, max_leap, end_pitch, chord_tones_strong_beats, repeat_pattern}.
2. **Given** that set, **When** any one named constraint is loosened, **Then** the request is satisfiable.
3. **Given** a feasible request, **When** explained, **Then** the report says feasible with an empty set.

### User Story 2 - A repeat pattern is kept (Priority: P1)

As a composer, I want to mark positions that repeat an earlier position, so the solver writes a repeated figure, and with
ties on, a position that repeats the one just before it holds that note longer instead of striking it again
(backlog.r8_014.ac02).

**Independent Test**: two bars at one note per beat with positions 4..7 repeating 0..3 give a melody whose second bar
equals its first; with ties on and position 1 repeating 0, the first note lasts two beats and there is one note fewer.

**Acceptance Scenarios**:

1. **Given** a repeat pattern, **When** solved, **Then** every marked position has the pitch of the position it repeats.
2. **Given** ties on, **When** a position repeats the one before it, **Then** the earlier note is extended to cover it.
3. **Given** no pattern, **When** solved with a seed, **Then** the notes equal the MG-036 result for the same seed.

### User Story 3 - The refusal says why (Priority: P2)

As a composer, I want the refusal of an infeasible request to name the minimal conflict set, and to say when a line exists
but the search lost it, so the message is actionable (backlog.r8_014.ac03).

**Independent Test**: the infeasible request of US1 is refused with `search.infeasible` and a message containing
"minimal conflict:" and the set; a request whose line exists but whose beam of width 1 lost it says "a line exists".

**Acceptance Scenarios**:

1. **Given** an infeasible request, **When** solved, **Then** the refusal names the set.
2. **Given** a feasible request the beam loses, **When** solved, **Then** the refusal says a line exists and to widen the beam.

### Edge Cases

- A repeat entry pointing at itself, a later position or outside the request is refused with `search.bad_spec`.
- A repeat pattern longer than the positions is refused with `search.bad_spec`.
- Exact checking stops after a fixed node budget; a request not decided within it is reported as `undecided`, and no set is
  claimed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The conflict report checks the request exactly (every position, every candidate pitch) and, when it is
  infeasible, shrinks the set of active constraints one at a time in the fixed order range, max_leap, end_pitch,
  chord_tones_strong_beats, repeat_pattern: a constraint is dropped from the set when the request stays infeasible with it
  loosened (and the already-dropped ones loosened); the rest is the minimal conflict set.
- **FR-002**: Loosened forms: range = every scale pitch 0..127; max_leap = 127; end_pitch = any; chord tones = off;
  repeat pattern = none.
- **FR-003**: The repeat pattern gives for each position -1 (free) or an earlier position; the solver keeps only lines where
  marked positions equal their source; ties merge a position repeating the position just before it into that note.
- **FR-004**: The MG-036 refusal `search.infeasible` adds "; minimal conflict: <names>" or "; a line exists, widen the
  beam" when the exact check finds a line.
- **FR-005**: With no pattern and ties off, every generated note is byte-identical to MG-036 for the same seed; only refusal
  messages gain text.
- **FR-006**: Qt-free, offline, deterministic.

### Key Entities

- **Conflict report**: status feasible | infeasible | undecided, minimal conflict names.
- **Repeat pattern**: per-position source index or -1; ties flag.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: backlog.r8_014.ac01..ac03 pass; MG-036 tests pass unchanged.
- **SC-002**: Planted faults: with the MG-036 behaviour restored (no report, pattern ignored, old message) each ac test fails.
- **SC-003**: 0 USD, no network.

## Assumptions

- The repeat pattern is a library option of the MG-036 request; MGL syntax for it is out of scope.
- The exact check budget is 200,000 nodes, the MG-222 forward-checking ceiling.
