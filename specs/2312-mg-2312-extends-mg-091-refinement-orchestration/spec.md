# Feature Specification: Refinement trace and rule contracts (MG-2312)

**Feature Branch**: `feat/r7-g136-roles`
**Created**: 2026-12-22
**Status**: Draft
**Extends**: MG-091 Refinement orchestration (passed). Ledger AC-1: "trace refinement applied note delta @
refinement-trace" (test `backlog.r8_039.ac01`). AC-2: "Generate, verify against rules, repair (rule contracts with
counterexamples)" (test `backlog.r8_039.ac02`).

## Input terms

- **Refinement run**: the MG-091 evolutionary loop: generate a batch, then for each generation select, cross over,
  mutate, score, and stop by generations, stagnation, budget or cancellation.
- **Best**: the highest-scoring candidate so far.
- **Note delta**: the notes added, removed and changed between two songs, matched by stable note id.
- **Rule contract**: a named rule with a plain statement, a check that lists counterexamples, and an optional repair.
- **Counterexample**: one place where a song breaks a rule: bar, track, note id and what is wrong.

## Clarifications

### Session 2026-12-22

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals.

- Q: How is a song that still breaks a rule "kept out of selection"? → A: It keeps its notes but gets the lowest possible score, so it is chosen as a parent only when there are fewer passing songs than selection places, and never as best while a passing song exists; its lineage ends with "rejected by rule <id>".
- Q: Does the first batch count as a trace entry? → A: No. The trace starts after the first batch: an entry is written only when a later generation replaces the best.
- Q: Which songs are verified? → A: Every song the run scores: each song of the first batch and each child, once, after crossover and mutation and before scoring.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See what each improvement actually changed (Priority: P1)

After a refinement run, the person (or the role that ran it) reads the trace: each time the best song changed, which
candidate replaced which, by which operations, how many notes were added, removed and changed on each track, and the
score before and after.

**Why this priority**: AC-1.

**Independent Test**: a seeded run on a small song whose score rewards a property mutation can reach; the trace entries
are compared with an independent diff of each pair of consecutive bests.

**Acceptance Scenarios**:

1. **Given** a run whose best changes k times, **When** it ends, **Then** the trace has k entries in generation order.
2. **Given** a trace entry, **When** read, **Then** its added, removed and changed counts (in total and per track) equal
   an independent note diff of the previous best and the new best, and its operations equal the new best's lineage.
3. **Given** the same request and seed with and without reading the trace, **When** run, **Then** best id, scores per
   generation and stop reason are identical (the trace uses no random draws).
4. **Given** a run that never improves, **When** it ends, **Then** the trace is empty and the report says it did not
   improve.

---

### User Story 2 - Keep refined songs inside stated rules (Priority: P1)

The person gives rule contracts, for example "no note above C6" with a repair that moves offending notes down an octave,
and "no bar without a bass note" without a repair. Every generated song is checked; a song that breaks a rule is
repaired and checked again; a song that still breaks a rule never becomes the best while a song that passes exists, and
the first counterexample is logged.

**Why this priority**: AC-2.

**Independent Test**: a seeded run with one repairable and one unrepairable rule; the counts of verified, repaired and
rejected songs and the logged counterexamples are compared with the rules applied independently.

**Acceptance Scenarios**:

1. **Given** rules, **When** the run generates songs (first batch and children), **Then** every song is verified once,
   and the report counts verified, repaired and rejected songs.
2. **Given** a song that breaks a repairable rule, **When** it is repaired and passes, **Then** it takes part in
   selection with its repaired notes and its lineage names the repair.
3. **Given** a song that still breaks a rule after repair, **When** selection runs, **Then** it is never chosen as best
   while a passing song exists, and its first counterexample ("rule <id>: bar N, track T, note K: <what>") is logged.
4. **Given** no rules, **When** the run executes, **Then** it is identical to MG-091 (same best, scores, stop reason and
   lineage log).
5. **Given** the final best breaks a rule (every song failed), **When** the run ends, **Then** the report says the best
   does not pass the rules.

---

### Edge Cases

- A repair that changes nothing counts as a failed repair.
- A repair runs once per song; there is no loop of repairs.
- Rules run in the order given; the first failing rule's first counterexample is logged.
- Crossover renumbers notes, so a crossover child's delta is mostly additions and removals; the trace reports it as it is.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The run report MUST carry one trace entry each time the best changes, with generation, previous and new
  best ids, the new best's operations, the note delta (added, removed, changed; total and per track) and the score
  before and after.
- **FR-002**: The note delta MUST match notes by stable id: same id with different content is changed, an id only in the
  new best is added, an id only in the previous best is removed.
- **FR-003**: Building the trace MUST NOT change the run: no random draws, no change to scores, selection or stopping.
- **FR-004**: A run MAY take rule contracts (id, statement, check, optional repair).
- **FR-005**: With rules, every generated song MUST be checked; a failing song is repaired once (when a repair exists)
  and checked again.
- **FR-006**: A song that still fails MUST get the lowest score (never best while a passing song exists; a parent only
  when passing songs do not fill the selection), and its first counterexample MUST be logged in the run's lineage log.
- **FR-007**: The report MUST count verified, repaired and rejected songs, and say whether the final best passes.
- **FR-008**: Without rules, the run MUST be identical to MG-091.
- **FR-009**: No provider call, metric or network; locked notes stay as MG-089 leaves them (repairs are the caller's
  rules and are applied to the candidate only).

### Key Entities

- **Trace entry**: generation, from, to, operations, added, removed, changed, per-track counts, score before, after.
- **Rule contract**: id, statement, check (counterexamples), repair (optional).
- **Counterexample**: bar, track, note id, what is wrong.

## Success Criteria *(mandatory)*

- **SC-001**: In the fixture run, every trace entry's counts equal the independent diff (all entries).
- **SC-002**: The seeded run gives the same best id, scores and stop reason with the trace on record as MG-091 did.
- **SC-003**: With rules, 0 rejected songs become best while a passing one exists; the counts equal an independent
  recount.
- **SC-004**: A planted trace that counts the delta against the first song instead of the previous best, and a planted
  run that ignores the rules, are both caught.

## Assumptions

- No command-line or musical-tool surface runs this loop with rules today (the evolve.refine tool uses MG-280 local
  refinement); exposing rules and the trace there is proposed as a split.
- Rules are supplied by the caller in code; a library of named musical rules is not part of this feature.
