# Re-export and Census Requirements Checklist: MG-3680 amendment 001

**Purpose**: Check the quality of the re-export comparison and census requirements before planning tasks.
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means a reviewer judged that the requirement criterion is met. It does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 Are all five comparison facets named in the handoff specified, each with its recorded fields: hashes, conductor, tracks, ordered events and controls? [Completeness, Spec §FR-A03]
- [ ] CHK002 Is the behaviour defined when the archived MIDI or the chart cannot be read? [Gap, Spec §FR-A04]
- [ ] CHK003 Is the behaviour defined when writing a re-export file or census.tsv fails partway through? [Gap, Spec §FR-A05, §FR-A10]
- [ ] CHK004 Is every census population of action 27 (invalid, pending, revoked, copy, broad, mismatch, historical, cited) mapped to a label? [Completeness, Spec §FR-A06]
- [ ] CHK005 Is a disposition required for census rows that have no inputs to re-prove? [Completeness, Spec §FR-A08]

## Requirement Clarity

- [ ] CHK006 Is a "differing position" in the ordered-event comparison defined, including lists of unequal length? [Clarity, Spec §FR-A03]
- [ ] CHK007 Is "controls" defined as an explicit list of event types? [Clarity, Spec §FR-A03]
- [ ] CHK008 Is "credit only" defined by an exact rule rather than by judgement? [Clarity, Spec §FR-A03]
- [ ] CHK009 Is the census.tsv column order, separator, empty-value marker and escaping rule specified? [Clarity, Spec §FR-A10]

## Requirement Consistency

- [ ] CHK010 Do the census counts use the same unit (results, with one per attempt for songs) in the FRs, the success criteria and the data model? [Consistency, Spec §FR-A09, §SC-A03]
- [ ] CHK011 Are the new kinds consistent with the parent's exit codes, build identity and purpose rules? [Consistency, Spec §FR-A04]
- [ ] CHK012 Is the re-export id rule the same in the edge cases, the contract and the data model? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK013 Does every planted case in the success criteria have a stated expected reading? [Measurability, Spec §SC-A02]
- [ ] CHK014 Is "nothing written outside the report folder" stated so that it can be checked objectively? [Measurability, Spec §SC-A05]

## Scenario and Edge Case Coverage

- [ ] CHK015 Are a malformed archived MIDI and a chart that builds nothing both covered? [Coverage, Spec §Edge Cases]
- [ ] CHK016 Are refusal cases (unknown or repeated label, missing credit, missing reason, unsafe id) all listed as refusals before anything is written? [Coverage, Spec §FR-A06, §FR-A08]
- [ ] CHK017 Are revoked rows defined as re-proved without clearing their revocation? [Coverage, Spec §Edge Cases]

## Non-Functional Requirements

- [ ] CHK018 Is determinism stated: does the same plan on the same build give byte-identical outputs? [Gap]
- [ ] CHK019 Are the no-model, no-network, no-child-process and Qt-free constraints carried over? [Completeness, Spec §FR-A11]
- [ ] CHK020 Is it stated that the amendment changes no Music-lane rule or number? [Completeness, Spec §FR-A13]

## Dependencies and Assumptions

- [ ] CHK021 Is it stated who supplies the V1 credit text and the census plan for the real run, and who runs it? [Assumption, Spec §Assumptions]
- [ ] CHK022 Is the boundary with Music's score recomputation and Research's attestation stated? [Dependency, Spec §Assumptions]

## Notes

- `/speckit-implement` reads the checklist state but does not change the markers.
