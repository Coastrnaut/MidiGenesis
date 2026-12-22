# Containment Requirements Quality Checklist: MG-2534

**Purpose**: Unit tests for the requirements of response containment (no partial write, role policy, route coverage, correction offer, repair bound, old route, zero outbound tests)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirement quality criterion met; it does not mean the work is built.

## Requirement Completeness

- [ ] CHK001 Is every part of the song that must stay unchanged after a refusal listed (head, branches, note identities and values, locks)? [Completeness, Spec §FR-004]
- [ ] CHK002 Is every provider route that must appear in the route table named? [Completeness, Spec §US3, §FR-001]
- [ ] CHK003 Are both refusal points for a critique-only role (result patch and propose tool) required? [Completeness, Spec §FR-006]
- [ ] CHK004 Are the actions of a correction offer and who may choose each one specified? [Completeness, Spec §FR-008, §FR-009]

## Requirement Clarity

- [ ] CHK005 Is "critique-only role" defined in observable terms (which profiles)? [Clarity, Spec §Clarifications]
- [ ] CHK006 Is "lock map" defined (which lock kinds)? [Clarity, Spec §Assumptions]
- [ ] CHK007 Is "no partial apply" stated as whole-or-nothing with a concrete position of the bad entry? [Clarity, Spec §FR-005, §US1]
- [ ] CHK008 Is the repair bound quantified in sends and tied to the configured attempt limit? [Clarity, Spec §FR-010, §US5]

## Requirement Consistency

- [ ] CHK009 Is the unknown-role old route consistent between the user story, the FR and the edge cases? [Consistency, Spec §US2, §FR-007]
- [ ] CHK010 Is the "ask again" stale rule consistent between Clarifications, Edge Cases and the data model? [Consistency]
- [ ] CHK011 Do the refusal codes in the spec match the contract table? [Consistency, contracts/response-containment.md]

## Acceptance Criteria Quality

- [ ] CHK012 Are SC-001..SC-006 each measurable with a count or a byte comparison? [Measurability, Spec §SC]
- [ ] CHK013 Does every AC-1..AC-6 trace to a story, an FR and an SC? [Traceability, Spec §Traceability]

## Scenario Coverage

- [ ] CHK014 Are isolation denials, ingestion-check denials and truncation all covered as refusal kinds? [Coverage, Spec §US1]
- [ ] CHK015 Is the accepted path (critic summary only) kept as a scenario so the policy does not over-refuse? [Coverage, Spec §US2]
- [ ] CHK016 Are routes without an HTTP redirect surface handled explicitly rather than skipped? [Coverage, Spec §US3]

## Edge Case Coverage

- [ ] CHK017 Are a redirect without a Location header, a role with read/analyze tools only, and a decided offer addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [ ] CHK018 Is it required that issue lines and offers never contain model text, prompts or credentials? [Privacy, Spec §FR-008, §FR-011]
- [ ] CHK019 Is it required that tests make zero outbound connections and use mocks or planted loopback servers only, and that mocks never count as real models? [Security, Spec §FR-011, §Edge Cases]
- [ ] CHK020 Is it required that "ask again" goes through consent and outbound display with no automatic resend, switch or fallback? [Safety, Spec §FR-009]

## Dependencies & Assumptions

- [ ] CHK021 Are the predecessor behaviours that must stay unchanged (MG-489, MG-362 tests) named? [Dependency, Spec §SC-006]
- [ ] CHK022 Is the GUI display marked as a proposed split rather than in scope? [Scope, Spec §Assumptions]
