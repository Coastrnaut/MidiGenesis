# Re-export and Census Requirements Checklist: MG-3680 amendment 001

**Purpose**: Check the quality of the re-export comparison and census requirements before planning tasks.
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means a reviewer judged that the requirement criterion is met. It does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Are all five comparison facets named in the handoff specified, each with its recorded fields: hashes, conductor, tracks, ordered events and controls? [Completeness, Spec §FR-A03]
- [x] CHK002 Is the behaviour defined when the archived MIDI or the chart cannot be read? [Gap, Spec §FR-A04]
- [x] CHK003 Is the behaviour defined when writing a re-export file or census.tsv fails partway through? [Gap, Spec §FR-A05, §FR-A10]
- [x] CHK004 Is every census population of action 27 (invalid, pending, revoked, copy, broad, mismatch, historical, cited) mapped to a label? [Completeness, Spec §FR-A06]
- [x] CHK005 Is a disposition required for census rows that have no inputs to re-prove? [Completeness, Spec §FR-A08]

## Requirement Clarity

- [x] CHK006 Is a "differing position" in the ordered-event comparison defined, including lists of unequal length? [Clarity, Spec §FR-A03]
- [x] CHK007 Is "controls" defined as an explicit list of event types? [Clarity, Spec §FR-A03]
- [x] CHK008 Is "credit only" defined by an exact rule rather than by judgement? [Clarity, Spec §FR-A03]
- [x] CHK009 Is the census.tsv column order, separator, empty-value marker and escaping rule specified? [Clarity, Spec §FR-A10]

## Requirement Consistency

- [x] CHK010 Do the census counts use the same unit (results, with one per attempt for songs) in the FRs, the success criteria and the data model? [Consistency, Spec §FR-A09, §SC-A03]
- [x] CHK011 Are the new kinds consistent with the parent's exit codes, build identity and purpose rules? [Consistency, Spec §FR-A04]
- [x] CHK012 Is the re-export id rule the same in the edge cases, the contract and the data model? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK013 Does every planted case in the success criteria have a stated expected reading? [Measurability, Spec §SC-A02]
- [x] CHK014 Is "nothing written outside the report folder" stated so that it can be checked objectively? [Measurability, Spec §SC-A05]

## Scenario and Edge Case Coverage

- [x] CHK015 Are a malformed archived MIDI and a chart that builds nothing both covered? [Coverage, Spec §Edge Cases]
- [x] CHK016 Are refusal cases (unknown or repeated label, missing credit, missing reason, unsafe id) all listed as refusals before anything is written? [Coverage, Spec §FR-A06, §FR-A08]
- [x] CHK017 Are revoked rows defined as re-proved without clearing their revocation? [Coverage, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK018 Is determinism stated: does the same plan on the same build give byte-identical outputs? [Gap]
- [x] CHK019 Are the no-model, no-network, no-child-process and Qt-free constraints carried over? [Completeness, Spec §FR-A11]
- [x] CHK020 Is it stated that the amendment changes no Music-lane rule or number? [Completeness, Spec §FR-A13]

## Dependencies and Assumptions

- [x] CHK021 Is it stated who supplies the V1 credit text and the census plan for the real run, and who runs it? [Assumption, Spec §Assumptions]
- [x] CHK022 Is the boundary with Music's score recomputation and Research's attestation stated? [Dependency, Spec §Assumptions]

## Harness items (lead addition, US4)

- [x] CHK023 Are the required and optional harness item fields, and their defaults, listed in full? [Completeness, Spec §FR-A14]
- [x] CHK024 Is it unambiguous which faults refuse the plan and which quarantine only the item? [Clarity, Spec §FR-A14, §FR-A15]
- [x] CHK025 Is the order of checks defined (files and hashes before any re-judge), and is it clear that a failed check means no re-judge? [Clarity, Spec §FR-A15]
- [x] CHK026 Are the archived and current rule-set defaults named, and is the set of allowed rule sets stated? [Completeness, Spec §FR-A14, §FR-A16]
- [x] CHK027 Is "exactly as for factory records" tied to a named computation and fixed attempt options? [Clarity, Spec §FR-A16]
- [x] CHK028 Is the reasons comparison defined (sorted set of codes, not order or text)? [Measurability, Spec §FR-A17]
- [x] CHK029 Is it explicit that a rule change between rule sets is disclosed and never quarantines? [Consistency, Spec §FR-A17, Clarifications]
- [x] CHK030 Is the no-write guarantee for harness folders stated and measurable? [Measurability, Spec §FR-A16, §SC-A08]
- [x] CHK031 Is the harness list format defined (separator, header row, required and optional columns, how lists inside a cell are joined, path base)? [Completeness, Spec §FR-A18]
- [x] CHK032 Are refusals for bad lists defined (unreadable file, missing column, duplicate id), and is the item limit applied to rows? [Edge Case, Spec §FR-A18]
- [x] CHK033 Do re-export rows and census rows go through the same list path, with the folder-relative chart and MIDI and the hash check defined? [Consistency, Spec §FR-A18, §FR-A19]
- [x] CHK034 Is the case of a harness source that builds no MIDI covered? [Edge Case, Gap]
- [x] CHK035 Are the tests limited to planted folders, with every case named, and with no real songs? [Coverage, Spec §US4, §SC-A07]

## Notes

- `/speckit-implement` reads the checklist state but does not change the markers.
