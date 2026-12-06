# Resume Checklist: Crash-resumable pipeline journal

**Purpose**: Unit tests for the requirements of MG-789 (journal integrity, reuse rule, atomicity, kill points, safety)
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the
implementation is done. `/speckit-implement` reads checklist state but does not modify markers.

## Requirement Completeness

- [x] CHK001 - Are all stages and their outputs enumerated in order? [Completeness, Spec §Definitions]
- [x] CHK002 - Are the fields of a journal record and of the resume record specified? [Completeness, Spec §Key Entities]
- [x] CHK003 - Is the reuse rule stated with every condition (checksum, inputs hash, output hashes, unlisted files)? [Completeness, Spec §Clarifications, FR-003]
- [x] CHK004 - Are the files that must be written atomically listed? [Completeness, Spec §FR-002]
- [x] CHK005 - Are the kill point kinds and their count stated? [Completeness, Spec §Definitions, US1]

## Requirement Clarity

- [x] CHK006 - Is "torn record" defined by observable conditions? [Clarity, Spec §Definitions]
- [x] CHK007 - Is "downstream" defined (stage order vs dependency graph)? [Clarity, Spec §Clarifications]
- [x] CHK008 - Is "the same outputs as an uninterrupted run" made measurable (content root, folder of the same name)? [Clarity, Spec §US1, FR-006]

## Requirement Consistency

- [x] CHK009 - Are the exit codes and the new `stale_journal` outcome consistent with the R6-061 classes and MG-786's outcome list? [Consistency, Spec §FR-010]
- [x] CHK010 - Is the command naming consistent with the divergence note (evidence.py run-all --resume, not run_all.py)? [Consistency, Spec §Divergence note]
- [x] CHK011 - Do the resume-record contents stay out of content files, consistent with MG-791's environment files? [Consistency, Spec §FR-006]

## Acceptance Criteria Quality

- [x] CHK012 - Is each named test tied to the scenarios it proves? [Measurability, Spec §US1-US3, SC-004]
- [x] CHK013 - Is the no-verification counter-test specified with its expected result? [Measurability, Spec §US2, FR-007]

## Edge Cases and Safety

- [x] CHK014 - Are bad option combinations, a missing journal and an empty journal covered? [Edge Case, Spec §Edge Cases]
- [x] CHK015 - Is the no-resend / no-provider rule stated for resume? [Non-Functional, Spec §FR-009, Clarifications]
- [x] CHK016 - Is it stated that the test-only options are inert unless given and hidden from help? [Non-Functional, Spec §FR-007, FR-008]
- [x] CHK017 - Is the pre-MG-769 divergence and the open run of record stated? [Dependency, Spec §Divergence note]
