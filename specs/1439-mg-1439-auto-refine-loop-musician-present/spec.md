# Feature Specification: Rank candidates toward a drawn per-bar tension curve (MG-1439)

**Feature Branch**: `feat/g-brief-critique`

**Created**: 2026-12-20

**Status**: Draft

**Input**: User description: "MG-1439 auto refine loop, musician: present. AC-1: Rank candidates by the distance between their per-bar tonal tension (MG-262 tonalTensionCurve) and the drawn curve. Report the per-bar correlation between tension and note density across the ranked candidates as a descriptive number, labelled 'not a quality measure'. Claim no musical improvement." Source CAP-0126 (R-IDEA-41679: "a person cannot sketch rise-and-fall over 32 bars"; fail when the curve is drawn but the ranking is unchanged).

## Clarifications

### Session 2026-12-20

Autonomous run: each answer is a documented default.

- Q: Does the curve align with bar 1 of each candidate, or with a chosen start bar? → A: Bar 1; the curve's first value is bar 1 of every candidate (a start option is not needed for the AC).
- Q: How are distance and correlation printed? → A: As JSON numbers rounded to 4 decimals (schema midigenesis.tension_rank/1), so tests compare exact text.
- Q: Is the ranking also offered over MCP or in the studio? → A: No; the CLI command and the core function only. Other surfaces are later presentation work.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Rank my candidates toward the tension shape I drew (Priority: P1)

A musician has several candidate versions of a passage and a tension shape in mind: low for four bars, rising to a peak in bar 7, falling back. They give that shape as one value per bar (0 to 1) and the candidate files. The system measures each candidate's per-bar tonal tension, ranks the candidates from the closest to the drawn curve to the farthest, and shows the distance of each. A different drawn curve gives a different ranking when the candidates differ.

**Independent Test**: Two planted candidates, one with tension rising over the bars and one falling: a rising drawn curve ranks the rising candidate first, a falling curve ranks the falling candidate first.

**Acceptance Scenarios**:

1. **Given** candidates R (tension rising) and F (tension falling) and the drawn curve 0.1, 0.3, 0.6, 0.9, **When** the musician runs `midigenesis tension-rank --curve 0.1,0.3,0.6,0.9 R.mid F.mid`, **Then** R is rank 1 and F rank 2, each with its distance and its per-bar tension.
2. **Given** the same candidates and the drawn curve 0.9, 0.6, 0.3, 0.1, **When** it runs, **Then** F is rank 1: the ranking follows the drawn curve.
3. **Given** any ranking, **Then** the report also gives, for each candidate and pooled over all ranked candidates, the per-bar correlation between tension and note density, labelled "not a quality measure", and a note that the ranking claims no musical improvement.

### Edge Cases

- A bar of the curve where a candidate has no pitched notes has no tension: it is left out of that candidate's distance and counted in `bars_unmeasured`; a candidate with no measured bar is listed unranked at the end with the reason.
- Two candidates at the same distance keep their input order (stable ranking).
- A curve value outside 0..1, a non-number, an empty curve or more than 512 values is refused (usage error, exit 2); fewer than 1 or more than 32 candidates are refused.
- A candidate shorter than the curve: the missing bars count as unmeasured.
- A correlation with fewer than 3 bars or with no variation in tension or density is "undefined", never a number.
- An unreadable or invalid candidate file is refused (exit 3 or 4), naming the file.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST take a drawn curve (one value 0..1 per bar, bar 1 first) and 1..32 candidate songs (MIDI or project files) and rank the candidates by distance to the curve, closest first.
- **FR-002**: The distance MUST be the mean absolute difference between the drawn value and the candidate's per-bar tonal tension (the existing MG-262 measure) over the bars where both exist; the bars used and the bars unmeasured MUST be reported.
- **FR-003**: The report MUST list, per candidate, its rank, file name, distance, bars used, bars unmeasured and per-bar tension.
- **FR-004**: The report MUST give the per-bar Pearson correlation between tension and note density (note onsets per bar) for each candidate and pooled over all ranked candidates' measured bars, each labelled "not a quality measure", or "undefined" when it cannot be computed (fewer than 3 bars or no variation).
- **FR-005**: The report MUST state that the ranking is a distance to the drawn curve and claims no musical improvement; no score, metric or CHART value changes.
- **FR-006**: Changing the drawn curve MUST be able to change the ranking (the ranking depends only on the curve and the candidates' measured tension).
- **FR-007**: The command MUST be offline and read-only: it writes nothing and contacts no model.
- **FR-008**: Bad input MUST be refused with exit 2 (usage: curve, candidate count), 3 (unreadable file) or 4 (invalid file), naming the cause.

### Key Entities

- **Drawn curve**: list of per-bar target values 0..1.
- **Candidate row**: rank (or unranked with reason), file, distance, bars used, bars unmeasured, per-bar tension, tension-density correlation.
- **Pooled correlation**: one correlation over all ranked candidates' measured bars.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the planted pair, the rising curve ranks the rising candidate first and the falling curve ranks the falling candidate first (the ranking changes with the curve) (AC-1, CAP-0126 fail condition).
- **SC-002**: Every report carries the tension-density correlation for each candidate and pooled, each labelled "not a quality measure" (AC-1).
- **SC-003**: The report contains no claim of musical improvement: its note says the ranking claims none.

## Assumptions

- "Drawn curve" is given as numbers per bar; drawing it with a pointer in the studio is a later presentation step and out of scope here.
- Candidates are separate files the musician already has (for example the outputs of the auto loop exported per run); the autonomous loop itself is unchanged.
- Note density is note onsets per bar (all tracks), matching the energy measure's onset count.
