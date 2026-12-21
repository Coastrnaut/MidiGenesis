# Requirements Quality Checklist: Build guide commands checked (MG-3784)

**Purpose**: Review the requirement quality of the build guide command check before implementation.
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality item satisfied; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 - Are the programs that count as build commands listed, including commands after environment words and in comments? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK002 - Is each preset kind tied to the command that uses it (configure, build, test, package, workflow)? [Completeness, Spec §FR-002]
- [x] CHK003 - Is it stated where a target must be defined to count as existing, including CMake's own targets? [Gap, Spec §FR-003]
- [x] CHK004 - Are the places a `-D` variable must be read defined both with and without `-P`? [Completeness, Spec §FR-004]
- [x] CHK005 - Is the behaviour defined when the guide or the presets file cannot be read? [Gap, Exception Flow]

## Requirement Clarity

- [x] CHK006 - Is the host tag form and its allowed names stated exactly? [Clarity, Spec §FR-001]
- [x] CHK007 - Is "reads a variable" defined so it can be decided from the file text alone? [Clarity, Spec §Assumptions]
- [x] CHK008 - Is the rule for which host each guide block names stated (PowerShell windows, the Linux shell block linux)? [Clarity, Spec §FR-008]

## Requirement Consistency

- [x] CHK009 - Is the never-run rule consistent across the spec, plan and contract (no process, no build)? [Consistency, Spec §FR-005]
- [x] CHK010 - Are the defect class names the same in the spec, the contract and the self-test requirement? [Consistency, Spec §FR-007]

## Acceptance Criteria Quality

- [x] CHK011 - Does the test's pass condition name an exact summary with 0 defects? [Measurability, Spec §FR-006]
- [x] CHK012 - Is the planted unknown preset named as a required failing case, together with the other four classes? [Coverage, Spec §SC-002]

## Scope

- [x] CHK013 - Is it stated which paths are not checked (build-folder paths) and that no other page changes? [Coverage, Spec §Edge Cases, §FR-008]

## Notes

- Review 2026-12-20: CHK003 (FR-003 now names the defining commands and CMake's own targets), CHK004 (FR-004 now matches
  research R4: included files and CMakePresets.json) and CHK005 (edge case: exit 2) were fixed in the spec before ticking.
