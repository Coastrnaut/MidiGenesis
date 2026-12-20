# Run-Safety Requirements Checklist: Registered run start from a freeze record (MG-1743)

**Purpose**: Unit tests for the requirements on registered-run refusals, root cleanliness and the no-live-run rule
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is a refusal defined for every malformed-record condition (missing file, not an object, no bin_root, no source_commit)? [Completeness, Spec §FR-005]
- [x] CHK002 - Is the behaviour defined when `--bin-root` is also given (same folder passes, different folder refused)? [Completeness, Spec §FR-003]
- [x] CHK003 - Is the conflict with `--cleanroom-record` defined with an exit status? [Completeness, Spec §FR-006]
- [x] CHK004 - Is it stated that the in-root record is not read when the option is given? [Completeness, Spec §FR-001]

## Requirement Clarity

- [x] CHK005 - Is "outside the root" defined precisely enough to cover `..` segments and case differences? [Clarity, Spec Edge Cases]
- [x] CHK006 - Is "starts at the freeze head" defined as an exact commit equality rather than a tolerance? [Clarity, Spec §FR-004, Assumptions]
- [x] CHK007 - Is the base for a relative `bin_root` stated for both the outside and the in-root record? [Clarity, Spec Edge Cases]
- [x] CHK008 - Is "leaves the root clean" defined with a measurable check (tracked, untracked and ignored files; worktree count)? [Clarity, Spec §FR-007, §SC-002]

## Requirement Consistency

- [x] CHK009 - Is the check order in FR-010 consistent with the refusal codes of User Story 2 and the contract table? [Consistency, Spec §FR-010]
- [x] CHK010 - Do dry and mock runs with the option stay non-registered, consistent with the existing rule? [Consistency, Spec Edge Cases]

## Scenario and Edge Coverage

- [x] CHK011 - Is a refusal path shown to write nothing under the root, not only the pass path? [Coverage, Spec §User Story 2]
- [x] CHK012 - Are the runs of record and their records stated as untouched (no rewrite, no new form forced on them)? [Coverage, Spec §FR-008]

## Non-Functional and Safety

- [x] CHK013 - Is it stated that the tests use only the stand-in CLI and planted roots, with no provider, paid or live run? [Safety, Spec §FR-009]
- [x] CHK014 - Is it stated that platform differences (path case) are handled without platform-specific branches in the requirements? [Portability, Gap]

## Dependencies & Assumptions

- [x] CHK015 - Are out-of-scope items (`run-all`, the run's output location) named explicitly? [Scope, Spec Assumptions]
- [x] CHK016 - Is the no-owner-HOLD assumption recorded with its source? [Assumption, Spec Assumptions]
