# Feature Specification: Orchestrator chooses a voiced-pair texture; candidate ranking asserted (MG-2374)

**Feature Branch**: `feat/r7-g135-roles`
**Created**: 2026-12-22
**Status**: Draft
**Extends**: MG-211 orchestrator role (passed). Ledger AC-1: "choose texture style voiced pair @ plan.texture"; AC-2:
"Ranking by separation and centrality is not asserted (no ordering check on candidates)".

## Input terms

- **Texture style**: an optional choice in an orchestrator request that says what shape the re-textured part must have.
  The empty style is the old behaviour. This feature adds one style, `voiced_pair`.
- **Voiced pair**: a part in the requested section where every onset has exactly two notes, 3 to 12 semitones apart (a
  third up to an octave), and never more than two notes sound at once.
- **Candidate**: one re-textured part the orchestrator proposes (a strategy and seed written to the plan as the track's
  engine for the section, checked on a private copy).
- **Separation**: distance of the candidate's median pitch from the median of the other foreground tracks in the section,
  divided by 12 and capped at 1 (1 when there is no other foreground track).
- **Centrality**: 1 minus the distance of the candidate's median from the centre of the instrument range divided by half
  the range, clamped to 0..1.
- **Score**: half separation plus half centrality, rounded to 4 decimals.

## Clarifications

### Session 2026-12-22

- Q: Is the chosen texture style itself stored in the plan? → A: No; the plan records the chosen strategy as the track's engine (the existing change), and the style lives only in the request and the candidate rationale, so stored plans replay unchanged.
- Q: Do both notes of a pair count for the candidate's median, separation and centrality? → A: Yes; the score uses every note of the section part, as before.
- Q: When does an onset count as two notes? → A: Notes are grouped by exact start tick; a group must have exactly two notes 3..12 semitones apart, and the sounding count at every onset must not exceed two.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Ask for a voiced-pair texture (Priority: P1)

A musician asks the orchestrator to re-texture the strings in section B as a voiced pair. Every candidate it returns is a
voiced pair; parts that are not are dropped with a named reason, and the chosen strategy is what the plan's track engine
becomes when the candidate is accepted.

**Why this priority**: this is AC-1.

**Independent Test**: the orchestrator fixture (lead, strings, bass, drums; sections A and B) with a voiced-pair request for
the strings in B.

**Acceptance Scenarios**:

1. **Given** a voiced-pair request, **When** the orchestrator proposes, **Then** at least one candidate is returned and
   every candidate's section notes are a voiced pair.
2. **Given** a strategy whose part is not a voiced pair, **When** it is tried, **Then** it is listed in the dropped list
   with the reason "not a voiced pair".
3. **Given** the request has no explicit strategy list, **When** proposing, **Then** the orchestrator tries every
   compatible strategy at least twice (two seeds) before giving up, and still at most 8 candidates.
4. **Given** a candidate, **When** its change is applied to a copy, **Then** the track's notes in the section equal the
   candidate's notes and the plan's engine for the track is the candidate's strategy.
5. **Given** an unknown style, **When** requested, **Then** it is refused with `orch.orc.bad_request`.
6. **Given** a voiced-pair request for an instrument that plays one note at a time, **When** requested, **Then** it is
   refused with `orch.orc.bad_request` naming the instrument.
7. **Given** no candidate is a voiced pair within the attempts, **When** proposing, **Then** the result is
   `orch.orc.infeasible` and the dropped list names why.

---

### User Story 2 - The empty style is the old route (Priority: P1)

**Acceptance Scenarios**:

1. **Given** the same request with no style, **When** proposing, **Then** the candidates (ids, strategies, seeds, notes,
   scores, rationale) and dropped list are identical to the passed behaviour.

---

### User Story 3 - Candidate ranking is asserted (Priority: P1)

**Acceptance Scenarios**:

1. **Given** any proposal, **When** the candidates are read, **Then** each candidate's separation and centrality equal
   the values recomputed from its notes, the instrument range and the foreground tracks, its score is half of each, and
   the candidates are in descending score order with ties in attempt order.

---

### User Story 4 - Wrong behaviour is rejected (Priority: P1)

**Acceptance Scenarios**:

1. **Given** planted behaviours (the style ignored, the passed MG-211 behaviour; a pair rule that accepts three-note
   chords; candidates ranked ascending; candidates ranked by separation only), **When** each is judged by the same oracle,
   **Then** each fails and the test prints which planted fault it caught.

### Edge Cases

- A rest-only section part is dropped as before ("no notes in the section").
- An explicit strategy list with a voiced-pair request is honoured as given (no extra strategies), with the same attempt
  rule.
- Two onsets a tick apart are two onsets; each must be a pair.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The orchestrator request MUST accept an optional texture style: empty (old route) or `voiced_pair`; anything
  else is refused with `orch.orc.bad_request`.
- **FR-002**: With `voiced_pair`, a candidate MUST be kept only when its section part is a voiced pair (Input terms); others
  are dropped with "not a voiced pair (texture voiced_pair)".
- **FR-003**: With `voiced_pair`, an instrument with a maximum of one simultaneous note MUST be refused.
- **FR-004**: With `voiced_pair`, the attempt budget MUST be the larger of 4 x candidates and 2 x the number of strategies;
  candidates still at most 8.
- **FR-005**: A kept voiced-pair candidate's rationale MUST say it is a voiced pair; all other checks (instrument, balance,
  doubling, distance) still apply.
- **FR-006**: With the empty style, output MUST be identical to before this feature.
- **FR-007**: Candidates MUST be ordered by score descending, ties in attempt order, with score, separation and centrality
  as defined in Input terms.
- **FR-008**: A test MUST pass on the product and reject the four planted behaviours of US4.

### Key Entities

- **Orchestrator request**: adds `texture` (empty or `voiced_pair`).

## Success Criteria *(mandatory)*

- **SC-001**: 100% of candidates of a voiced-pair request are voiced pairs, and at least one is returned on the fixture.
- **SC-002**: The empty-style proposal equals the passed behaviour on the fixture (same candidates, same dropped list).
- **SC-003**: 100% of candidates have recomputed separation, centrality and score equal to their stored values, in order.
- **SC-004**: All 4 planted behaviours are rejected.

## Assumptions

- The texture comes from the request; MGL plans gain no new keyword (the chosen strategy is written as the track engine,
  as before).
- Exposing the style through MCP tools, the CLI or the studio is a later split.
