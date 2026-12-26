# Requirements Quality Checklist: MG-1557 seed note for unchanged pitches

**Purpose**: Check that the new seed note is defined, bounded and testable.
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

`[x]` means a reviewer judged the requirement-quality item met. It says nothing about implementation. `/speckit-implement` reads these markers but never changes them.

## Definitions

- [x] CHK001 Is "the same pitch sequence" defined with its order and tie rule, and with what it ignores? [Clarity, Spec §Clarifications] (reader acac, 2026-12-23: right)
- [x] CHK002 Is the new note text given word for word, with its suffix for a declared seed-limited engine? [Clarity, Spec §Clarifications] (reader acac, 2026-12-23: right)
- [x] CHK003 Is it stated why the text names pitches rather than rhythm? [Clarity, Spec §Clarifications] (reader acac, 2026-12-23: right)

## Unchanged parts

- [x] CHK004 (reader acac, 2026-12-23: right) Are the existing note texts that must not change listed (declared independent, measured independent, unknown, limited, empty)? [Completeness, Spec §FR-002]
- [x] CHK005 (reader acac, 2026-12-23: right) Is it stated that no engine and no generated song changes? [Completeness, Spec §Assumptions]

## Refutation and plant

- [x] CHK006 (reader acac, 2026-12-23: right) Is the reason the existing CAP-0181 AC1 test misses the ledger's failure case given with file and line? [Traceability, Spec §What is there]
- [x] CHK007 (reader acac, 2026-12-23: right) Is the planted engine described so it moves only starts and keeps pitches? [Measurability, Spec §US1 scenario 1]
- [x] CHK008 (reader acac, 2026-12-23: right) Is the planted copy of today's rule named with the scenario it must fail? [Measurability, Spec §US1 scenario 5]

## User's way and coverage

- [x] CHK009 (reader acac, 2026-12-23: right) Is the command-line description named as the user's way, with the line it prints? [Coverage, Spec §FR-004]
- [X] CHK010 (reader acac, 2026-12-23: wrong, US1 AS4 demanded a command-line line the plan may not deliver; AS4 repaired, awaits a new reading) Is the case "no built-in engine is rhythm-only" addressed for the command-line proof? [Gap, Plan §Design 4] (gate 4c review 2026-12-25: met on second look: spec.md US1 AS4 and Clarifications and plan.md Design 4 cover the case where no built-in engine is rhythm-only)
- [x] CHK011 (reader acac, 2026-12-23: right) Are multi-run or failing-run engines covered (a run that fails keeps "seed effect unknown")? [Edge Case, Spec §Clarifications]

## Assumptions

- [x] CHK012 (reader acac, 2026-12-23: right) Is "report, not force" marked as our reading, with what a different ruling would change? [Assumption, Spec §Assumptions]

## Notes

- Items stay open for the reviewer.
