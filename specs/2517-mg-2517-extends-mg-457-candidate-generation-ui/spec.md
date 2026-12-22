# Feature Specification: MG-2517 Extends MG-457 Candidate generation UI

**Feature Branch**: `feat/r7-g110-studio-window` (spec folder `2517-mg-2517-extends-mg-457-candidate-generation-ui`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2517, rule-8 addition to the passed MG-457 (source R8-244, CX015-0396). AC-1: group
critique label shared fact @ critique-round-record [extension]. Test backlog.r8_244.ac01 [fail: planted: MG-457
behaviour reverted to its passed state, so this ask fails]. Full review: not covered."

**Dependency and data ownership**: Extends the passed MG-457 (a task's candidates listed for the person) with the
critique-round records of the passed MG-374 durable critique loop (one record per evaluated round; one candidate per
kept round). The records and their stored form stay as they are; this feature only reads them.

## Clarifications

### Session 2026-12-22

Autonomous run (group agent rules): documented reversible defaults, not owner approvals.

- Q: Do the measured values (value, typical, deviation) take part in the shared fact? → A: No; they change as the song
  is revised, so rounds attacking the same slice of the same metric would split. The fact is metric, slice kind, track,
  first bar and bar count; the label shows the first round's measured value and typical value as context.
- Q: Do rounds of different loops share a group? → A: No; the grouping works on one loop's records (the caller passes
  one loop), so a group never mixes loops.
- Q: Is there a new command or screen in this feature? → A: No; the shared rule and its test only (no new command,
  tool or window, so no interface-index, keyboard or Alt-letter change). A later id may show it in a list.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Candidates that answer the same critique fact are grouped under one label (Priority: P1)

A musician runs a critique loop on a task. Several rounds may target the same cited fact (for example "note density of
the Bass track, bars 5-8, 0.92 against a typical 0.40"). Today each round's candidate is listed on its own, so the
musician cannot tell which candidates are attempts at the same problem. With this feature, the rounds of a loop are
grouped by the fact they share, and each group has one label in words: the fact, how many rounds targeted it, how many
were kept, and the candidate branch of each kept round.

**Why this priority**: AC-1, the only acceptance item.

**Independent Test**: backlog.r8_244.ac01, and backlog.r8_244.ac01_planted (the passed MG-457 state, every round its
own unlabelled row, must be caught).

**Acceptance Scenarios**:

1. **Given** a loop of 4 rounds where rounds 1 and 3 cite the same fact (same metric, slice kind, track, first bar and
   bar count) and round 1 was kept, **When** the rounds are grouped, **Then** there are 3 groups; the first names the
   fact, says "2 rounds, 1 kept" and names round 1's candidate branch.
2. **Given** two rounds citing the same metric on different bars, **When** grouped, **Then** they are in different
   groups.
3. **Given** a group whose rounds were all rolled back, **When** labelled, **Then** the label says "0 kept" and names no
   candidate.
4. **Given** the passed state (no grouping), **When** the same oracle reads it, **Then** the planted test reports that
   the shared fact is not labelled.

### Edge Cases

- No rounds: no groups.
- A bar or track slice of the same metric on the same bars are different facts (the slice kind and track are part of
  the fact).
- Groups keep the order of their first round; inside a group, rounds keep their round order.
- A kept round without a stored candidate (record from before MG-374 stored one) is counted as kept and named
  "candidate not stored".

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The rounds of one loop MUST be grouped by the fact they cite: metric, slice kind, track, first bar and bar
  count; two rounds share a group exactly when all five are equal.
- **FR-002**: Each group MUST have one label naming the fact in words (metric, the track when the slice is a track,
  the bars, the first round's measured and typical value), the round numbers, how many rounds and how many were kept, and the candidate branch of each kept round.
- **FR-003**: Groups MUST be in the order of their first round; the result MUST be the same for the same records.
- **FR-004**: The grouping MUST read stored records only: nothing recomputed, no provider, no change to the song, the
  records or their stored form.
- **FR-005**: The planted passed state (one unlabelled row per round) MUST be caught by the test oracle.

### Key Entities

- **Critique round record** (MG-374): loop, round, kept, cited fact, candidate branch of a kept round.
- **Critique fact group**: the shared fact, its rounds, kept count, candidate branches, label.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the 4-round fixture, 3 of 3 groups are formed and labelled as in scenario 1.
- **SC-002**: 0 groups mix different facts across the fixture set (different bars, slice kinds, tracks).
- **SC-003**: The planted passed state is caught (1 of 1).

## Assumptions

- The candidate list of MG-457 shows these labels where a host has critique records; this feature delivers the shared
  rule and its test, used by any list (studio, command line) without a window toolkit.
- Existing goldens and stored records are unchanged.
