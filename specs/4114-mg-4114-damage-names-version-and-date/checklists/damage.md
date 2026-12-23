# Damage Message Checklist: A damage message names the version and its date

**Purpose**: Unit tests for the requirements of MG-4114 (wording, placement, codes and exits, privacy, read-only)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.
Defaults (no interaction): depth Standard, audience reviewer, focus wording and placement.

## Requirement Completeness

- [ ] CHK001 - Are all places that show stored-object damage listed (command line, studio command/MCP, studio window)? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is every field of the added words named (number, id, date, names, part, count)? [Completeness, Spec §FR-001, §FR-002]
- [ ] CHK003 - Are the damage codes the feature applies to defined? [Gap, Contract]
- [ ] CHK004 - Is the case of an object no version uses specified? [Completeness, Spec §US2]

## Requirement Clarity

- [ ] CHK005 - Is "version number" defined so the same version always gets the same number? [Clarity, Spec §Clarifications]
- [ ] CHK006 - Is "newest" defined unambiguously across branches? [Clarity, Spec §FR-002]
- [ ] CHK007 - Is the date format and time zone fixed? [Clarity, Spec §FR-001]
- [ ] CHK008 - Are the part names fixed words, with an order when one version uses the object twice? [Clarity, Data model]
- [ ] CHK009 - Is "uses" defined (which links count)? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK010 - Do spec, data model and contract give the same word shape? [Consistency]
- [ ] CHK011 - Is the MCP place consistent with how MCP reaches stored songs (in-memory songs vs studio tools)? [Consistency, Research R6]
- [ ] CHK012 - Does FR-003 (append only) agree with the contract's `; <words>` placement? [Consistency, Spec §FR-003]

## Acceptance Criteria Quality

- [ ] CHK013 - Are SC-001..SC-003 countable without reading code? [Measurability, Spec §SC]
- [ ] CHK014 - Does each place have a named planted fault (hash only) that its test must catch? [Acceptance, Spec §SC-004]

## Non-Functional

- [ ] CHK015 - Is content excluded from the words stated (no score or plan text; names are the person's own)? [Privacy, Spec §FR-004]
- [ ] CHK016 - Is read-only behaviour stated, including that finding versions writes nothing? [Spec §FR-005]
- [ ] CHK017 - Is the cost bound of finding the versions stated? [Performance, Spec §Edge Cases, Plan]
- [ ] CHK018 - Is the failure to list versions specified with fixed words? [Edge Case, Spec §Edge Cases]

## Notes

- `/speckit-implement` reads these markers and does not change them.
