# Durability Requirements Quality Checklist: MG-2447

**Purpose**: Unit tests for the requirements of the lost-save resolution and the atomic-commit invariants
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 - Are all four resolution outcomes (persisted, not persisted, diverged, nothing to resolve) defined with their exact conditions? [Completeness, Spec §FR-002..FR-006]
- [x] CHK002 - Is the behaviour defined when the read-back itself fails? [Completeness, Spec §Edge Cases]
- [x] CHK003 - Are all linked components named for the invariant check (head, decision, proposal, revision hashes, event)? [Completeness, Spec §US2]
- [x] CHK004 - Is the set of components hashed for AC-3, and what is excluded, stated? [Completeness, Spec §US3, §Assumptions]

## Requirement Clarity

- [x] CHK005 - Is "exactly one step from the base" defined unambiguously (first parent's token equals the base token)? [Clarity, Spec §FR-002, Contract]
- [x] CHK006 - Is "each statement" defined with its enumeration and both fault timings? [Clarity, Spec §Assumptions]
- [x] CHK007 - Is the "confirmed by read-back" mark's lifetime (in memory, cleared by the next commit) stated? [Clarity, Spec §Clarifications, Data model]

## Requirement Consistency

- [x] CHK008 - Do the FRs, the Clarifications and the contract agree on which failures may be resolved? [Consistency, Spec §FR-006, Clarifications]
- [x] CHK009 - Is the counter rule (commits + 1, failures unchanged) the same in the spec and the data model? [Consistency]
- [x] CHK010 - Does the after-COMMIT expectation (post-approval state, reported failed) agree with MG-338's conservative outcome? [Consistency, Spec §US3]

## Safety Rules

- [x] CHK011 - Is it stated that resolution never resends, retries or writes? [Completeness, Spec §FR-005]
- [x] CHK012 - Is it stated that a not-persisted or diverged save never shows as saved and billable work stays paused? [Completeness, Spec §FR-003, FR-004, SC-002]
- [x] CHK013 - Is the planted failure (MG-338-only path stays failed) described for AC-1? [Coverage, Spec §US1 scenario 4]

## Acceptance Criteria and Evidence

- [x] CHK014 - Is each acceptance criterion mapped to a named test (backlog.r8_174.ac01..ac03)? [Traceability, Spec §SC-001..SC-004, Contract]
- [x] CHK015 - Are the success criteria countable (0 violations, 0 differences, 100% resolved)? [Measurability, Spec §SC]
- [x] CHK016 - Is the evidence of the run (test output lines) named? [Traceability, Contract §Tests, Quickstart]

## Scope and Dependencies

- [x] CHK017 - Is physical power-loss safety explicitly out of scope? [Scope, Spec §Assumptions]
- [x] CHK018 - Are "no schema change", "no golden change" and "old projects open unchanged" stated? [Completeness, Spec §FR-009]
- [x] CHK019 - Is the Qt-free core constraint stated for the resolver? [Constraint, Spec §FR-010]
- [x] CHK020 - Is the dependency on MG-338's fault hook and fixture stated without editing MG-338's spec? [Dependency, Spec §Design basis]
