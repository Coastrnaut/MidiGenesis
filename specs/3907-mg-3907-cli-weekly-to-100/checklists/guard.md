# Guard Requirements Quality Checklist: MG-3907

**Purpose**: Validate the requirements for the 100% weekly stop and the parallel-processes test before implementation
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 - Is the new threshold stated as a single fixed value with its comparison (at or above) for both the studio guard and the factory? [Completeness, Spec §FR-001, §FR-002]
- [ ] CHK002 - Are all product surfaces that state the weekly stop enumerated (messages, help, guard line, settings panel, preview, consent wording, ask view, docs)? [Completeness, Spec §FR-004, §FR-005]
- [ ] CHK003 - Is the session-stop lifecycle (set by a 100% reading, cleared by a valid reading below 100%) specified? [Completeness, Spec §Clarifications]
- [ ] CHK004 - Are the unchanged rules listed explicitly so the change cannot be read as loosening them? [Completeness, Spec §FR-006]
- [ ] CHK005 - Is the treatment of gated spec folders and historical records that name 79% specified? [Completeness, Spec §FR-005, §Clarifications]

## Requirement Clarity

- [ ] CHK006 - Is "the account has nothing left" tied to an objective reading value (100%) rather than a provider response? [Clarity, Spec §Clarifications]
- [ ] CHK007 - Are the refusal code and exit code named so "unchanged" is checkable? [Clarity, Spec §FR-002, §US2]
- [ ] CHK008 - Is "song numbering stays unique per run" defined precisely (001..K once each, no gap or repeat)? [Clarity, Spec §Clarifications]
- [ ] CHK009 - Is the N = 20 inclusion rule quantified (a measured N = 5 time threshold)? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK010 - Do the user stories, FRs and success criteria use the same planted readings (78, 79, 95, 99 send; 100 stops)? [Consistency, Spec §US1, §FR-007, §SC-001]
- [ ] CHK011 - Is the weekly-only report case (no five-hour figure) consistent with MG-3769's rule under the new threshold? [Consistency, Spec §Edge Cases]
- [ ] CHK012 - Does the contract's guard-table order match the unchanged order of the passed feature? [Consistency, contracts/weekly-stop.md]

## Acceptance Criteria Quality

- [ ] CHK013 - Are success criteria countable (4 of 4 sends, 1 of 1 stop, 0 live mentions, N of N runs)? [Measurability, Spec §SC-001..SC-003]
- [ ] CHK014 - Is "no other assertion loosened" measurable against the existing tests? [Measurability, Spec §FR-007, §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK015 - Are boundary readings (99.99, exactly 100, outside 0..100) addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK016 - Is a stale reading on a stopped session addressed under the new wording? [Edge Case, Spec §Edge Cases]
- [ ] CHK017 - Is the outcome specified when the parallel test finds a shared-state defect? [Exception Flow, Spec §FR-009]

## Non-Functional: Privacy, Consent and No-Resend

- [ ] CHK018 - Are consent before the first call, no silent fallback or switch and no automatic resend stated as unchanged? [Security, Spec §FR-006]
- [ ] CHK019 - Is the API-key-variable refusal kept, and does the parallel test's environment requirement remove those variables? [Security, Spec §FR-006, §US4]
- [ ] CHK020 - Is the "no network" requirement for the parallel test stated with objective evidence (route and per-process fake records)? [Security, Spec §US4, §Clarifications]
- [ ] CHK021 - Is the ban on real `claude` and providers in every test stated? [Security, Spec §FR-010]

## Dependencies and Assumptions

- [ ] CHK022 - Are the predecessor features (MG-3588, MG-3656) and the CLAUDE.md amendment named? [Dependency, Spec §Assumptions]
- [ ] CHK023 - Is the source of the weekly figure ("Current week (all models)") stated as unchanged? [Assumption, Spec §Assumptions]

## Notes

- Items are reviewed against spec.md, plan.md and contracts/ before `/speckit-analyze`.
