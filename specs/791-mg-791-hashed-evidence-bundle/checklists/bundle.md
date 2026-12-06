# Bundle Checklist: Hashed evidence bundle

**Purpose**: Unit tests for the requirements of MG-791 (canonical form, determinism, verify, volatile split, safety)
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the
implementation is done. `/speckit-implement` reads checklist state but does not modify markers.

## Requirement Completeness

- [x] CHK001 - Are both parts (content, environment) defined with the exact rule that places each file? [Completeness, Spec §Definitions, FR-002]
- [x] CHK002 - Is the full volatile key list stated in one place that the spec references? [Completeness, Spec §FR-007, contracts/bundle.md]
- [x] CHK003 - Are the bundle's output locations (zip, manifest beside it) and the files never taken as input specified? [Completeness, Spec §Definitions, Edge Cases]
- [x] CHK004 - Is the relation to run-all (bundle as its last step) specified? [Completeness, Spec §FR-001]
- [x] CHK005 - Is the run of record named as the only open task with the divergence note text? [Completeness, Spec §Divergence note]

## Requirement Clarity

- [x] CHK006 - Is "canonical form" defined per file type (JSON, JSON lines, text, binary)? [Clarity, Spec §Definitions]
- [x] CHK007 - Is the float formatting quantified (significant digits)? [Clarity, Spec §FR-003]
- [x] CHK008 - Are "content root" and "environment root" defined as hashes over named inputs? [Clarity, Spec §Definitions]
- [x] CHK009 - Is each verify outcome value and each exit code tied to a stated condition? [Clarity, Spec §Clarifications, US2]

## Requirement Consistency

- [x] CHK010 - Do the spec's exit codes match the R6-061 classes used by MG-786 (0, 2, 3, 5, verdict in `outcome`)? [Consistency, Spec §FR-008]
- [x] CHK011 - Is the command naming consistent between spec, plan and contract (evidence.py bundle/verify, not bundle.py)? [Consistency, Spec §Divergence note]

## Acceptance Criteria Quality

- [x] CHK012 - Can "byte-identical" and "equal content roots" each be checked by a named test with stated inputs? [Measurability, Spec §US1, SC-001]
- [x] CHK013 - Are the planted alterations for verify enumerated (changed byte, removed, added, edited root)? [Measurability, Spec §US2, SC-002]
- [x] CHK014 - Is the volatile scan's pattern set (key names, ISO timestamps, absolute paths) stated so the test is objective? [Measurability, Spec §US3, SC-003]

## Edge Cases and Safety

- [x] CHK015 - Are non-UTF-8 files, unparsable JSON, empty folders and non-ASCII names covered? [Edge Case, Spec §Edge Cases]
- [x] CHK016 - Are atomic writes, offline operation and the no-credential rule stated? [Non-Functional, Spec §FR-009]
- [x] CHK017 - Is it stated that bundling never changes a run-folder file? [Non-Functional, Spec §Clarifications, FR-009]
