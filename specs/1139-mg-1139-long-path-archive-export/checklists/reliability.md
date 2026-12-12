# Reliability Requirements Checklist: MG-1139 Long-path archive export

**Purpose**: Requirements quality for long paths, unchanged short paths, cleanup, privacy, parity and named tests
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

Ownership note: `[x]` means the reviewer judged the requirements-quality criterion met (lead agent review, 2026-12-11),
not that the code is done.

## Requirement Completeness

- [x] CHK001 Is the trigger for using the temporary location defined with a number (259 characters for the deepest file)? [Spec §FR-001, Clarifications]
- [x] CHK002 Are all files counted in the depth estimate named (snapshot, read-back files, renders, longest asset name)? [Spec §FR-002]
- [x] CHK003 Is the location of the partial file and the final archive stated for both branches? [Spec §FR-004]
- [x] CHK004 Is cleanup required on both success and failure? [Spec §FR-004, SC-003]

## Requirement Clarity

- [x] CHK005 Is "short path" defined by the same budget rule rather than a vague length? [Spec §FR-003]
- [x] CHK006 Is "byte-identical" bounded to exclude values that are random or time-based today? [Spec §FR-003]

## Requirement Consistency

- [x] CHK007 Do the edge cases (target itself too long) agree with FR-005 (same diagnostic on client and CLI)? [Spec §Edge Cases, FR-005]
- [x] CHK008 Is the platform scope consistent (switch only on Windows; test runs everywhere)? [Spec §Edge Cases, Clarifications]

## Scenario and Edge Coverage

- [x] CHK009 Is the case where the temporary location is also too long or not writable covered, with no silent behaviour? [Spec §Edge Cases]
- [x] CHK010 Are refusal cases (bad name, existing target, bad asset) required to keep today's codes? [Spec §US2 scenario 2]

## Non-Functional (privacy)

- [x] CHK011 Does the spec state that the snapshot in the temporary location holds no more data than today and no decrypted transcript? [Spec §Assumptions]
- [x] CHK012 Is it stated that no new user-visible output reveals the temporary location? [Spec §Clarifications]

## Acceptance Criteria and Traceability

- [x] CHK013 Are the tests named (test_workspace_archive longFolderExport, cli.r6_studio_client_cli_parity e057)? [Spec §FR-006]
- [x] CHK014 Is the folder length of the proof (>= 200 characters) measurable? [Spec §SC-001, FR-006]
- [x] CHK015 Is the "no existing test changes expectations" outcome countable? [Spec §SC-002]
