# Requirements Quality Checklist: native SQLite oracle (MG-1083h)

**Purpose**: Unit tests for the requirements of the native oracle and the retention of the Python oracles
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation is done.

## Completeness and Clarity

- [x] CHK001 - Is each D2 condition (a)-(d) mapped to a requirement, and is the unmet one (c) stated with its consequence? [Completeness, Spec §FR-002..006]
- [x] CHK002 - Are the pinned constants enumerated (migrations, tables, application id, durability keys)? [Clarity, Spec §FR-002]
- [x] CHK003 - Is the planted-run pass condition defined so a crash cannot pass? [Clarity, Spec §Clarifications]
- [x] CHK004 - Does the contract name the check id the schema plant must hit, consistent with the assertion-map id rule? [Consistency, contracts/oracle-cli.md, Spec §Clarifications]
- [x] CHK005 - Is the treatment of the Python check that compared product migration files with its own list (old line 72) defined, given the native oracle may not read src/workspace? [Gap, Spec §FR-001..002]

## Acceptance and Constraints

- [x] CHK006 - Are the success criteria countable (checks mapped, planted 2 of 2, 0 deletions)? [Measurability, Spec §SC-001..003]
- [x] CHK007 - Is the rule that the Python oracles stay until research reviews stated in both requirements and open items? [Consistency, Spec §FR-005..006]
- [x] CHK008 - Are the prohibited edits and the Qt-free core rule stated? [Completeness, Spec §FR-007]
