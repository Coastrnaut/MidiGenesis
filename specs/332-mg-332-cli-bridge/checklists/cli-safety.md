# CLI Safety Requirements Checklist: MG-332 CLI bridge

**Purpose**: Reviewer-owned unit tests for the requirements of the workspace command line (read-only inspection, lock
refusal, export safety, legacy preservation, actor binding, offline and privacy).
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement quality satisfied; it does not mean implementation is complete.
Generated unchecked (Standard depth, reviewer audience).

## Requirement Completeness

- [x] CHK001 - Are the subcommands that never modify the workspace enumerated explicitly? [Completeness, Spec §FR-007]
- [x] CHK002 - Is the set of shared commands that need the project lock listed by name? [Completeness, Spec §Clarifications]
- [x] CHK003 - Are the fields printed by info defined, including the in-use indication? [Completeness, Spec §FR-003]
- [x] CHK004 - Are the export formats and the selection of branch head versus a named version both specified? [Completeness, Spec §FR-006]
- [x] CHK005 - Is the behaviour of the optional MCP host without the propose grant specified (open mode, lock)? [Completeness, Spec §FR-013]

## Requirement Clarity

- [x] CHK006 - Is "inside the workspace directory" defined precisely enough to decide symlinked or relative targets? [Clarity, Spec §FR-006]
- [x] CHK007 - Is "actionable sentence" given a structure (what failed, what is safe, what to do)? [Clarity, Spec §FR-010]
- [x] CHK008 - Is each exit code tied to named error classes? [Clarity, Spec §Assumptions]
- [x] CHK009 - Is "empty directory" for create defined (hidden files, a lone lock file)? [Ambiguity, Spec §FR-008]

## Requirement Consistency

- [x] CHK010 - Are the refusal exit code and the JSON error code consistent across subcommands and the command entry point? [Consistency, Spec §FR-010]
- [x] CHK011 - Is the read-only open rule consistent between the user stories and the clarification on read commands? [Consistency, Spec §US1, §Clarifications]
- [x] CHK012 - Do the legacy-preservation requirements agree with the success criterion on unchanged tests? [Consistency, Spec §FR-001, §SC-001]

## Acceptance Criteria Quality

- [x] CHK013 - Is "unchanged workspace" measurable (which files, byte identity)? [Measurability, Spec §SC-002]
- [x] CHK014 - Is the score-equality oracle for a `.mgproj` export defined (which hash, which loader)? [Measurability, Spec §SC-003]
- [x] CHK015 - Is "no GUI library" verifiable by a build-time dependency check? [Measurability, Spec §SC-006]

## Scenario and Edge Case Coverage

- [x] CHK016 - Are requirements defined for a workspace written by a newer schema? [Edge Case, Spec §Edge Cases]
- [x] CHK017 - Is the interrupted-export case covered (target untouched)? [Recovery, Spec §FR-015]
- [x] CHK018 - Are stale-token and locked-material refusals through the command entry point covered? [Exception Flow, Spec §US4]
- [x] CHK019 - Is the case of a damaged database copy covered without modifying the copy? [Edge Case, Spec §US2]
- [x] CHK020 - Are oversized or malformed requests covered before any execution? [Edge Case, Spec §FR-014]

## Non-Functional (security, privacy, offline)

- [x] CHK021 - Is binding the caller to the person independent of request fields stated? [Security, Spec §US4]
- [x] CHK022 - Is the absence of network connections stated as a requirement and as a success criterion? [Coverage, Spec §FR-012, §SC-006]
- [x] CHK023 - Are output privacy limits (no credentials, e-mail or profile paths) specified, including for export results? [Privacy, Spec §FR-011]
- [x] CHK024 - Is the lock holder description limited to non-identifying fields in the output? [Privacy, Gap]

## Dependencies and Assumptions

- [x] CHK025 - Are the reused contracts (adapter, lock, command contract, MCP song tools) named as the only paths? [Dependency, Spec §Assumptions]
- [x] CHK026 - Are the non-goals (archive, legacy import, library, health, repair) stated? [Scope, Spec §Assumptions]

## Notes

- `/speckit-implement` reads this checklist's state but never changes markers; the lead reviews.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; locked writes, non-destructive import with hash roundtrip, rebuildable index, guarded writes and architecture rules cross-checked against the CLI/process tests.
