# Secrets and truthful money words checklist (MG-4535)

**Purpose**: unit tests for the requirements of what the keys window claims and what keys commands print
**Created**: 2026-12-24
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the reviewer found the requirement well written; it says nothing about the code.

## Requirement Completeness

- [x] CHK001 - Are both halves stated: what the ring governs and what governs the studio's own sends? [Completeness, Spec §FR-001] (reader a718, 2026-12-24: right)
- [x] CHK002 - Are all three ledger states (empty, past stop, future stop) given their words? [Completeness, Spec §US1, contracts] (reader a718, 2026-12-24: right)
- [x] CHK003 - Are all `studio keys` commands, the ledger and logs in scope of "no key characters"? [Completeness, Spec §FR-004, Edge Cases] (reader a718, 2026-12-24: right)
- [x] CHK004 - Is the removed `masked` field named as a changed public contract with its schema? [Completeness, Spec §FR-007, Clarifications] (reader a718, 2026-12-24: right)

## Requirement Clarity

- [x] CHK005 - Is "no part of a key" measurable (4-character windows of every fixture key)? [Clarity, Spec §SC-001] (reader a718, 2026-12-24: right)
- [x] CHK006 - Is the budget's place named exactly as the person sees it? [Clarity, Spec §Clarifications] (reader a718, 2026-12-24: right)
- [x] CHK007 - Is the clock used for "past" defined? [Clarity, Spec §Clarifications] (reader a718, 2026-12-24: right)

## Requirement Consistency

- [x] CHK008 - Does the gap text's claim (ring not used by studio sends) agree with the window words and the Assumptions (no wiring)? [Consistency, Spec §The gap, Assumptions] (reader a718, 2026-12-24: right)
- [x] CHK009 - Do the import rows in the data model match US2 and FR-005? [Consistency, data-model] (reader a718, 2026-12-24: right)

## Scenario and Edge Case Coverage

- [x] CHK010 - Are short keys, duplicates and refused lines covered? [Coverage, Spec §Edge Cases, US2-2] (reader a718, 2026-12-24: right)
- [x] CHK011 - Is a later wiring of the ring named as a change that must update the words? [Coverage, Spec §Edge Cases] (reader a718, 2026-12-24: right)

## Non-functional

- [x] CHK012 - Is translatability of the summary stated? [Localization, Spec §Edge Cases] (reader a718, 2026-12-24: right)
- [x] CHK013 - Is it stated that caps, keys and sends do not change? [Spec §FR-006] (reader a718, 2026-12-24: right)

## User paths (B13.6)

- [x] CHK014 - Do the paths run the real window offscreen and the real binary with an isolated credential prefix? [Traceability, Spec §User paths] (reader a718, 2026-12-24: right)
- [x] CHK015 - Does each FR and SC name its test and planted fault? [Traceability, Spec §Tests and planted faults] (reader a718, 2026-12-24: right)

## Dependencies and promise texts

- [x] CHK016 - Are the promise texts for converge listed with their test? [Traceability, Spec §Assumptions] (reader a718, 2026-12-24: right)
- [x] CHK017 - Which public page names this behaviour, and does it change with this feature? [Gap] (reader a718, 2026-12-24: right)

## Notes

- `/speckit-implement` reads these markers and does not change them.
