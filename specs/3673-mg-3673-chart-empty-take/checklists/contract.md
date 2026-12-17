# Contract and Safety Checklist: Chart write explicit empty TAKE (MG-3673)

**Purpose**: Unit tests for the requirements of the empty TAKE grammar, request and report
**Created**: 2026-12-17
**Feature**: [spec.md](../spec.md)

Note: `[x]` means the reviewer judged the requirement text adequate, not that the code is done.

## Requirement Completeness

- [ ] CHK001 Is the exact grammar of the empty form, including the optional order clause and its position, specified? [Completeness, Spec §FR-001, contracts/empty-take.md]
- [ ] CHK002 Are all refusal cases of the reader (version, missing preserve, trailing note groups) listed? [Completeness, Spec §FR-001, US3]
- [ ] CHK003 Are all refusal codes of the request (`chart.write.notes`, `chart.write.empty`, `chart.write.version`) defined with their triggers? [Completeness, Spec §FR-003, §FR-004]
- [ ] CHK004 Is the content of each `emptied` entry (index base, fields, order) specified? [Completeness, Spec §FR-006, data-model.md]
- [ ] CHK005 Are the CLI option and the MCP schema changes both specified, including that `chart.morph` does not accept `empty`? [Completeness, Spec §FR-007]

## Requirement Clarity

- [ ] CHK006 Is "locked note" defined (a note that crosses a section edge) and is its treatment unambiguous? [Clarity, Spec §Background, §FR-002]
- [ ] CHK007 Is "version-gated" defined in terms of the chart's declared version and of older readers? [Clarity, Spec §Clarifications]
- [ ] CHK008 Is it clear which line an empty write edits (replace the existing take or insert after the section line)? [Clarity, Spec §FR-005]

## Requirement Consistency

- [ ] CHK009 Is the accidental-empty refusal in FR-004 consistent with US2 scenario 1 and the contract table? [Consistency]
- [ ] CHK010 Are the protection-record rules (MG-3619) stated to apply unchanged to empty writes, consistent with the existing write contract? [Consistency, Spec §FR-005]
- [ ] CHK011 Is the edge case about the section table consistent with the "no builder change" decision in research R3? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK012 Can SC-001 (other lanes and sections byte-identical) be measured objectively? [Measurability, Spec §SC-001]
- [ ] CHK013 Is SC-004 (existing chart tests unchanged) tied to named tests? [Measurability, Spec §SC-004, quickstart.md]

## Scenario and Edge Case Coverage

- [ ] CHK014 Is the re-extraction of an emptied section (nothing left to edit) specified? [Coverage, Spec §US1 scenario 3]
- [ ] CHK015 Is the ordered-lane case (an order clause kept on the empty line) covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK016 Is a new chart (no source) with `empty: true` addressed? [Edge Case, Spec §US2 scenario 3]

## Non-Functional, Dependencies and Assumptions

- [ ] CHK017 Is backward compatibility (old charts byte-identical, old readers refuse the line) stated as a requirement? [Non-Functional, Spec §FR-008, research R1]
- [ ] CHK018 Is the reliance on preserve extraction for `locked_notes` and `scope_sha256` documented as an assumption? [Assumption, Spec §Assumptions]
- [ ] CHK019 Is the exclusion of chart-replace (MG-3644) from this feature explicit? [Scope, Spec §Clarifications]
- [ ] CHK020 Is the use of synthetic fixtures only stated? [Assumption, Spec §Assumptions]
