# Latency Requirements Checklist: Provider latency excludes the key lookup

**Purpose**: Unit tests for the requirements of MG-1356 (what is excluded, several attempts, failure paths, privacy of the
lookup figure, mock-only check, planted early timer)
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Are all recorded latency figures that must exclude the lookup named (audit record, studio status)? [Completeness, Spec §FR-002, §FR-003]
- [x] CHK002 - Is the case of several attempts in one request covered? [Completeness, Spec §FR-004]
- [x] CHK003 - Is the value of the lookup time defined for routes that read no key? [Completeness, Spec §Edge Cases]

## Requirement Clarity

- [x] CHK004 - Is the latency figure defined exactly (span minus lookup, never below 0)? [Clarity, Spec §FR-002]
- [x] CHK005 - Are the delay and threshold in the acceptance scenarios given as figures? [Measurability, Spec §US1, §SC-001]

## Requirement Consistency

- [x] CHK006 - Is it consistent that the compatible adapter's own transport time is left unchanged while the chain and audit figures change? [Consistency, Spec §Clarifications]
- [x] CHK007 - Is "no new audit field" (Assumptions) consistent with FR-005 (lookup time never written)? [Consistency, Spec §FR-005, §Assumptions]

## Scenario Coverage

- [x] CHK008 - Are failure paths after the key read (HTTP error, missing key) covered? [Coverage, Spec §US2, §Edge Cases]
- [x] CHK009 - Are refusals before the key read (consent, offline, policy) covered? [Coverage, Spec §US2-2]
- [x] CHK010 - Is the planted early-timer failure defined so the check can detect it? [Coverage, Spec §US1-3, §SC-002]

## Privacy and Dependencies

- [x] CHK011 - Is it stated that the lookup time is not stored, logged, transcribed or shown? [Privacy, Spec §FR-005]
- [x] CHK012 - Is the check limited to mocks and fake servers on this computer with no real key? [Privacy, Spec §FR-006]
- [x] CHK013 - Is the out-of-scope route (Claude Code CLI) named with its reason? [Scope, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
