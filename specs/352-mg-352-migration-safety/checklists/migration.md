# Migration Safety Requirements Checklist: MG-352 Migration safety

**Purpose**: Reviewer-owned requirements-quality review (depth: standard; audience: lead reviewer at merge)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the
implementation is complete. `/speckit-implement` reads checklist state but never changes markers.

## Requirement Completeness

- [ ] CHK001 - Is the moment the safety copy is taken specified relative to every change the open makes to the file (journal mode, limits, rows)? [Completeness, Spec §FR-002]
- [ ] CHK002 - Are the contents of the safety copy manifest fully enumerated (versions, hash, size, time, file name)? [Completeness, Spec §FR-001, data-model]
- [ ] CHK003 - Are the checks applied to the safety copy before the migration starts listed (integrity, foreign keys, starting version, identity)? [Completeness, Spec §FR-001]
- [ ] CHK004 - Is the behaviour for a read-only open of an older workspace specified (refused, no copy)? [Completeness, Spec §Edge Cases]
- [ ] CHK005 - Is the multi-step upgrade case (several pending migrations) specified as one copy plus one transaction? [Completeness, Spec §Edge Cases]

## Requirement Clarity

- [ ] CHK006 - Is "readable original" defined with observable properties (old version number, integrity clean, every record present)? [Clarity, Spec §US2, SC-001]
- [ ] CHK007 - Is "future schema" refusal defined for both open modes with the error code and the zero-byte-change property? [Clarity, Spec §FR-005, SC-003]
- [ ] CHK008 - Is "preserve original format" tied to concrete artefacts (old-layout safety copy, untouched legacy project files)? [Clarity, Spec §US4, Assumptions]

## Requirement Consistency

- [ ] CHK009 - Is the safety-copy location consistent with the MG-347/348 backup root so that rotation never removes a safety copy? [Consistency, Spec §FR-010, Clarifications]
- [ ] CHK010 - Is the decision not to scrub transcripts from the local safety copy consistent with the export exclusions applied by the archive (MG-353)? [Consistency, Clarifications]

## Acceptance Criteria Quality

- [ ] CHK011 - Are the injected-failure points enumerated (every statement of the upgrade) so SC-001 is countable? [Measurability, Spec §SC-001, FR-009]
- [ ] CHK012 - Is the process-kill evidence distinguished from hardware power-cut evidence? [Acceptance Criteria, Spec §Non-goals, research S772]

## Scenario and Edge Case Coverage

- [ ] CHK013 - Are failure modes of writing the copy covered (unwritable folder, disk full, existing name) with a defined outcome? [Coverage, Spec §US1-3, FR-003]
- [ ] CHK014 - Are pinned-hash mismatches ordered before any copy is written? [Edge Case, Spec §Edge Cases]
- [ ] CHK015 - Is recovery after an interrupted upgrade specified (next open retries with a new copy)? [Recovery, Spec §US2]

## Non-Functional Requirements

- [ ] CHK016 - Is it stated that no network is involved and that messages omit absolute paths? [Privacy, Spec §FR-011]
- [ ] CHK017 - Is it stated that the application never deletes a safety copy (no silent deletion of unique history)? [Durability, Spec §FR-010]
- [ ] CHK018 - Is the absence of user-interface and keyboard surface stated (open-time behaviour only; restore via MG-349)? [Accessibility, Gap, Spec §Non-goals]

## Dependencies and Assumptions

- [ ] CHK019 - Are the dependencies on MG-319 migrations, the MG-323 adapter and MG-347 hashing named? [Dependency, Spec §Design basis]
- [ ] CHK020 - Is the single-writer/project-lock assumption that makes the pre-migration snapshot race-free documented? [Assumption, plan §Thread / transaction boundaries]

## Notes

- Generated autonomously; every item left unchecked for the lead's review.
