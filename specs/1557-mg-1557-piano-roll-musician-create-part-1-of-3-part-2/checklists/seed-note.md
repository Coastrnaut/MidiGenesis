# Requirements Quality Checklist: MG-1557 seed note for unchanged pitches

**Purpose**: Check that the new seed note is defined, bounded and testable.
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

`[x]` means a reviewer judged the requirement-quality item met. It says nothing about implementation. `/speckit-implement` reads these markers but never changes them.

## Definitions

- [ ] CHK001 Is "the same pitch sequence" defined with its order and tie rule, and with what it ignores? [Clarity, Spec §Clarifications]
- [ ] CHK002 Is the new note text given word for word, with its suffix for a declared seed-limited engine? [Clarity, Spec §Clarifications]
- [ ] CHK003 Is it stated why the text names pitches rather than rhythm? [Clarity, Spec §Clarifications]

## Unchanged parts

- [ ] CHK004 Are the existing note texts that must not change listed (declared independent, measured independent, unknown, limited, empty)? [Completeness, Spec §FR-002]
- [ ] CHK005 Is it stated that no engine and no generated song changes? [Completeness, Spec §Assumptions]

## Refutation and plant

- [ ] CHK006 Is the reason the existing CAP-0181 AC1 test misses the ledger's failure case given with file and line? [Traceability, Spec §What is there]
- [ ] CHK007 Is the planted engine described so it moves only starts and keeps pitches? [Measurability, Spec §US1 scenario 1]
- [ ] CHK008 Is the planted copy of today's rule named with the scenario it must fail? [Measurability, Spec §US1 scenario 5]

## User's way and coverage

- [ ] CHK009 Is the command-line description named as the user's way, with the line it prints? [Coverage, Spec §FR-004]
- [ ] CHK010 Is the case "no built-in engine is rhythm-only" addressed for the command-line proof? [Gap, Plan §Design 4]
- [ ] CHK011 Are multi-run or failing-run engines covered (a run that fails keeps "seed effect unknown")? [Edge Case, Spec §Clarifications]

## Assumptions

- [ ] CHK012 Is "report, not force" marked as our reading, with what a different ruling would change? [Assumption, Spec §Assumptions]

## Notes

- Items stay open for the reviewer.
