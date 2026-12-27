# Kept-Reply Checklist: MG-4067

**Purpose**: Unit tests for the requirements of keeping a complete Claude Code reply
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text satisfactory, not that code is done.

## Requirement Completeness

- [x] CHK001 Is "complete reply" defined so that a cut-off stream with some text does not count? [Completeness, research R2, Spec §FR-001]
- [x] CHK002 Are both limits (idle and wall) named for the kept-reply case? [Completeness, Spec §FR-001]
- [x] CHK003 Is the Cancel-after-result case specified with what is reported and what is saved? [Completeness, Spec §FR-002]
- [x] CHK004 Is Cancel before the result line specified as unchanged? [Completeness, Spec §US2]
- [x] CHK005 Is the cut-off case specified with what is reported and what is saved? [Completeness, Spec §FR-003, §FR-004]

## Requirement Clarity

- [x] CHK006 Are the record values (`reply_kept` and its two values, `stream_path`, `run_end`) named exactly? [Clarity, Spec §Clarifications, data-model]
- [x] CHK007 Is the place of the saved files given (provider folder, reply file, stream file)? [Clarity, Spec §Clarifications, contract]

## Requirement Consistency

- [x] CHK008 Does the contract table agree with FR-001..FR-004 for every run end? [Consistency, contracts/kept-reply.md]
- [x] CHK009 Is the existing cancel test's expectation (not ok after Cancel) consistent with FR-002? [Consistency, plan]

## Acceptance Criteria Quality

- [x] CHK010 Are SC-001..SC-004 countable (files, starts, sends)? [Measurability, Spec §SC]
- [x] CHK011 Is the planted fault named so that the acceptance test fails with it? [Measurability, Spec §FR-006]

## Scenario and Edge Coverage

- [x] CHK012 Are runs that ended by themselves and runs never started stated as unchanged? [Coverage, Spec §Edge Cases]
- [x] CHK013 Is a complete result that the stream marks as an error stated as a failure? [Coverage, Spec §Edge Cases]

## Non-Functional and Constraints

- [x] CHK014 Is "nothing is sent again by itself" stated with a count (one start per send)? [Spec §FR-005, §SC-004]
- [x] CHK015 Is the stand-in program (never the real program) required for the test? [Spec §FR-006]
- [x] CHK016 Is it stated that the saved files are local and never in the portable archive? [Spec §FR-004, §Assumptions]
- [x] CHK017 Which public page names this behaviour, and does it change with this feature? (open: added by the record builder, PM rule of 2026-12-23; a reader answers it) -> page right (docs/guides/privacy-security.md:188-200, it changes), one row wrong, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 23: the raw output is kept after a stopped call too; the row now says "after a failed or stopped call"; open until a reader has seen it (right on second look, reader GG A6 at 63b4f22ff5, C:/GIT/MidiGenesis-tmp/rechecks/read-gg-repairs.md: privacy-security.md:196 is cli_studio_route.cpp:97-107)

## Notes

- Review 2026-12-22 (builder): CHK001 failed first (the definition of a complete reply lived only in research R2);
  FR-001 now defines it. All other items were met as written.
