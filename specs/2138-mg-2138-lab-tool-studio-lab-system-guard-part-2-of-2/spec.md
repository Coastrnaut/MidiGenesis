# Feature Specification: Four guards on lab candidates

**Feature Branch**: `feat/g-lab-3`

**Created**: 2026-12-21

**Status**: Draft

**Input**: MG-2138 (ledger AC-1 to AC-4): each rank resolves to one validated candidate and stale ranks are flagged;
identical fingerprints across seeds are evaluated once and listed once; a warning is shown when target bands do not separate
the candidates; a warning is shown when the sampled values leave the factor of the hypothesis unvaried.

## Clarifications

### Session 2026-12-21

Answered with documented, reversible defaults (no owner question needed).

- Q: Which rank is resolved? → A: A rank in a saved result of `studio lab rank`. The person gives that result and the same
  pool again.
- Q: What makes a rank stale? → A: The candidate's song file changed (another sha256), its compile seed changed, the candidate
  left the pool, or it no longer compiles.
- Q: Does the normal output of `lab rank` change? → A: No. Resolving is a separate option, so saved outputs stay the same.
- Q: Which ranker is given with a saved result? → A: The one that made it; the option stays required. Another one is refused,
  because its ranks would mean something else.
- Q: What is "identical across seeds" in a lab cycle? → A: Two valid candidates with the same strategy, role and parameter
  values, different seeds and the same fingerprint of the notes. The seed had no effect.
- Q: Does a skipped duplicate use up the budget? → A: Yes. It must be generated before its fingerprint is known. This keeps
  the enumeration and the ids of the other candidates as they were.
- Q: May a review still name a skipped duplicate? → A: Yes. The id leads to the candidate that stands for it, so older
  reviews stay readable.
- Q: When does a band not separate the candidates? → A: When two or more valid candidates have a known value for it and all
  get the same score against the band, for example all inside it. The band then has no influence on the order.
- Q: How does the lab know the factor of a hypothesis, which is free text? → A: The brief may name it: `factor`, the name of
  one strategy parameter. A brief without it gives no such warning, because nothing was stated that could be checked.
- Q: When is the factor unvaried? → A: When no strategy of the cycle has valid candidates with two or more different values of it.
  Different values in different strategies do not count, because the strategy changed too.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A rank leads to the song it was given to (Priority: P1)

A researcher returns to a saved ranking and wants the song behind rank 2. Meanwhile somebody edited a file of the pool.

**Why this priority**: taking the wrong song from a ranking makes every later step wrong.

**Independent Test**: rank a pool, change one song, resolve the saved result against the pool.

**Acceptance Scenarios**:

1. **Given** a saved result and an unchanged pool, **When** its ranks are resolved, **Then** every rank gives exactly one
   candidate with its file, seed and sha256, and all are marked current.
2. **Given** one changed, one removed and one no longer compiling song, **When** the ranks are resolved, **Then** exactly these
   three ranks are marked stale, each with its reason, and no song is offered for them.
3. **Given** a result in which one candidate has two ranks, or a rank names a candidate that its pool list does not hold,
   **When** it is resolved, **Then** the result is refused.

### User Story 2 - A seed without effect is listed once (Priority: P1)

A lab cycle runs a strategy with four seeds and the notes are the same each time.

**Why this priority**: duplicates fill the ranking and look like independent support.

**Independent Test**: run a cycle with a strategy that ignores its seed.

**Acceptance Scenarios**:

1. **Given** candidates that differ only in the seed and have one fingerprint, **When** the cycle runs, **Then** the first is
   measured, ranked and listed, and it names the other seeds; the others are only counted.
2. **Given** the id of a skipped duplicate in a review, **When** the review is read, **Then** the listed candidate is used.

### User Story 3 - The lab says when it cannot answer its question (Priority: P2)

**Why this priority**: a cycle can look successful although its setup could not tell the candidates apart.

**Independent Test**: one cycle with a band that covers everything, one with a factor that never changes.

**Acceptance Scenarios**:

1. **Given** a band that gives every valid candidate the same score, **When** the cycle runs, **Then** the report shows a
   warning that names the metric and the band.
2. **Given** a brief that names a factor and samples that leave it at one value per strategy, **When** the cycle runs,
   **Then** the report shows a warning that names the factor.
3. **Given** bands that separate and a varied factor, **When** the cycle runs, **Then** neither warning is shown.

### Edge Cases

- One valid candidate only: no band warning, there is nothing to separate.
- A metric with no known value: no band warning; the unknown value is already shown.
- A factor that no strategy of the cycle has: the warning says so.
- The same notes from different parameter values are not merged; the dead-zone entry (MG-2132) reports them.
- Refused, invalid and unstable candidates are never merged.
- A saved result that is not a `lab rank` result, or is over 64 MiB, is refused.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio lab rank --resolve FILE` with the pool options MUST return one row per rank of the saved result: rank,
  candidate id, state `current` or `stale`, and for a current one the file, seed and sha256.
- **FR-002**: A stale row MUST give one reason: `song_changed`, `seed_changed`, `not_in_pool` or `does_not_compile`. The
  answer MUST count the stale rows.
- **FR-003**: A saved result with a repeated candidate, a rank without a candidate in its pool list, or no ranking MUST be
  refused with a validation error and no rows.
- **FR-004**: Without `--resolve` the output of `lab rank` MUST NOT change. `--resolve` with
  another `--ranker` than the saved result has MUST be refused.
- **FR-005**: In a lab cycle a valid candidate that differs from an earlier valid one only in its seed, and has the same
  fingerprint, MUST NOT be measured, ranked, shortlisted or listed. The earlier one MUST list the skipped seeds, and the
  counts MUST hold the number skipped.
- **FR-006**: Ids of the remaining candidates MUST NOT change, and the id of a skipped one MUST lead to the listed one.
- **FR-007**: A band that gives two or more valid candidates with known values all the same score MUST give a warning in the
  data report and in the readable report.
- **FR-008**: A brief MAY name a `factor`. When no strategy has valid candidates with two different values of it, both reports MUST
  show a warning.
- **FR-009**: No strategy, song output, preset or promotion changes. Only lab reports with skipped duplicates or a warning
  are recorded again. Everything stays offline.

### Key Entities

- **Resolved rank**: rank, candidate id, state, reason or song reference.
- **Skipped duplicate**: id and seed, attached to the listed candidate.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the ranks of an unchanged pool resolve to one candidate; 3 of 3 planted changes are marked stale.
- **SC-002**: In all recorded lab cycles, 0 pairs of listed valid candidates differ only in the seed with one fingerprint.
- **SC-003**: Both warnings appear in 100% of the planted cases and in 0 of the control cases.
- **SC-004**: The promoted presets and every generated note stay the same.

## Assumptions

- The recorded lab reports are development records that the lab checks regenerate; they are not music, MIDI or profile
  references.

## Dependencies

None open. Builds on the lab cycle (MG-255, MG-2132) and `lab rank` (MG-1551). Offline; no provider call.
