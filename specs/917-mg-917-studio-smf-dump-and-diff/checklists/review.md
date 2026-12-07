# Requirements Review Checklist: `studio smf dump|diff|write` (MG-917)

**Purpose**: Unit tests for the requirements of MG-917 (CLI contract, determinism, equivalence inputs, condition 9,
error mapping) before tasks and implementation
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contracts/smf-cli.md](../contracts/smf-cli.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it says nothing about the code.

## Requirement Completeness

- [x] CHK001 Are the result keys of all three commands specified, including keys present only with options? [Completeness, Spec §FR-002..FR-006, Contract]
- [x] CHK002 Is the JSON form of every event kind defined, including SysEx and non-note channel events? [Completeness, Spec §Clarifications, Contract]
- [x] CHK003 Are all four write layouts defined with the Python writer each must match? [Completeness, Spec §FR-006]
- [x] CHK004 Is the drop-report behaviour defined both with and without `--drop-report`? [Completeness, Spec §FR-005]
- [x] CHK005 Are the keys the migrations will read listed for the key-presence test? [Completeness, Spec §FR-012, Contract]

## Requirement Clarity

- [x] CHK006 Is the note pairing rule (FIFO per channel and pitch, unmatched ignored, whole-tuple sort) stated unambiguously? [Clarity, Data model]
- [x] CHK007 Is the ppq scaling rule for notes and maps stated exactly (exact fractions, second file scaled to the first)? [Clarity, Spec §Edge Cases]
- [x] CHK008 Is the rounding rule of precision, recall and F1 defined (Python round to 6 places)? [Clarity, Spec §FR-005]
- [x] CHK009 Is "identical" defined per `--what` mode? [Clarity, Contract]
- [x] CHK010 Is the sort order of diff rows defined, including the track-less tempo and metre rows? [Clarity, Spec §FR-005]

## Requirement Consistency

- [x] CHK011 Do the exit codes in the spec (FR-009), the contract table and the acceptance scenarios agree? [Consistency]
- [x] CHK012 Is `--input` described the same way (the command's own file, never a song) in FR-001, the plan and the contract? [Consistency]
- [x] CHK013 Do the Clarifications and the FRs agree on the strict reader's refusals of malformed files? [Consistency, Spec §Clarifications, FR-009]

## Acceptance Criteria Quality

- [x] CHK014 Are the success criteria countable (fixture count, planted-edit count, pinned hashes per layout)? [Measurability, Spec §SC-001..SC-003]
- [x] CHK015 Is the CTest regex of the ledger acceptance named as a success criterion? [Measurability, Spec §SC-004]
- [x] CHK016 Does every user story have Given/When/Then scenarios and an independent test? [Acceptance Criteria]

## Scenario and Edge Case Coverage

- [x] CHK017 Are failure paths covered: missing file, malformed file, invalid JSON, decreasing ticks, existing output, dry run? [Coverage, Spec §FR-007, FR-009]
- [x] CHK018 Are Latin-1 track names, reader limits and out-of-range note values addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK019 Is the case of two files with different ppq or format covered for events, notes and maps? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK020 Is determinism specified (no clock, host, absolute path or random draw; canonical JSON)? [Non-Functional, Spec §FR-010]
- [x] CHK021 Is the Qt-free core constraint stated? [Non-Functional, Spec §FR-008]
- [x] CHK022 Is the size bound of accepted files stated? [Non-Functional, Spec §Clarifications]

## Equivalence and No-Peek (research conditions)

- [x] CHK023 Are the allowed input classes (D, S, P) named and registered sets excluded by path? [Coverage, Spec §FR-011, SC-005, Assumptions]
- [x] CHK024 Is the condition-9 rule (real studio fixtures with sha256 and a regeneration check) required, not only hand-built files? [Coverage, Spec §FR-012]
- [x] CHK025 Is the evidence log of the oracle run (script, inputs by class, per-field verdicts, path-map rows) named? [Traceability, Plan §Project Structure, Assumptions]
- [x] CHK026 Is it stated that the replaced Python stays unchanged in this feature? [Scope, Spec §FR-014]

## Dependencies and Assumptions

- [x] CHK027 Is predecessor MG-752 named and the regeneration of catalog, audit and client api required? [Dependency, Spec §FR-013, Assumptions]
- [x] CHK028 Are the development fixtures named by path and stated to be outside every registered set? [Assumption, Spec §Assumptions]

## Notes

- Evaluated 2026-12-07 by the feature agent against spec.md, plan.md, data-model.md and contracts/smf-cli.md before analyze: 28/28 met, no spec or plan change needed.
