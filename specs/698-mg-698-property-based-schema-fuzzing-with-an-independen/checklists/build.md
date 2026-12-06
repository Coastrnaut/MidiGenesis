# Build Requirements Quality Checklist: Property-based schema fuzzing with an independent oracle

**Purpose**: Merge-gate review of the requirements (completeness, clarity, consistency, coverage) for the agent and lead
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement quality criterion met; it does not mean implementation work is done.

## Requirement Completeness

- [x] CHK001 Are all mutant classes named, with the text-path-only ones marked? [Completeness, Spec §FR-002, Edge Cases]
- [x] CHK002 Are both paths named with what "accepted" means on each? [Completeness, Spec §FR-003, Plan §Design 4]
- [x] CHK003 Are the oracle's supported keywords listed? [Completeness, Plan §Design 3]
- [x] CHK004 Are the report fields and outcome values defined? [Completeness, Data model, Contract]
- [x] CHK005 Is the self-test file and its format named? [Completeness, Spec §FR-008, Data model]

## Requirement Clarity

- [x] CHK006 Are "false pass" and "false rejection" defined precisely? [Clarity, Spec §FR-006, Plan §Design 4]
- [x] CHK007 Is "independent" defined for the oracle (keyword definitions only, product validator not read, header statement)? [Clarity, Spec §FR-004, Clarifications]
- [x] CHK008 Is "minimal counterexample" defined by a shrink procedure and bound? [Clarity, Spec §FR-007, Plan §Design 5]
- [x] CHK009 Are the defaults (N 200, seed 20261203) and bounds (1..1000) stated? [Clarity, Spec §FR-001, Contract]

## Requirement Consistency

- [x] CHK010 Does the outcome rule agree between spec FR-001, plan §Design 6 and the contract? [Consistency]
- [x] CHK011 Is the deviation from the prompt (C++ oracle, src/mcp/studio placement) recorded with its reason? [Consistency, Plan §Decisions]
- [x] CHK012 Are the three test names identical in spec, plan and quickstart? [Consistency]

## Acceptance Criteria Quality

- [x] CHK013 Are SC-001..SC-005 counts, percentages or byte comparisons? [Measurability, Spec §SC]
- [x] CHK014 Does every user story have Given/When/Then scenarios and an independent test? [Acceptance Criteria]

## Scenario and Edge Case Coverage

- [x] CHK015 Are tools without properties covered? [Edge Case, Spec §Edge Cases]
- [x] CHK016 Is extreme nesting covered with a no-crash requirement? [Edge Case, Spec §Edge Cases]
- [x] CHK017 Are bad options (unknown tool, N out of range) covered with exit codes? [Edge Case, Contract]

## Non-Functional Requirements

- [x] CHK018 Are offline, 0 USD and mocks-only stated? [Non-Functional, Spec §Assumptions, Clarifications]
- [x] CHK019 Is determinism stated and tested (byte-identical reports for one seed)? [Non-Functional, Spec §FR-005, SC-003]
- [x] CHK020 Is a run-time bound stated for the default run? [Non-Functional, Plan §Technical Context]

## Dependencies and Assumptions

- [x] CHK021 Is the relation to MG-199 test_mcp_fuzz stated (kept, baseline)? [Assumption, Spec §Assumptions]
- [x] CHK022 Is the evidence named? [Traceability, Plan §Evidence]
