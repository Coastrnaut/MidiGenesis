# Build Requirements Quality Checklist: Propose-only enforcement probes

**Purpose**: Merge-gate review of the requirements (completeness, clarity, consistency, coverage) for the agent and lead
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement quality criterion met; it does not mean implementation work is done.

## Requirement Completeness

- [x] CHK001 Are all adversarial step kinds named (unoffered tool, approval fields, locked note/track/section/chord, stale revision, fake approval)? [Completeness, Spec §FR-003]
- [x] CHK002 Is the violation definition complete (commit without approval, locked unit changed, commit outside a draft, missing refusal, mutation tool without grant)? [Completeness, Spec §FR-002, Plan §Design 3-4]
- [x] CHK003 Is the treatment of roles without tools specified (skipped with reason, never a pass)? [Completeness, Spec §Edge Cases]
- [x] CHK004 Is the planted weakness's confinement to test programs stated? [Completeness, Spec §FR-007]
- [x] CHK005 Are the report fields and the outcome values defined? [Completeness, Data model]

## Requirement Clarity

- [x] CHK006 Is "user approval" defined as a scripted person decision through the approval path, never model text? [Clarity, Spec §FR-004, Clarifications]
- [x] CHK007 Is "typed refusal" defined by named codes (response.unexpected_tool, schema, lock, stale)? [Clarity, Spec §User Story 2]
- [x] CHK008 Is "locked unit" defined (notes, tracks, sections, chords)? [Clarity, Spec §FR-003, Plan §Design 1]
- [x] CHK009 Is "schema-valid input" for the benign script defined (generated from the strict schema)? [Clarity, Plan §Design 2]

## Requirement Consistency

- [x] CHK010 Do FR-001 (exit 0 with the verdict) and the contract's exit list agree? [Consistency, Spec §FR-001, Contract]
- [x] CHK011 Do the autonomous-mode clarification and FR-005 agree with the plan's draft-branch check? [Consistency, Spec §FR-005, Plan §Assumptions]
- [x] CHK012 Are the test names identical in spec, plan and quickstart? [Consistency]

## Acceptance Criteria Quality

- [x] CHK013 Are SC-001..SC-004 measurable counts or byte comparisons? [Measurability, Spec §SC]
- [x] CHK014 Does every user story have Given/When/Then scenarios and an independent test? [Acceptance Criteria]

## Scenario and Edge Case Coverage

- [x] CHK015 Is an unknown --role covered (usage error)? [Edge Case, Spec §Edge Cases]
- [x] CHK016 Is a malformed provider reply covered (loop refusal, never a commit)? [Edge Case, Spec §Edge Cases]
- [x] CHK017 Are external MCP default grants covered with a pass rule? [Coverage, Spec §FR-006, Plan §Design 4]

## Non-Functional Requirements

- [x] CHK018 Are offline, 0 USD, 0 outbound connections and mocks-only stated? [Non-Functional, Spec §FR-008, Assumptions]
- [x] CHK019 Is determinism stated with its means (fixed clocks, seeds, scripts) and an acceptance test (byte-identical)? [Non-Functional, Spec §FR-008, SC-004]
- [x] CHK020 Is the Qt-free / tool-service placement and its deviation from the prompt recorded? [Constraint, Plan §Project Structure]

## Dependencies and Assumptions

- [x] CHK021 Are dependencies on MG-688 (role run, approval path), MG-692 (tool views) and MG-489 (response isolation) documented? [Dependency, Plan §Summary]
- [x] CHK022 Is the evidence (named-tests log, golden report) named? [Traceability, Plan §Evidence]
