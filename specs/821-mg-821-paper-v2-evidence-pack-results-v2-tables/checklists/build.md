# Build Requirements Quality Checklist: Paper v2 evidence pack, Results v2 tables

**Purpose**: Unit tests for the requirements of the `tables` renderer (rendering fidelity, determinism, every outcome,
read-only inputs, offline, exit codes) before tasks and implement.
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text to meet the item; it says nothing about the implementation.
Evaluated by the feature agent at the lead's request right after generation; notes name the fixes made to the spec,
plan or contract for items that failed on first reading.

## Requirement Completeness

- [x] CHK001 - Are the four table specs named, with what each one holds? [Completeness, Spec §FR-001]
- [x] CHK002 - Is every column a spec may use listed with its source? [Completeness, Spec §FR-003, Plan §Design 2]
- [x] CHK003 - Is the marker format of a fragment fully defined, including what the `lineage=` id is? [Completeness, Spec §FR-004] (fixed: FR-004 and plan step 4 define the id as `r6:table/<table-id>`, the MG-796 lineage record id)
- [x] CHK004 - Is the exact line format of numbers.md stated the same way in spec and plan? [Consistency, Spec §FR-004, Plan §Design 5] (fixed: FR-004 now gives the full `- E-NN/<field>: <!-- r6:num ... -->value` line)
- [x] CHK005 - Is the set of published numbers defined (which entries, which fields, order, duplicates)? [Completeness, Spec §FR-004] (fixed: plan step 5 said "with a result"; aligned to support/null/contrary, sorted, once)
- [x] CHK006 - Is "registered entry" defined? [Clarity, Spec §FR-005] (fixed: an entry of the experiments file)

## Requirement Clarity

- [x] CHK007 - Is the rounding rule specific (method, places per column, p threshold, missing value)? [Clarity, Spec §FR-003]
- [x] CHK008 - Is it stated whether the `< 0.001` threshold applies before or after rounding? [Clarity, Spec §Edge Cases] (fixed: tested on the recorded value, before rounding)
- [x] CHK009 - Is "entries that sample" tied to the evidence weights that print intervals? [Clarity, Spec §FR-003]
- [x] CHK010 - Is the content the sha256 is taken over defined (LF-normalised UTF-8 between the markers)? [Clarity, Spec §FR-004]
- [x] CHK011 - Is the reanalysis label given verbatim? [Clarity, Spec §FR-005]
- [x] CHK012 - Is cell escaping for `|` and line breaks specified so a row stays one row? [Clarity, Spec §Edge Cases] (fixed: edge case and plan step 4 added)

## Requirement Consistency

- [x] CHK013 - Do the exit codes agree between spec FR-006, edge cases and the CLI contract? [Consistency, Spec §FR-006, Contract] (fixed: schema, repeated id and unwritable output folder added to both)
- [x] CHK014 - Does the clarification "no manuscript diff" agree with FR-008 and the output list? [Consistency, Spec §FR-008]
- [x] CHK015 - Do the Holm-adjusted p source (family table) and FR-002's "no recomputation" agree? [Consistency, Spec §FR-002, §FR-003]

## Acceptance Criteria Quality

- [x] CHK016 - Can "every number equals its result value under the declared rounding" be checked by re-parsing the fragment? [Measurability, Spec §US1, SC-001]
- [x] CHK017 - Is determinism stated as byte identity, including a fresh output folder? [Measurability, Spec §US2, SC-002]
- [x] CHK018 - Is the failure the feature must make detectable (missing row, wrong number) stated as a scenario? [Measurability, Spec §US3-3]

## Scenario and Edge Case Coverage

- [x] CHK019 - Are all five outcome kinds covered, including not_run with no result folder? [Coverage, Spec §US3-1, SC-003]
- [x] CHK020 - Are inconsistent result folders (result vs manifest, wrong entry hash) covered? [Edge Case, Spec §Edge Cases]
- [x] CHK021 - Is the missing family table covered with its exit code and remedy? [Edge Case, Spec §Edge Cases]
- [x] CHK022 - Is it stated that nothing is written on a refusal? [Edge Case, Spec §FR-006, Contract] (fixed: FR-006 and contract say so)

## Non-Functional Requirements

- [x] CHK023 - Are read-only inputs and the never-written docs/lab/paper/ folder stated as testable outcomes? [Coverage, Spec §FR-002, §US1-3, SC-004]
- [x] CHK024 - Is the offline rule (no provider, network or studio call, 0 USD) stated? [Coverage, Spec §FR-002, Clarifications]
- [x] CHK025 - Is it stated that mock pipeline checks are never table rows? [Coverage, Spec §FR-008]

## Dependencies and Assumptions

- [x] CHK026 - Is the dependency on `claims holm` (MG-820) running first documented? [Dependency, Spec §Assumptions]
- [x] CHK027 - Is the pre-build boundary (synthetic fixtures until MG-769; real fragments rendered by MG-826) documented? [Assumption, Spec §Divergence note]
- [x] CHK028 - Is topic-table membership documented as data the research lead may change without code? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
