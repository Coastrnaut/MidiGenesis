# Key Store Safety Checklist: Tests keep their made-up keys out of the computer's real key store

**Purpose**: Check that the requirements for the test key store and for the one real-store test are complete, clear and consistent
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: For an outside reader. `[x]` means that the reader found the requirement well written; it does not mean that the work is done.
Ticked on 2026-12-28 from the outside reader's report MidiGenesis-tmp/closeout/converge-4962-g13.md, part (f), read at 59f7266c53. CHK002 and CHK008 were met too, but
their text changed afterwards. CHK001, 007, 011, 012, 018 and 019 were not met.
CHK001, 007, 011, 012, 018 and 019 ticked on 2026-12-28 from the same report, section "Second reading", part (b), read at f9f01ec1e0. CHK002 and CHK008 were met too, but
FR-007 names the test-run mark since then; for the same reason CHK004 is open again. These three wait for another reading.
CHK002, 004 and 008 ticked on 2026-12-28 from the same report, section "Third reading", read at 2064f53f22.

## Requirement Completeness

- [x] CHK001 Are all tests that reach the real key store today named, with the store each one gets instead? [Completeness, Spec §Background, §FR-001]
- [x] CHK002 Is every setting that leads to a test store named, with its effect when it stands alone? [Completeness, Spec §FR-002, §FR-003]
- [x] CHK003 Is it stated what happens to a key that is not marked as made up, for adding and for importing? [Completeness, Spec §FR-004]
- [x] CHK004 Is the one way for a test to reach the real store specified, with what keeps it away from the person's keys? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK005 Is "made-up key" defined so that a real Claude key can never fit the definition? [Clarity, Spec §FR-004, §Key Entities]
- [x] CHK006 Is "only in the gate and in CI" defined by something that can be observed when the test starts? [Clarity, Spec §FR-006, §Clarifications]
- [x] CHK007 Is it clear what counts as "opens the real Windows store" in a test source? [Clarity, Spec §FR-010]

## Requirement Consistency

- [x] CHK008 Do FR-003 (refused without a test record) and FR-007 (the real-store setting) fit together without a gap or a contradiction? [Consistency, Spec §FR-003, §FR-007]
- [x] CHK009 Is "exactly one test" consistent with the separate clean-up step? [Consistency, Spec §FR-006, §FR-009]
- [x] CHK010 Is FR-011 (MG-4741 unchanged) consistent with the new decision about which store is opened? [Consistency, Spec §FR-011, Plan §Design]

## Acceptance Criteria Quality

- [x] CHK011 Can each success criterion be measured without looking into a real key store? [Measurability, Spec §SC-001 to §SC-006]
- [x] CHK012 Is it defined how a planted fault is shown without reaching a real store? [Measurability, Spec §SC-006]

## Scenario and Edge Case Coverage

- [x] CHK013 Are the ways a test can end (pass, fail, killed, timed out, whole suite killed) all covered, with who cleans up? [Coverage, Spec §US3, §FR-009]
- [x] CHK014 Is it specified whose entries the clean-up may delete, also when two runs overlap? [Coverage, Spec §FR-009, §Edge Cases]
- [x] CHK015 Are practice runs and paid runs of the paid-run tool told apart, with the store of each? [Coverage, Spec §FR-005]
- [x] CHK016 Are macOS and Linux covered, including what stays untested there? [Coverage, Spec §Edge Cases, §What this feature does not show]

## If the Test Settings Are Switched On

- [x] CHK020 Is it specified which key-ring records a key command may open while a test store is on, for every way to name one? [Completeness, Spec §FR-014, §US2]
- [x] CHK021 Does the promise "none of your own keys are shown or changed" hold in every row of the table, or is each exception named? [Consistency, Spec §If the test settings are switched on, §What this feature does not show]

## Dependencies and Limits

- [x] CHK017 Is it said plainly which risk remains when the whole suite is killed? [Assumption, Spec §What this feature does not show]
- [x] CHK018 Is the unchanged behaviour for people who use none of the settings a requirement that can be tested? [Completeness, Spec §FR-012]
- [x] CHK019 Is it clear which part of MG-4683's open task T019 this feature takes over? [Traceability, Spec §US3, §FR-008]
