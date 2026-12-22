# Links Requirements Checklist: Documentation links exist (MG-1720)

**Purpose**: Requirements-quality review of the documentation link guard
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied.

## Completeness

- [x] CHK001 Is the documentation set the guard covers listed explicitly? [Completeness, Spec §Scope, Assumptions]
- [x] CHK002 Are both planted defect kinds (moved file, missing anchor) specified? [Completeness, Spec §FR-002]
- [x] CHK003 Is the action on a real broken link found by the run stated? [Completeness, Spec §FR-004]

## Clarity

- [x] CHK004 Is "the pinned revision" defined? [Clarity, Assumptions]
- [x] CHK005 Is the pass condition (0 defects) stated as a count? [Clarity, Spec §FR-001, §SC-001]

## Consistency and Coverage

- [x] CHK006 Is the exclusion of docs/lab consistent with the existing links section? [Consistency, Edge Cases]
- [x] CHK007 Are external links explicitly excluded and the offline rule stated? [Coverage, Spec §FR-003, §SC-003]
- [x] CHK008 Is where the planted root is written stated, so the repository is never written? [Coverage, Clarifications]
- [x] CHK009 Is the test's placement (product guards, not only CI) stated? [Coverage, Clarifications]

## Acceptance and Dependencies (Skill run, appended)

- [ ] CHK010 Does the acceptance fail condition (a link to a moved file left in place) map to a stated planted defect? [Traceability, Spec Input, §FR-002]
- [ ] CHK011 Is the dependency on the existing links section (and its owner features) recorded? [Dependency, Spec §Scope, research.md R1]

## Notes

- `/speckit-implement` reads these markers and does not change them.
