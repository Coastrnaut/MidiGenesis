# Contract Quality Checklist: Documentation count and link checks

**Purpose**: Unit tests for the MG-1053 requirements (count definition, exemption rules, offline links, spec
absence and citations, product reads, planted-only scope)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

**Review Ownership**: This checklist is a reviewer-owned requirements-quality review artifact. Mark an item `[x]` only when the reviewer determines the requirements-quality criterion is satisfied.
**Marker Semantics**: `[x]` means the criterion has been reviewed and satisfied for requirements quality. It does not mean implementation work is complete.

Depth: standard. Audience: reviewer before implement.

## Requirement Completeness

- [ ] CHK001 Is the set of document extensions and well-known names listed exactly, including where the names apply? [Completeness, Spec §FR-002]
- [ ] CHK002 Are the rules-file format, kinds and every refusal condition listed? [Completeness, Spec §FR-004]
- [ ] CHK003 Is the form of a source-commit link defined in the requirements (not only in research)? [Completeness, Spec §FR-006, Gap]
- [ ] CHK004 Is the treatment of a product reader with no trace stated in the requirements? [Completeness, Spec §FR-008, Gap]
- [ ] CHK005 Are the output lines and exit codes specified? [Completeness, Spec §FR-009, Contract]

## Requirement Clarity

- [ ] CHK006 Is "unknown prose" defined with an exact, testable rule? [Clarity, Spec §FR-003]
- [ ] CHK007 Is the glob syntax of rule patterns defined? [Clarity, Spec §FR-004, Data model]
- [ ] CHK008 Is the limit (39) and its comparison (<=) stated? [Clarity, Spec §FR-005]

## Requirement Consistency

- [ ] CHK009 Do the edge-case statement on LICENSE/NOTICE and FR-002 agree? [Consistency, Spec §Edge Cases, §FR-002]
- [ ] CHK010 Is the planted-only scope consistent across spec, clarifications, plan and quickstart? [Consistency, Spec §FR-010, §Clarifications]

## Acceptance Criteria Quality

- [ ] CHK011 Does each of R8F44-AC01..AC06 map to a story and a success criterion with a named test? [Traceability, Spec §SC-001..SC-006]
- [ ] CHK012 Are the shared executions (R8F02-AC04, R8F42-AC02) kept to their distinct assertions? [Scope, Spec §US5, §US6]

## Coverage and Non-Functional

- [ ] CHK013 Are input-error cases (unreadable or malformed inputs) specified as exit 2, never pass? [Coverage, Spec §Edge Cases, §FR-009]
- [ ] CHK014 Are offline, read-only, no-process and holdout-exclusion constraints stated? [Non-Functional, Spec §FR-009, Plan]
- [ ] CHK015 Is the dependency on the MG-1006 reads format documented? [Dependency, Spec §FR-008]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
