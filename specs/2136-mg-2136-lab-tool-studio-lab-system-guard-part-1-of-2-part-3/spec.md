# Feature Specification: Fuzzed plans against the validator's rules and locks

**Feature Branch**: `feat/g-lab-2`
**Created**: 2026-12-20
**Status**: Draft
**Input**: MG-2136 (lab tool, system: guard, part 3: MGL validator; source CAP-0511). AC-4: Fuzzed MGL plans are run
through the validator; no plan that breaks a rule or a lock is accepted, generated plans included. Test
backlog.cap_0511c.ac01_fuzz_plans_against_validator_locks [fail: The validator skips the lock check for generated plans.]

## Current state on main

The MG-726 grammar fuzz runs generated MGL sentences through parse, semantic preview, lint and compile without a base
song, so it never meets a lock. The lock checks of the validator (`checkPlan` over a base composition, shared by
`midigenesis mgl validate`, MCP `mgl.validate` and the studio check) are tested with hand-written plans only. No campaign
runs many plans, mutated and generated, against a locked song and checks each verdict against an independent reading
of the rules and locks.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - No fuzzed plan slips past a lock (Priority: P1)

A maintainer runs one seeded campaign: plans mutated from a base plan and plans from the grammar generator are each
checked by the validator over a base song that has a locked section, a locked track, a locked note and a locked chord.
Every plan the validator accepts is re-read by an independent check; an accepted plan that breaks a rule or a lock is a
finding, and the campaign must report none.

**Why this priority**: it is the acceptance criterion; a lock that a generated plan can cross makes every lock promise
void for agent-written plans.

**Independent Test**: run the campaign with the product validator (0 findings, at least one refusal for each lock kind
and at least one acceptance), then with a planted validator that skips the lock check for generated plans (findings > 0).

**Acceptance Scenarios**:

1. **Given** the locked base song and a seeded set of mutated plans (section resize, rename, removal and reorder,
   track removal, chord change, engine change, track added, unchanged) and grammar-generated plans, **When** each is
   checked by the validator over the base, **Then** no accepted plan breaks a rule or a lock (0 findings).
2. **Given** the same campaign, **Then** the validator refuses at least one plan for each lock kind (section, track,
   chord) and accepts at least one lock-preserving plan, so the campaign is not vacuous.
3. **Given** a validator that skips the lock check for generated plans (the planted fault), **When** the campaign runs,
   **Then** it reports at least one finding naming a generated plan.
4. **Given** the same seed twice, **Then** the case list (origin and SHA-256 of each plan) and the verdicts are identical.

### Edge Cases

- A plan that does not load (a grammar case with a parse error) is refused by the validator and is not a finding.
- A plan the validator refuses although the independent check finds no break is counted ("refused clean") and listed,
  not a finding: the guard is about acceptance.

## Clarifications

### Session 2026-12-20

- Q: What is "the validator"? → A: `checkPlan(text, base)`, the one validation behind `mgl validate`, MCP `mgl.validate`
  and the studio check, run over the locked base song.
- Q: What is the independent check of "breaks a lock"? → A: It reads the plan alone, never the validator's diagnostics:
  the plan is compiled without the base (strict, seed 1); it breaks a lock when a locked base section (label, start bar,
  bars) is not among its sections, a base track that is locked or holds locked notes has no track of the same name in
  the plan, or a locked base chord (start, duration, symbol) is not among its chords. "Breaks a rule" means the plan does
  not load or its semantic validation reports an error.
- Q: Where does the campaign live? → A: In the test program only (a test harness, no product API, CLI or MCP change);
  it reuses the MG-726 generator for the generated plans (valid cases at k = 1, at most 60) and a seeded line mutator for
  the base-plan mutations (240 plans). (Lead decision, reversible.)
- Q: How long may the campaign run? → A: Under 120 s in a Release build on the record machine, inside a 900 s test
  timeout; the plan counts above are sized for that.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The campaign MUST build a locked base song (one locked section, one locked track, one locked note on
  another track and one locked chord) from a base plan.
- **FR-002**: It MUST produce a seeded, deterministic set of mutated plans (8 mutation kinds) and generated plans.
- **FR-003**: It MUST run every plan through the validator over the base and record accepted or refused.
- **FR-004**: It MUST re-read every plan with the independent check of Clarifications and report as a finding every
  accepted plan that breaks a rule or a lock, with its origin and SHA-256.
- **FR-005**: It MUST report counts per mutation kind and per verdict, refusals per lock kind and the refused-clean list.
- **FR-006**: The validator MUST be replaceable in the test so a planted fault (lock check skipped for generated
  plans) can show that the campaign detects it.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With the product validator: 0 findings over 300 plans, at least one refusal per lock kind, at least one
  acceptance.
- **SC-002**: With the planted fault: at least one finding, every one on a generated plan.
- **SC-003**: Two runs with one seed give identical case lists and verdicts.
- **SC-004**: The campaign finishes in under 120 s in a Release build (test timeout 900 s).

## Assumptions

- `checkPlan`, `compile`, `validateSemantics` and the MG-726 generator are the existing mg_core functions; nothing
  in the product changes.
- No CHART metric is read or changed.
