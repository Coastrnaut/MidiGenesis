# Porting Checklist: Round 6 Python test folders to CTest

**Purpose**: Unit tests for the requirements of MG-866 (parity, test-name preservation, portability, holdout seal safety, offline rules)
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the implementation is done.

## Requirement Completeness

- [x] CHK001 Are all seven ported locations and every file in them (including development-only tools without a CTest) named? [Completeness, Spec §User Story 1, Edge Cases]
- [x] CHK002 Is every CTest name of these folders listed with the requirement that its pass/skip expressions, labels and timeout stay unchanged? [Completeness, Spec §FR-002, SC-005]
- [x] CHK003 Are the evidence files named (parity record, parity.md, ctest name diff)? [Completeness, Spec §FR-004, US1-1]
- [x] CHK004 Is the fate of the temporary allowlist entries of the no-Python check specified? [Completeness, Spec §FR-009]
- [x] CHK005 Are live references (guides, CMake comments) to deleted scripts covered, with historical records excluded? [Completeness, Spec §FR-011]

## Requirement Clarity

- [x] CHK006 Is "parity" defined by what is compared (exit code, defect lines) and on which trees (current plus every planted negative)? [Clarity, Spec §FR-004]
- [x] CHK007 Is "same defect wording" bounded to wording matched by a test, guide or pass expression? [Clarity, Spec §FR-001]
- [x] CHK008 Is the portable rule stated as concrete exclusions (Windows headers, COM, .NET, cmd, powershell, process start in the program)? [Clarity, Spec §FR-005]

## Requirement Consistency

- [x] CHK009 Is the stored critique subset decision consistent between Edge Cases, FR-008, Clarifications and Assumptions (moves, stays Python, same test name)? [Consistency]
- [x] CHK010 Does the requirement that no Python harness stays (FR-003) agree with every remaining Python dependency of a ported check, each named with its owner? [Consistency, Spec §FR-003, Gap]
- [x] CHK011 Is the name-list requirement (no new CTest name) consistent with how the development-only derivation is exercised? [Consistency, Spec §FR-002, Clarifications]

## Holdout Seal Safety

- [x] CHK012 Does the spec forbid opening, reading or hashing the real holdout and its backup during development and parity? [Coverage, Spec §FR-006]
- [x] CHK013 Is it stated where the real comparison is exercised instead (the lead's gate)? [Coverage, Spec §User Story 3, SC-005]
- [x] CHK014 Are the planted holdout cases (changed file, missing root skip, tracked/staged/untracked copies) specified? [Coverage, Spec §US3 scenarios]

## Scenario and Edge Case Coverage

- [x] CHK015 Are local-evidence-absent (fresh clone, CI) and missing-executable cases specified with their skip lines? [Edge Case, Spec §Edge Cases, US4-2]
- [x] CHK016 Is the seeded redraw required to be byte-identical, with the seed named? [Edge Case, Spec §FR-007]
- [x] CHK017 Is the deletion ordering (delete in the same commit that switches the registration) specified? [Coverage, Spec §FR-004, US2-3]

## Non-Functional and Offline

- [x] CHK018 Are offline, zero outbound connection and 0 USD rules stated, including mock-only provider use in the product runs? [Non-Functional, Clarifications, Assumptions]
- [x] CHK019 Is the Qt-free requirement for the new code stated? [Non-Functional, Spec §FR-005]

## Acceptance Criteria Quality

- [x] CHK020 Is there an anchored ctest line naming every affected test? [Measurability, Spec §SC-005]
- [x] CHK021 Are the success criteria countable (0 files, 100% names, 0 holdout reads)? [Measurability, Spec §SC-001..SC-004]

## Notes

- Review 2026-12-06: CHK010 failed first (the journey check still starts the MG-869c Python harness, unnamed); fixed by an Edge Case and an FR-003 note. All 21 items met.
- `/speckit-implement` reads checklist state but does not modify markers.
