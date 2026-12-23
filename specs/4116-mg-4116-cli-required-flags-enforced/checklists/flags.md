# Flags Requirements Checklist: MG-4116

**Purpose**: Check that the requirements for refusing a Claude Code whose help lacks a needed flag are complete, clear and testable
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means a reviewer who did not write the spec judged the item met. `/speckit-implement` reads these marks and never changes them.

## Requirement Completeness

- [ ] CHK001 - Does the spec say which required flags are needed for every call and which (`--mcp-config`, `--allowedTools`) only for calls that use tools? [Completeness, Spec §Clarifications, §FR-001]
- [ ] CHK002 - Is "help that cannot be read" defined by its cases (no start, over 20 s, non-zero exit, only white space)? [Clarity, Spec §Clarifications]

## Requirement Clarity

- [ ] CHK003 - Is the point where each path refuses stated (studio: when the send is prepared and at Send; factory: after the program is found, before consent), before any preview, consent question or call other than `--version` and `--help`? [Clarity, Spec §FR-002]
- [ ] CHK004 - Are the refusal code `cli.flags_missing` and the wording of both messages (named flags in table order; unreadable help with its reason) given, each ending "nothing was sent"? [Clarity, contracts/refusal.md]

## Requirement Consistency

- [ ] CHK005 - Is the builder's last check (FR-008) consistent with the path checks, so that a call without a help report is not refused by the builder alone? [Consistency, Spec §FR-008, plan §Design 2]
- [ ] CHK006 - Is mg_real_run's behaviour without `--cli-help` (no optional flag, source "no help read", the parent keeps the turn cap) stated and consistent with the optional-flag rule elsewhere? [Consistency, Spec §FR-005, §Clarifications]

## Acceptance Criteria Quality

- [ ] CHK007 - Is the table comparison required in both directions (every flag on the fullest line is in the table, every table flag is on it), with a named planted fault (a removed table row) that it must catch? [Measurability, Spec §SC]

## Dependencies & Assumptions

- [ ] CHK008 - Does the spec say that every test uses the planted stand-in only and that `claude` and live providers are never run? [Assumption, Spec §Assumptions]
