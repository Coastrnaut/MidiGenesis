# Feature Specification: Located repair and resample strategies for the loop

**Feature Branch**: `feat/mg-682-735-mgl-quality`

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-682 (R6-037). Located repair and resample strategies for the loop. Scope: two revision strategies at matched evaluation budget with a configurable round limit, used by the R6-091 loop and compared in E29 (E21 merged there as ablation R): located repair (re-realise only the located track, section or bar range with a new seed and re-check) and resample (re-realise the whole song with a new seed); per-round constraint satisfaction is recorded. Self-critique is removed with E21. Who: experiment runners (E29), the autonomous loop controller (MG-758), maintainers. Acceptance: both strategies run at the same evaluation budget on scripted failed-constraint cases and record per-round curves; located repair changes nothing outside the located span (hash check); every candidate passes the MG-674 brief re-check gate before it can be accepted; `ctest --preset windows-msvc-release -R "^(core\.r6_revision_arms)"` passes. Failure that must be detectable: a located repair that changes a note outside its span, or two strategies compared at different budgets."

**Ledger scope**: Two revision strategies (arms) at matched budget with a configurable round limit: located repair and resample; per-round constraint satisfaction recorded; located repair changes nothing outside its span (hash check). Acceptance: `ctest --preset windows-msvc-release -R "^(core\.r6_revision_arms)"` passes. Predecessor MG-674 (brief re-check gate).

## Clarifications

### Session 2026-12-06

- Q: What round limit applies, and who decides when to stop? → A: The round limit is configurable 1..8 and recorded in every arm record; the loop's stop rules (MG-758 and later) decide when to stop; for comparisons stop-on-satisfied is off so both arms spend the full budget (FR-001, FR-004).
- Q: Does this feature contact a provider? → A: No. The arms re-realise with the offline engines only; zero outbound connections, 0 USD (FR-008).
- Q: What does one evaluation mean for the matched budget? → A: One realisation plus one check (constraint, re-check gate and, for located repair, the span hash); a refused round still counts (FR-004, Edge Cases).
- Q: Is self-critique a third arm? → A: No. Self-critique was removed with E21: without a model it has no content (FR-008).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Both strategies revise a failed constraint at the same budget (Priority: P1)

An experiment runner (E29) or the loop controller (MG-758) starts from a realised song that fails a located constraint (a track in a bar range breaks a pitch bound or a note-count range). It runs either strategy with the same round limit: located repair re-realises only the located track and bar range with a new seed each round; resample re-realises the whole song with a new seed each round. Each round is one evaluation (one realisation plus one check); both strategies spend exactly the same number of evaluations. Every round records whether the constraint is satisfied and how far it is from satisfied, so the two arms can be compared as curves.

**Why this priority**: E29 compares the arms; a comparison at different budgets is meaningless.

**Independent Test**: Run both arms on each scripted failed-constraint case with the same round limit and compare the evaluation counts and the curves.

**Acceptance Scenarios**:

1. **Given** a scripted case whose seed-1 realisation fails its constraint, **When** both arms run with round limit N and stop-on-satisfied off, **Then** each arm records exactly N rounds and N evaluations.
2. **Given** the same case and options, **When** an arm runs twice, **Then** the two records are identical (deterministic seeds: round r uses seed base + r).
3. **Given** a round limit outside 1..8, **When** an arm is asked to run, **Then** it is refused with a reason and nothing runs.
4. **Given** stop-on-satisfied on, **When** an arm reaches a satisfied constraint, **Then** it stops and the record says so; the budget for comparison is the round limit, and the unused rounds are reported, never hidden.
5. **Given** two arm records with different budgets, **When** they are compared, **Then** the comparison is refused as a budget mismatch.

---

### User Story 2 - Located repair never touches anything outside its span (Priority: P1)

A maintainer needs proof that located repair is local: every note of every other track, and every note of the located track outside the located bar range, is identical before and after each round.

**Why this priority**: the located repair arm is only a different strategy if it is really local; a leak is the detectable failure.

**Independent Test**: Hash the notes outside the span before and after each located-repair round; a planted repair that changes one note outside the span is caught.

**Acceptance Scenarios**:

1. **Given** any located-repair round, **When** it is recorded, **Then** the hash of all notes outside the located span is the same before and after, and the round says so.
2. **Given** a planted leaking repair (test only: it moves one note of another track), **When** the check runs, **Then** the round is refused as a span leak and its candidate is not accepted.

---

### User Story 3 - No candidate breaks a satisfied brief constraint (Priority: P2)

Every candidate of either arm passes the MG-674 brief re-check gate (tempo, metre, key, length, sections satisfied before must stay satisfied) before it can be accepted as the current best.

**Why this priority**: the loop must not trade a located fix for a broken brief.

**Independent Test**: With a brief that the song satisfies, every accepted candidate has a kept re-check; a brief whose fields a candidate breaks refuses that candidate.

**Acceptance Scenarios**:

1. **Given** a brief the song satisfies, **When** an arm runs, **Then** every round records the re-check result and every accepted candidate kept every satisfied field.
2. **Given** a candidate that breaks a satisfied field (planted in a test), **When** it is checked, **Then** it is refused, counted as an evaluation, and the current best is unchanged.

### Edge Cases

- The located track does not play in the located bars or has no engine: located repair is refused before any round (reason recorded); resample still runs.
- A round's realisation is refused (engine or compile error): the round counts as an evaluation, records the refusal and keeps the current best.
- The constraint is already satisfied at the start: both arms record round 0 as satisfied and run no round when stop-on-satisfied is on.
- Locked tracks: located repair of a locked track is refused (the transaction refuses it); resample keeps locked tracks as the compiler does.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST offer two revision arms, `located_repair` and `resample`, with the same options: round limit (1..8), seed base, stop-on-satisfied (default off for comparisons), optional brief for the re-check.
- **FR-002**: A located constraint MUST name a track, a bar range and one check: `max_pitch` (no note above a pitch), `min_pitch` (no note below a pitch) or `note_count` (number of note onsets in the range within lo..hi); its distance is the number of offending notes (pitch checks) or the distance to the range (count check); satisfied means distance 0.
- **FR-003**: Located repair MUST re-realise only the located track in the located bar range with seed base + round (the MGL transaction `regenerate_phrase`); resample MUST re-realise the whole song with seed base + round.
- **FR-004**: Each round MUST count as exactly one evaluation; an arm record MUST carry its budget (round limit), rounds run, evaluations used and, per round, seed, distance, satisfied, accepted, re-check result and (located repair) the outside-span hash before and after.
- **FR-005**: The current best MUST change only when a candidate lowers the distance, passes the re-check gate and (located repair) keeps the outside-span hash; ties keep the earlier best.
- **FR-006**: Comparing two arm records MUST refuse records with different budgets or different cases.
- **FR-007**: A located-repair round whose outside-span hash changes MUST be refused as a span leak.
- **FR-008**: The arms MUST be offline and deterministic (no provider, 0 USD), live in the Qt-free core and change no compiler, engine or transaction behaviour; self-critique is not an arm; committed evidence holds only fixture data (no credentials, user paths or private data).

### Key Entities

- **LocatedConstraint**: track, bar range, check kind, bound(s).
- **ArmOptions**: round limit, seed base, stop-on-satisfied, brief.
- **ArmRound**: index, seed, distance, satisfied, accepted, refusal reason, re-check, hashes.
- **ArmRecord**: arm, case id, budget, rounds, evaluations, initial and final distance, curve.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On every scripted failed-constraint case both arms use exactly the same number of evaluations (the round limit) and record one curve point per round.
- **SC-002**: 100% of located-repair rounds keep the outside-span hash; a planted leak is caught in 1 of 1 runs.
- **SC-003**: 100% of accepted candidates pass the brief re-check; a planted breaking candidate is refused.
- **SC-004**: Two runs with the same options give identical records.

## Assumptions

- Scripted cases are R6-004 songs (tests/fixtures/r6/main/songs) with a constraint chosen so that the seed-1 realisation fails it; they live in the test.
- One evaluation = one realisation + one check; the brief re-check is part of the check and adds no evaluation.
- The R6-091 loop (MG-758) picks the arm; this feature supplies the arms and their records, not the loop.
