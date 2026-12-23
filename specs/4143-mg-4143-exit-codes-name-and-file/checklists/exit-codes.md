# Exit Codes Requirements Quality Checklist: MG-4143

**Purpose**: Unit tests for the requirements of the refusal contract (codes, messages, no file written, MCP parity,
byte rule, planted faults) before tasks and implementation
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means a reviewer who did not write the spec judged the item met. Boxes are committed open (lead
ruling, 00-RULINGS.md line 48); `/speckit-implement` reads them but does not change them.

## Requirement Completeness

- [ ] CHK001 - Is every route of the re-check's gap G1 (melody track, MIDI track, strategy, dialect, lane) named in a requirement? [Completeness, Spec §FR-001]
- [ ] CHK002 - Are all five occurrences forms and each of their JSON inputs listed, so none is left to guess? [Completeness, Spec §Clarifications, §FR-003]
- [ ] CHK003 - Is "a file that is no chart" defined by observable properties of the file rather than by a reader's internals? [Completeness, Spec §FR-004]
- [ ] CHK004 - Are the refusals that must stay 5 enumerated (straddle, stale hash, wrong approval, a name that exists but is refused, chart rule problems)? [Completeness, Spec §FR-005]
- [ ] CHK005 - Is the requirement that a refused call writes no file stated for every route, not only the name routes? [Gap, Spec §US1.6]
- [ ] CHK006 - Are the new refusal codes (chart.extract.unreadable, chart.morph.strategy_name, chart.replace.dialect) named in the spec, since scripts and MCP clients read them? [Completeness, Spec §Clarifications]

## Requirement Clarity

- [ ] CHK007 - Is "names the value" precise about form (the value as typed, quoted, case kept)? [Clarity, Spec §FR-001]
- [ ] CHK008 - Is "a name that matches nothing" distinguished from "a name that exists but cannot be used" for each route? [Clarity, Spec §Clarifications]
- [ ] CHK009 - Is it clear which code a chart-morph request with an unknown dialect or lane gives, given that it is refused at the extraction step? [Clarity, Spec §US1.4-5]
- [ ] CHK010 - Is "naming the option" for the occurrences "not JSON" refusal specified (which option text appears)? [Clarity, Spec §FR-003]

## Requirement Consistency

- [ ] CHK011 - Are the exit numbers consistent with the usage line's table (2 bad argument, 3 not readable, 4 not understood, 5 rule)? [Consistency, Spec §Fault confirmed]
- [ ] CHK012 - Is the empty-file case consistent between chart-extract (4) and the occurrences inputs (4)? [Consistency, Spec §Edge Cases]
- [ ] CHK013 - Does keeping "no --track with several sounding tracks" at 5 conflict with MG-3749's "a missing required option is 2"? [Conflict, Spec §Clarifications]
- [ ] CHK014 - Is the chart-extract "section past the end" staying 5 consistent with MG-3765 and stated as such? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [ ] CHK015 - Does each P1 acceptance scenario name its planted fault? [Measurability, Spec §US1-US3]
- [ ] CHK016 - Are SC-001..SC-003 countable (n of n) and traceable to AC-1..AC-3? [Measurability, Spec §SC]
- [ ] CHK017 - Is AC-4's "scripts of ours that read these codes" turned into a check a reader can repeat (the search and its result)? [Measurability, Spec §US4, §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK018 - Are case differences, empty names and non-string strategy values covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK019 - Is a directory given as a file input covered (3, not 4)? [Edge Case, Spec §Edge Cases]
- [ ] CHK020 - Is the order of checks specified where two refusals could apply (a text file with a wrong --source-sha256)? [Gap, Spec §FR-004]
- [ ] CHK021 - Is the chart-morph lane form (chart, --dialect, --section, --lane) covered for the no-chart file? [Coverage, Spec §Edge Cases]

## Interfaces, Bytes and Dependencies

- [ ] CHK022 - Is MCP parity stated for each new code, and is "no schema change" stated? [Completeness, Spec §Clarifications]
- [ ] CHK023 - Is the byte rule for successful calls stated with its measure (the 26-row corpus)? [Measurability, Spec §FR-007, §SC-005]
- [ ] CHK024 - Are the out-of-scope commands and inputs (midi-export lineage, MIDI inputs, wrong-kind JSON) listed so a reader does not expect them fixed? [Boundary, Spec §Clarifications, §Assumptions]
- [ ] CHK025 - Are the protected items (MGL schema and grammar, instrumentForTrack, frozen hashes, deviations.md) stated as unchanged? [Assumption, Spec §Assumptions]

## Notes

- Commit with every box open. The author re-reads each item against the committed spec and fixes the spec where an
  item is not met; a reader who did not write it judges the boxes.
