# Schema Requirements Quality Checklist: MG-319 Workspace schema

**Purpose**: Reviewer-owned unit tests for the schema requirements (integrity, bounds, versioning, privacy, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied. Generated unchecked.

## Requirement Completeness

- [ ] CHK001 - Are all tables named in autocreator.md section 5 (including usage, audit and view preferences) required? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is the delete behaviour of every reference specified (RESTRICT, no cascade of history)? [Completeness, Spec §FR-002]
- [ ] CHK003 - Are usage fields (reserved budget, known/unknown, tokens, cost) specified per attempt? [Completeness, Spec §FR-006]
- [ ] CHK004 - Are the adapter's obligations (pragmas, migration transaction, version refusal) documented for MG-323? [Completeness, contracts/schema.md]

## Requirement Clarity

- [ ] CHK005 - Is every bound quantified (bytes per text column, 64 MiB blobs)? [Clarity, Spec §FR-004, data-model.md]
- [ ] CHK006 - Are the closed value sets for statuses and kinds enumerated? [Clarity, data-model.md]
- [ ] CHK007 - Is "deferrable" limited to the named circular references? [Clarity, Spec §FR-002]

## Requirement Consistency

- [ ] CHK008 - Do ID prefixes and lengths match MG-318 and hashes match MG-320/MG-321 (64 hex, blob kinds list)? [Consistency, Spec §FR-003]
- [ ] CHK009 - Do plan_state values and the plan_hash rule match the MG-320 envelope? [Consistency, Spec §Edge Cases]
- [ ] CHK010 - Do task statuses match autocreator.md section 6 (queued/running/waiting review/approved/failed/interrupted/uncertain)? [Consistency, data-model.md]

## Acceptance Criteria Quality

- [ ] CHK011 - Is the number of negative data fixtures and their expected failures specified? [Measurability, Spec §FR-009, §SC-003]
- [ ] CHK012 - Are migration fixture outcomes (0 -> 1, re-apply refused, rollback) measurable? [Measurability, Spec §US3]

## Scenario and Edge Case Coverage

- [ ] CHK013 - Is opening a database from a newer version addressed (never modified)? [Edge Case, Spec §US3]
- [ ] CHK014 - Is an edited released migration detectable (pinned hash)? [Edge Case, Spec §FR-007]
- [ ] CHK015 - Are line-ending differences between checkouts addressed for the pinned hash? [Edge Case, Gap]

## Non-Functional, Privacy, Regression

- [ ] CHK016 - Is it stated that no column stores credentials, keys, e-mail or personal paths? [Privacy, Spec §Edge Cases]
- [ ] CHK017 - Is the test-time-only status of the Python SQLite oracle stated? [Honesty, Spec §Assumptions]
- [ ] CHK018 - Is the Qt-free core build requirement explicit? [Regression, Spec §SC-004]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
