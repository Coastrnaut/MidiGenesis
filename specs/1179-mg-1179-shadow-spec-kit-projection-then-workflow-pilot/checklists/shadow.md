# Shadow Checklist: Shadow Spec Kit projection, then workflow pilot

**Purpose**: Requirements-quality review of the MG-1179 spec and plan before tasks and analysis
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality item met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Is "read in place" defined so that no step writes, moves, renames or deletes under `specs/`? [Completeness, Spec §FR-001]
- [x] CHK002 Is the byte check defined with its hash, file set (tracked files) and the cases added, missing and changed? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK003 Is a "committed copy" defined precisely, including the size floor and both paths in the finding? [Completeness, Spec §FR-002]
- [x] CHK004 Is the content of a projected page listed (title, MG id, files, ledger status, pilot links)? [Completeness, Spec §FR-003..FR-005]
- [x] CHK005 Is where projected pages are written stated, and that nothing is written under `manual/` or `specs/`? [Completeness, Clarifications]
- [x] CHK006 Are the contents of the owner amendment (words, time, output change, planted folder) specified? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK007 Is "pilot folder" defined (the MG-1177 pilot list) for the traceability links? [Clarity, Spec §FR-004]
- [x] CHK008 Is "unchanged" for the skills, templates, scripts and `.specify/` measurable? [Clarity, Spec §FR-006]
- [x] CHK009 Is the pilot's rollback defined by what it restores and how that is shown? [Clarity, Spec §FR-008, Story 3]

## Requirement Consistency

- [x] CHK010 Are finding names consistent across spec, data model, contract and fixtures? [Consistency, Spec §FR-010]
- [x] CHK011 Is the one-home rule consistent with MG-1099 amendment 001, CLAUDE.md and MG-1173's input allowlist? [Consistency, Spec §Core rule]
- [x] CHK012 Is the step order in the docs job consistent between plan and contract? [Consistency, Plan §Summary]

## Acceptance Criteria Quality

- [x] CHK013 Can every success criterion be measured from step output or `git status`? [Measurability, Spec §SC-001..SC-005]
- [x] CHK014 Does each planted fixture name the one finding it must produce? [Measurability, Spec §FR-010]

## Scenario and Edge Case Coverage

- [x] CHK015 Are non-standard files, gated folders and very large trees covered? [Coverage, Spec §Edge Cases]
- [x] CHK016 Is it stated that the planted feature never mixes with real features and is removed by rollback? [Coverage, Spec §Edge Cases]

## Non-Functional, Dependencies and Boundaries

- [x] CHK017 Are time bounds stated for the projection and the guard? [Clarity, Spec §FR-003, Clarifications]
- [x] CHK018 Are holdout refusal and the input allowlist stated, and that the docs job never builds the product or runs CTest? [Completeness, Spec §FR-009, Plan §Constraints]
- [x] CHK019 Are the parked start, predecessors and the need for a separate owner amendment (11.10 Q5) documented? [Dependency, Spec §Assumptions]

## Notes

- Review items before `/speckit-analyze`; `/speckit-implement` reads but never changes the markers.
