# Requirements Review Checklist: Runner failure stand-ins, recorded-input no-peek checks and the fixture regeneration test (MG-975)

**Purpose**: Unit tests for the requirements (O2/O3/O9 stand-ins, section 5.5 no-peek, regeneration, kit, T1/T2, input limits)
**Created**: 2026-12-08
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Is each of the four CTests named with its command, label, timeout and pass line? [Completeness, contracts/tests.md]
- [x] CHK002 Are all three failure modes named with the record each must leave (attempt line, listing line, empty file, result)? [Completeness, Spec §US1, §Assumptions]
- [x] CHK003 Are the no-peek list sources and their floors named? [Completeness, Spec §FR-002, §Clarifications]
- [x] CHK004 Are both refusal cases of the analysis command named with exit code and diagnostic code? [Completeness, Spec §FR-004]
- [x] CHK005 Is every kit item named with its file (template, mapping, residual check)? [Completeness, Spec §FR-006, §FR-007]

## Requirement Clarity

- [x] CHK006 Is "converted entry" defined for the residual check? [Clarity, Spec §Clarifications, §FR-006]
- [x] CHK007 Are the allow-list rules for each match class (sealed, manifest, recorded source) stated without overlap? [Clarity, Spec §FR-003]
- [x] CHK008 Is "volatile key" defined, with what may differ after blanking (nothing else)? [Clarity, Spec §FR-005, §Edge Cases]
- [x] CHK009 Is "today's record" of a failed call stated concretely rather than by reference? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [x] CHK010 Do the regeneration clarification and FR-005 agree on not_regenerated rows needing a reason? [Consistency]
- [x] CHK011 Does the platform scope of the start-failure mode agree between US1 scenario 3 and the clarifications? [Consistency]
- [x] CHK012 Does the T2 scope (no old harness, so registration only) agree with FR-008 and the assumptions? [Consistency]

## Acceptance Criteria Quality

- [x] CHK013 Are the success criteria countable (4/4 tests, 0 missed planted violations, 0 unreviewed copies, 0 unlisted folders)? [Measurability, Spec §SC-001..SC-004]
- [x] CHK014 Does every acceptance item of the round 7 plan (stand-ins, refusal, planted no-peek, stale fixture, residual site) map to a scenario? [Coverage, Spec §US1-US4]

## Scenario and Edge Case Coverage

- [x] CHK015 Are fail-closed cases covered (missing allow-list, short list, scan root outside tests/specs)? [Coverage, Spec §US2, §Edge Cases]
- [x] CHK016 Is a hang bounded by the call timeout with the CTest timeout as backstop only? [Edge Case, Spec §Edge Cases]
- [x] CHK017 Is the certificate mode's holdout refusal (links included, paths and hashes only) specified? [Edge Case, Spec §Edge Cases]

## Non-Functional, Privacy and Data Limits

- [x] CHK018 Are the input limits stated (D, S, P only; never registered mode, out/r6-holdout or its backup; CTest never walks out/)? [Coverage, Spec §FR-008, §Edge Cases]
- [x] CHK019 Are no-network and no-spend stated? [Coverage, Spec §FR-009]
- [x] CHK020 Is T1 (expected values hand-written, pinned or test-only hashing; allow-lists declared) stated for the C++ program? [Coverage, Spec §FR-008]
