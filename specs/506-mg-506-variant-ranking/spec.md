# Feature Specification: MG-506 Variant ranking

**Feature Branch**: `506-mg-506-variant-ranking`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-506 Variant ranking: Sort by user preferences, metrics and diversity without hiding unknowns. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Reproducible rank explanation; no forced auto-accept. Preserve existing functionality and approved Round 3 decisions."

**Dependency and data ownership**: Depends on MG-505 (revision request). Builds on stored candidates (MG-363), the
symbolic metric registry and its objective scale (MG-274), the person's choices (MG-504) and melodic-rhythmic
similarity (MG-270). With several alternatives of one part, the musician wants them ordered by what they care about
right now: measured properties ("more syncopation", "pitch range within 0.3-0.6"), their own recorded choices, and
optionally variety (so near-duplicates do not crowd the top). Each position comes with a plain explanation of the
numbers that put it there; values that cannot be measured are listed as unknown and never counted as zero. The order is
a view for the person: it writes nothing, approves nothing and promotes nothing - approval stays the person's explicit
action elsewhere (MG-454, MG-507).

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. No owner blocker found.

- Q: Is a ranking saved? → A: No. It is recomputed from stored records each time; the inputs fingerprint and deterministic tie-breaks make a repeat identical. The panel may remember the person's criteria later; not in scope.
- Q: How does variety work? → A: Maximal marginal relevance: position by position, the next candidate maximizes (1 - variety) x relevance - variety x its highest similarity (melodic-rhythmic fingerprint, MG-270) to the candidates already placed. Variety 0 is a plain sort by relevance.
- Q: How are the person's choices turned into a criterion value? → A: The local Bradley-Terry strength s of the active choices becomes 1 / (1 + e^-s), the chance of being preferred over an average candidate of this task; candidates never compared are unknown. The estimate's sufficiency label is shown and an "insufficient" estimate is still used only because the person chose it, labelled provisional.
- Q: What is the default for unknown values? → A: "Known criteria only" (relevance from known values, unknowns listed, known share shown); "unknown last" is the person's option. Candidates with no known criterion are always last.
- Q: What does "no forced auto-accept" mean here? → A: The ranking has no approve, promote or stage path at all and writes nothing; approval stays the person's separate action.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Order alternatives by what I chose (Priority: P1)

The musician picks two metric criteria with weights and presses Rank. The list shows each candidate's position, its
value per criterion, the known share of weight and a sentence explaining its place.

**Why this priority**: Core ranking with an explanation.

**Independent Test**: For a fixture of candidates with known metric values, the order and every criterion value equal an
independent calculation (objective scale, weighted mean of known values); every row has an explanation naming the
criteria and numbers.

### User Story 2 - Unknowns are visible, never zero (Priority: P1)

A candidate whose metric cannot be measured shows "unknown" for that criterion, its known share of weight, and is placed
using only its known criteria - or, if the musician chooses "unknown last", after all fully measured candidates. A
candidate with no measurable criterion is placed last and says why.

**Why this priority**: Acceptance wording - without hiding unknowns.

**Independent Test**: In a fixture with an unknown value, the unknown is listed in the row, the relevance uses known
weights only, and the "unknown last" option moves the candidate after the fully known ones.

### User Story 3 - Use my choices and variety (Priority: P2)

The musician adds "my choices" with a weight (their recorded MG-504 choices, with the estimate's sufficiency label) and
a variety setting; near-duplicates of a candidate already placed move down, and the explanation names the most similar
earlier position and the penalty.

**Why this priority**: Preferences and diversity in scope.

**Independent Test**: Preference values equal the local estimate of the recorded choices; with variety on, a candidate
identical in melody and rhythm to a higher one is penalized by exactly variety x similarity and the explanation says so.

### User Story 4 - Same inputs, same answer; nothing changes (Priority: P1)

Ranking the same candidates with the same criteria again - also after reopening the song - gives the same order,
explanations and inputs fingerprint. Ranking never approves, promotes or writes anything.

**Why this priority**: Acceptance - reproducible rank explanation; no forced auto-accept.

**Independent Test**: Two rankings and one after reopen are identical; the song's events, versions and branch heads are
unchanged and no decision exists afterwards.

### Edge Cases

- No candidates, more than 64, or one listed twice: refused.
- Candidates of different tasks: refused (rank one part at a time).
- No criterion chosen (no metric and no preference weight): refused.
- A metric that is not a registered symbolic metric, a weight of zero or less, variety outside 0..1, a bad target band: refused.
- No recorded choices: "my choices" is unknown for every candidate (never zero), label "no data".
- Read-only workspace: ranking works.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The person MUST be able to rank 1..64 stored candidates of one task (or all candidates of a task) by chosen criteria: metric objectives (metric, more / less / target band, weight > 0), their recorded choices (weight >= 0) and variety (0..1).
- **FR-002**: Each metric criterion value MUST be the registry's objective-scale value of the measured metric (0..1), unknown when the metric is unknown.
- **FR-003**: The choices criterion value MUST be the probability, under the local estimate of the person's active choices, of the candidate being preferred over an average candidate of the task; unknown when the candidate was never compared; the estimate's sufficiency and data label MUST be shown.
- **FR-004**: A candidate's relevance MUST be the weighted mean of its known criterion values; unknown values MUST NOT be counted as zero; each row MUST list its unknown criteria and the known share of weight; candidates with no known criterion MUST be placed after all others with that reason.
- **FR-005**: The person MUST be able to choose "unknown last", placing candidates with any unknown criterion after all fully measured ones.
- **FR-006**: With variety > 0, each next position MUST maximize (1 - variety) x relevance - variety x highest melodic-rhythmic similarity to a candidate already placed; unknown similarity MUST be named and give no penalty.
- **FR-007**: Ties MUST be broken deterministically (higher known share of weight, then the given order).
- **FR-008**: Every position MUST carry an explanation of the numbers that placed it (criteria, weights, values, known share, similarity and penalty, unknowns), and the ranking MUST carry a fingerprint of its inputs (candidates, criteria, choices used, metric schema); identical inputs MUST give identical order, explanations and fingerprint.
- **FR-009**: Ranking MUST write nothing and MUST NOT approve, promote or stage any candidate; the result states that it approves nothing.
- **FR-010**: A ranking panel MUST let the person choose criteria and weights, variety and unknown placement, rank, and read the explanations, keyboard operable with spoken names, with no approve action.

### Non-functional Requirements

- **NFR-001**: Core part has no Qt and no network; deterministic.
- **NFR-002**: Ranking 64 candidates of a 20-bar song completes within the targeted test's time limit (measured and printed).

### Non-goals

- Automatic acceptance or promotion; learning weights; cross-task or cross-song ranking; listening-based judgements.

### Key Entities

- **Ranking criteria**: metric objectives, preference weight, variety, unknown placement.
- **Ranked position**: candidate, criterion values, unknowns, known share, relevance, similarity, penalty, explanation.
- **Ranking**: positions, criteria, preference label, inputs fingerprint, note.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the fixture, 100% of criterion values and the order equal an independent calculation.
- **SC-002**: 0 unknown values are counted as numbers; 100% of rows list their unknown criteria.
- **SC-003**: Repeated rankings (also after reopen) are identical in 100% of runs.
- **SC-004**: Ranking writes 0 events, versions or decisions.
- **SC-005**: Every panel control is keyboard reachable with a spoken name; the panel has no approve or promote control.

## Assumptions

- The objective scale (MG-274), the preference model (MG-283) and the fingerprint similarity (MG-270) are reused unchanged; their tests remain the regression proof.
- The panel is standalone (undocked) until the shell hosts it.
