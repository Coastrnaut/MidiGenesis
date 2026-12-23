# Flags Requirements Checklist: MG-4116

**Purpose**: Check that the requirements for refusing a Claude Code whose help lacks a needed flag are complete, clear and testable
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means a reviewer who did not write the spec judged the item met. `/speckit-implement` reads these marks and never changes them.

## Requirement Completeness

- [x] CHK001 - Does the spec say which required flags are needed for every call and which (`--mcp-config`, `--allowedTools`) only for calls that use tools? [Completeness, Spec §Clarifications, §FR-001] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 10 (reader EE at 4af90482cd))
- [x] CHK002 - Is "help that cannot be read" defined by its cases (no start, over 20 s, non-zero exit, only white space)? [Clarity, Spec §Clarifications] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 10 (reader EE at 4af90482cd))

## Requirement Clarity

- [x] CHK003 - Is the point where each path refuses stated (studio: when the send is prepared, before any preview or consent question, and at Send; factory: before anything is sent; in both before any call other than `--version` and `--help`)? [Clarity, Spec §FR-002] (wrong as worded, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 10: FR-002 (since fa9b436c29) puts the check at Start on the Run page and the command line; the item's and contracts/refusal.md's words are repaired as the reader wrote; open until a reader has seen them) -> still wrong on re-read at 3b12c77f11, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md "Re-reads": the tail applied to the factory too; moved into the studio's half as the reader wrote; open until a reader has seen it (right on second look, reader GG A2 at 63b4f22ff5, C:/GIT/MidiGenesis-tmp/rechecks/read-gg-repairs.md: spec.md FR-002 and the contract's last line)
- [x] CHK004 - Are the refusal code `cli.flags_missing` and the wording of both messages (named flags in table order; unreadable help with its reason) given, each ending "nothing was sent"? [Clarity, contracts/refusal.md] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 10 (reader EE at 4af90482cd))

## Requirement Consistency

- [x] CHK005 - Is the builder's last check (FR-008) consistent with the path checks: does the builder refuse a call without a help report too, except when the caller says openly that no help was asked for? [Consistency, Spec §FR-008, plan §Design 2] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 10 (reader EE at 4af90482cd))
- [x] CHK006 - Is mg_real_run's behaviour without `--cli-help` (no optional flag, source "no help read", the parent keeps the turn cap) stated and consistent with the optional-flag rule elsewhere? [Consistency, Spec §FR-005, §Clarifications] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 10 (reader EE at 4af90482cd))

## Acceptance Criteria Quality

- [x] CHK007 - Is the table comparison required in both directions (every flag on the fullest line is in the table, every table flag is on it), with a named planted fault (a removed table row) that it must catch? [Measurability, Spec §SC] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 10 (reader EE at 4af90482cd))

## Dependencies & Assumptions

- [x] CHK008 - Does the spec say that every test uses the planted stand-in only and that `claude` and live providers are never run? [Assumption, Spec §Assumptions] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 10 (reader EE at 4af90482cd))

## Added 2026-12-23 (after an independent reader's findings)

- [x] CHK009 - Does the spec name every place that starts a factory run on Claude Code (command line, Run page, Ask view) and demand the same refusal before anything is sent from each? [Completeness, Spec §FR-002, §US1 scenario 2] (wrong as worded, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 10: FR-002 demands the refusal before anything is sent, before the plan is shown only in the Ask view; the item's and contracts/refusal.md's words are repaired as the reader wrote; open until a reader has seen them) -> right on re-read at 3b12c77f11, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md "Re-reads"
- [x] CHK010 - Is it stated for how long the answer of a help holds, what counts as another program (file, launcher script) and what is asked again? [Clarity, Spec §FR-009, §Edge Cases] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 10 (reader EE at 4af90482cd))
- [x] CHK011 - Do the edge case of a kept answer and the edge case of a changed program file agree, with no wording left that lets an old answer serve a new file? [Consistency, Spec §Edge Cases, §Clarifications] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 10 (reader EE at 4af90482cd))
- [x] CHK012 - Is it stated what happens to the refused song, the run and the songs left when the program changes in the middle of a run? [Coverage, Spec §FR-010] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 10 (reader EE at 4af90482cd))
- [x] CHK013 - Does the rule for a call without any help report (refused, except for the caller that says openly that none was asked for) replace the older rule that CHK005 asks about, in spec, plan and data model alike? [Consistency, Spec §FR-008, plan §Design 2] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 10 (reader EE at 4af90482cd))
- [x] CHK014 - Is the behaviour of mg_real_run's tool loops without a confirmed `--max-turns` or `--resume` stated, with what the record says? [Completeness, Spec §FR-005] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 10 (reader EE at 4af90482cd))
- [x] CHK015 - Has each of FR-008 to FR-012 a measurable success criterion? [Measurability, Spec §SC-003 to §SC-008] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 10 (reader EE at 4af90482cd))
- [x] CHK016 - Is the time the studio's window may still stand still bounded, and is the case named? [Clarity, Spec §Clarifications, §FR-011] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 10 (reader EE at 4af90482cd))
