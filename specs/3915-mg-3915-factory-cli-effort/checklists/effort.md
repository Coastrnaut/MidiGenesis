# Effort Control Requirements Checklist: MG-3915

**Purpose**: Requirements quality for the effort refusal, the record, the environment and test coverage
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text sufficient; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Are all three refusal reasons (unreadable, no flag, no level) named in the requirements? [Spec §FR-003]
- [x] CHK002 - Is it stated which factory commands refuse, and which start no program at all? [Spec §FR-003, Edge Cases]
- [x] CHK003 - Is the record field for the passed level defined, with its value when nothing was passed? [Spec §FR-005]
- [x] CHK004 - Is the unchanged max-turns behaviour stated explicitly? [Spec §FR-002]
- [x] CHK005 - Are the fake's planted listing variants enumerated? [Spec §FR-007, Contract §Fake]

## Requirement Clarity

- [x] CHK006 - Is "the levels the help lists" defined precisely (where the list sits, which words count)? [Spec §FR-002, Edge Cases]
- [x] CHK007 - Is "could not be read" defined (empty text, non-zero exit, no start, time limit)? [Contract §Factory refusal]
- [x] CHK008 - Is the position of `--effort` in the full argument list specified? [Contract §Command line]

## Requirement Consistency

- [x] CHK009 - Do the studio rule (keep not_controlled_by_cli) and the factory rule (refuse) agree without overlap? [Spec §US2, Edge Cases]
- [x] CHK010 - Is the refusal's place (before consent and any send) the same in the spec and the contract? [Spec §FR-003, Contract]

## Scenario & Edge Case Coverage

- [x] CHK011 - Is the arm-without-effort case covered for both a readable and an unreadable listing? [Spec §US1.3, §US2.2]
- [x] CHK012 - Are CRLF listings and unknown level words addressed? [Spec §Edge Cases]

## Non-Functional (security, privacy)

- [x] CHK013 - Is it stated that the help question sends no prompt and follows the live-call refusal and time limits? [Spec §FR-001]
- [x] CHK014 - Is the environment rule stated for both the parent and the extra variables? [Spec §FR-006]
- [x] CHK015 - Is it stated that no test runs the real Claude Code? [Spec §Assumptions]

## Acceptance Criteria Quality

- [x] CHK016 - Are the success criteria countable (levels, planted listings, unchanged hashes)? [Spec §SC-001..SC-004]
- [x] CHK017 - Is the "only difference" acceptance check defined against a named baseline (the same cell, no effort)? [Spec §US1.1]
