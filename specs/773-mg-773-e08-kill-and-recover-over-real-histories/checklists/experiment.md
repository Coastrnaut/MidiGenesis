# Experiment Requirements Checklist: E08 kill-and-recover over real histories

**Purpose**: Validate that the E08 requirements are complete, clear and consistent with the preregistered entry
before tasks and implementation.
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the work is done.
`/speckit-implement` reads these markers and never changes them.

## Requirement Completeness

- [ ] CHK001 - Is the scripted history (operations, songs, number of steps, stopped step) fully defined and seeded? [Completeness, Spec §Clarifications]
- [ ] CHK002 - Are the entry's four stop targets (commit, autosave, promote, merge) each either covered or recorded as a deviation with its reason? [Completeness, Spec §Clarifications]
- [ ] CHK003 - Is the result's artefact (histories.json) and its location named? [Completeness, Spec §FR-004]
- [ ] CHK004 - Is the way a workspace is created stated, including that it is outside the studio command family? [Completeness, Spec §Assumptions]

## Requirement Clarity

- [ ] CHK005 - Is "accepted revision" defined in observable terms? [Clarity, Spec §Clarifications]
- [ ] CHK006 - Is "lost or corrupted" defined, including a workspace that never reopens? [Clarity, Spec §Clarifications]
- [ ] CHK007 - Is "uniformly in time" made concrete (interval and its reference duration)? [Clarity, Spec §Clarifications]
- [ ] CHK008 - Is partial-write detection defined with its three states and its rate formula? [Clarity, Spec §Clarifications]
- [ ] CHK009 - Is recovery time defined with its start and end moments and its summary statistics? [Clarity, Spec §US2]

## Requirement Consistency

- [ ] CHK010 - Do the outcome rules agree between FR-005, Clarifications and the acceptance scenarios? [Consistency, Spec §FR-005]
- [ ] CHK011 - Is the missed-kill treatment consistent between Edge Cases and the denominator of the primary? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK012 - Is each success criterion measurable, including the anchored ctest line? [Measurability, Spec §SC-004]
- [ ] CHK013 - Do the acceptance scenarios cover support, contrary and not_estimable? [Coverage, Spec §US1]

## Edge Cases, Non-Functional, Dependencies

- [ ] CHK014 - Are crashes of non-stop calls and recovery timeouts given a defined exclusion rule? [Edge Case, Spec §Edge Cases]
- [ ] CHK015 - Are offline, no-provider and 0 USD constraints stated, and the runner addition named as the only non-studio call? [Non-Functional, Spec §FR-007]
- [ ] CHK016 - Are the dependencies on MG-769 and MG-721 and the open run-of-record task stated? [Dependency, Spec §Divergence note]
- [ ] CHK017 - Is it stated that the stop is a process kill, not a power cut, so the paper wording stays bounded? [Assumption, Spec §Assumptions]
