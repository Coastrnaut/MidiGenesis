# Requirements Quality Checklist: lint agrees with validate, merge grant (MG-4121)

**Purpose**: Unit tests for the requirements of MG-4121 (agreement rule, duplicates, unchanged answers, grant refusals,
planted faults, privacy)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means a reader judged the requirement quality met; it does not mean the code is done. Every box starts open.

## Requirement Completeness

- [x] CHK001 Is the plan check lint must agree with named exactly, including whether its engine stage counts? [Completeness, Spec §Clarifications, §FR-001] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at cf0460ec29)
- [x] CHK002 Are the fields a copied validate error carries in a lint finding all listed (rule, severity, line, column, path, message, hint, and the empty track, section and theme)? [Completeness, Spec §FR-001, data-model] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at cf0460ec29)
- [x] CHK003 Is the effect on `errors`, `warnings` and `ok` stated for a plan with validate errors? [Completeness, Spec §FR-002] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at cf0460ec29)
- [x] CHK004 Are both grant refusals (archived branch, option given twice) given an exit code, a message and the "before serving, nothing on output" condition? [Completeness, Spec §FR-004, §FR-005, US4] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at cf0460ec29)

## Requirement Clarity

- [x] CHK005 Is "the same problem" for the no-duplicate rule defined by observable fields (code, line, column)? [Clarity, Spec §Clarifications, §FR-001] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at cf0460ec29)
- [x] CHK006 Is "valid plans answer as today" defined against a stated reference (the handler before this change) and the fields compared? [Clarity, Spec §FR-003, contract] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at cf0460ec29)
- [x] CHK007 Are "invalid fixtures" defined as a set that can be listed (which folders, chosen by asking validate)? [Clarity, Spec §Assumptions, §SC-002] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at cf0460ec29)
- [x] CHK008 Is "given twice" defined to cover the same name twice as well as two names? [Clarity, Spec §FR-005] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at cf0460ec29)

## Requirement Consistency

- [x] CHK009 Do FR-001 (errors only) and the edge case "warnings do not make lint fail" agree with the warning count staying unchanged? [Consistency, Spec §FR-001, §Edge Cases] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at cf0460ec29)
- [x] CHK010 Does "one strict compile per call" in the plan agree with the clarification that the plan check replaces lint's own engine run? [Consistency, plan §Technical Context, Spec §Clarifications] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at cf0460ec29)
- [x] CHK011 Is the archived-branch message in the contract the same as the spec's "the message it gives for a missing branch"? [Consistency, Spec §FR-004, contract] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at cf0460ec29)
- [x] CHK012 Does FR-006 (schema unchanged) agree with the findings bound clarification and the data model? [Consistency, Spec §FR-006, §Clarifications] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at cf0460ec29)

## Acceptance Criteria Quality

- [x] CHK013 Is each success criterion a count with a stated denominator (3 of 3, 0 of all, 0 differences, 1 of 1 and 2 of 2)? [Measurability, Spec §SC-001..SC-004] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at cf0460ec29)
- [x] CHK014 Does each ledger acceptance item (AC-1..AC-4) map to a user story scenario and a success criterion? [Traceability, Spec §Input, US1-US4] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at cf0460ec29)
- [x] CHK015 Is a planted fault named for each acceptance item, and is it shown to be caught by the corpus or case it protects? [Measurability, Spec US1 sc. 3, US4 sc. 3, research R6] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at cf0460ec29)

## Scenario and Edge Case Coverage

- [x] CHK016 Are plans that do not parse and plans over the size limit stated to keep today's answer? [Coverage, Spec §Edge Cases, contract] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at cf0460ec29)
- [x] CHK017 Is the plan that fails only in the engine stage stated to answer as before (same errors, same flags)? [Coverage, Spec §Edge Cases, research R3] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at cf0460ec29)
- [x] CHK018 Is the over-the-bound case (more errors than the list holds) given an answer for `ok`, `errors` and the list? [Edge Case, Spec §Edge Cases] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at cf0460ec29)
- [x] CHK019 Is a plan with both lint findings and validate errors covered (both listed, ordered or not)? [Coverage, Spec §Edge Cases] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at cf0460ec29)

## Non-Functional, Privacy and Scope

- [x] CHK020 Is it stated that the tool stays read-only, sends nothing outside the process and adds no new inputs? [Non-Functional, plan §Constitution Check] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at cf0460ec29)
- [x] CHK021 Is it stated that no diagnostic code, grammar or schema changes, and that the command-line and studio paths are left as they are, with the reason? [Scope, Spec §Assumptions, plan §Structure Decision] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at cf0460ec29)
- [x] CHK022 Is the launch test's change to its temporary workspace limited to its own folder, and is that recorded as an assumption? [Assumption, research R4] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at cf0460ec29)
- [x] CHK023 Are the do-not-touch files of the fault brief shown not to be among the edited files? [Dependency, plan §Project Structure] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at cf0460ec29)

## Notes

- `/speckit-implement` reads these boxes but does not change them.
