# Library Safety Requirements Checklist: MG-334 Library integration

**Purpose**: Reviewer-owned unit tests for the library requirements (identity keying, no song loss, safe resolution
of moved/copied/replaced projects, truthful interrupted marks, read-only scanning, privacy).
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement quality satisfied; it does not mean implementation is complete.
Generated unchecked (Standard depth, reviewer audience).

## Requirement Completeness

- [ ] CHK001 - Are all entry fields listed with their source of truth (workspace versus library-only)? [Completeness, Spec §FR-002]
- [ ] CHK002 - Is the behaviour for entries no longer found on rebuild specified (kept, marked, removal only on request)? [Completeness, Spec §FR-005, §FR-011]
- [ ] CHK003 - Are all resolution outcomes (found, moved, ambiguous, missing, unknown identity) defined? [Completeness, Spec §FR-006]
- [ ] CHK004 - Is "interrupted" defined for both the crashed-session and the unfinished-composer cases? [Completeness, Spec §FR-008, §Clarifications]

## Requirement Clarity

- [ ] CHK005 - Is "versions" defined precisely enough to count (branches, first parents, bound)? [Clarity, Spec §Clarifications]
- [ ] CHK006 - Is "recent" ordering defined, including entries never opened? [Clarity, Spec §US1]
- [ ] CHK007 - Are scan bounds (depth, link following, entry limits) stated? [Clarity, Spec §Edge Cases, §Assumptions]

## Requirement Consistency

- [ ] CHK008 - Is the read-only inspection rule consistent with MG-332 (no lock, no writes)? [Consistency, Spec §FR-009]
- [ ] CHK009 - Does automatic location update on a single match agree with "never guess on copies"? [Consistency, Spec §US3, §Clarifications]

## Acceptance Criteria Quality

- [ ] CHK010 - Can "no loss of songs" be measured as identities listed after delete-and-rebuild and byte identity of workspace files? [Measurability, Spec §SC-001, §SC-002]
- [ ] CHK011 - Are false interrupted marks counted as failures? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Is the "different song at the old location" case specified with a refusal? [Edge Case, Spec §US3 AC3]
- [ ] CHK013 - Are damaged workspaces and missing folders covered without stopping the scan? [Exception Flow, Spec §Edge Cases]
- [ ] CHK014 - Is an unreadable library file covered (reported, replaced by rebuild)? [Recovery, Spec §FR-004]
- [ ] CHK015 - Is a workspace held by another session during scan covered? [Edge Case, Spec §Edge Cases]

## Non-Functional

- [ ] CHK016 - Is it stated that the library file contains only locations the musician chose to index and no credentials or song content? [Privacy, Gap]
- [ ] CHK017 - Is atomic writing of the library file required? [Reliability, Spec §Edge Cases]
- [ ] CHK018 - Is Qt-free availability of the library logic stated and checkable in the core-only build? [Architecture, Spec §FR-009]

## Dependencies and Assumptions

- [ ] CHK019 - Is the coexistence with the MG-105 file library stated (unchanged, separate)? [Dependency, Spec §FR-010]
- [ ] CHK020 - Is studio menu wiring explicitly out of scope with a named later feature range? [Scope, Spec §Assumptions]

## Notes

- `/speckit-implement` reads this checklist's state but never changes markers; the lead reviews.
