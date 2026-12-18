# Requirements Quality Checklist: No-LLM conformance companion

**Purpose**: Check the MG-3674 requirements before implementation. This checklist covers determinism, coverage,
no expected outcomes, the release gate, refusals and privacy.
**Created**: 2026-12-17
**Ownership**: `[x]` means the reviewer judged the requirement text adequate. It does not mean the work is
implemented.

## Requirement Completeness

- [x] CHK001 Is every directive family named, with its member types? [Completeness, Spec §FR-002]
- [x] CHK002 Are all boundary values listed with their numbers? [Completeness, Spec §FR-003]
- [x] CHK003 Are the five edit classes and their parameters defined? [Completeness, Spec §FR-004, contracts/nollm.md]
- [x] CHK004 Are all manifest fields listed, including the generator sha and the per-directive line? [Completeness,
  Spec §FR-005, data-model.md]
- [x] CHK005 Are all run-row fields listed for every stage? [Completeness, data-model.md]

## Requirement Clarity

- [x] CHK006 Is "no product report" defined as a stage that did not run, distinct from an empty findings list?
  [Clarity, data-model.md, Spec §Clarifications]
- [x] CHK007 Is `in_place` defined as a statement about the generator's catalogue, not about the product?
  [Clarity, research.md R2]
- [x] CHK008 Is the note-index mapping for edit plans stated exactly? [Clarity, contracts/nollm.md]
- [x] CHK009 Is the chart-seed derivation stated exactly? [Clarity, Spec §Clarifications, research.md R3]
- [x] CHK010 Is "generator sha" defined: what it covers, and what makes it change? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK011 Do the refusal codes and exit codes agree between the spec and the contract? [Consistency,
  Spec §FR-008, contracts/nollm.md]
- [x] CHK012 Are the forbidden-key lists the same in SC-004 and the data model? [Consistency]
  (Lead fix: SC-004 now refers to the data model's list.)
- [x] CHK013 Does the dialect and version rotation agree with SC-002's six pairs? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [x] CHK014 Is byte-reproducibility measurable (same seed and count give the same bytes, while a different seed
  changes at least one chart)? [Measurability, Spec §SC-001]
- [x] CHK015 Is coverage measurable as a set comparison against the catalogue? [Measurability, Spec §SC-002]
- [x] CHK016 Can the absence of expected outcomes be checked mechanically? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK017 Is a chart the reader refuses covered (rows still exist, and later stages are "no product report")?
  [Edge Case, Spec §Edge Cases]
- [x] CHK018 Are a tampered fixture and a missing fixture both covered? [Exception Flow, contracts/nollm.md]
- [x] CHK019 Is an output folder that is not empty covered, for both commands? [Edge Case, Spec §FR-009]
- [x] CHK020 Is an edit on a section or lane with no notes covered? [Edge Case, Spec §Edge Cases]

## Non-Functional, Privacy and Boundaries

- [x] CHK021 Is the ban on private data (the 400, Music's corpus, MidiGenesis-tmp and -out) stated? [Privacy,
  Spec §FR-006]
- [x] CHK022 Is the decision-208 guard against MidiGenesis-out stated? [Security, Spec §Edge Cases]
- [x] CHK023 Is it stated that tests never use the posted set's seed, and that releasing files is an operator step?
  [Boundary, Spec §Assumptions]
- [x] CHK024 Is the scale limit stated (count at most 5000)? [Non-Functional, Spec §Edge Cases]
- [x] CHK025 Are Qt-free placement and determinism constraints (no clock, no locale) stated? [Constraint, plan.md]

## Amendment 001

- [x] CHK026 Are the TAKE-bounds cases listed exactly, with field, value and the plain values of the other fields? [Completeness, amendments/001.md FR-A2]
- [x] CHK027 Is it stated that the class is opt-in, and that the default class's bytes and pin are unchanged? [Consistency, FR-A1, FR-A3]
- [x] CHK028 Is research's expectation ("whole chart refused with a named code") kept out of the requirements, so the runner only records? [Boundary, FR-A4]
