# Requirements Quality Checklist: Theory oracle parity and consumers (MG-1050)

**Purpose**: Unit tests for the requirements of whole-set parity and the consumer switch (grid, fallback, pre-checks,
non-vacuity, consumer switch, failure propagation, run-window deferral, shared-file order)
**Created**: 2026-12-09
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied, not that code exists.
Defaults taken (no interaction): depth standard, audience reviewer.

## Requirement Completeness

- [x] CHK001 Is the parity grid fully defined (passage sets, versions per set, profiles, run count)? [Completeness, Spec §Clarifications, §FR-001]
- [x] CHK002 Are both pre-checks (development manifests, the reference's frozen list) required with their failure behaviour? [Completeness, Spec §FR-003]
- [x] CHK003 Are AC05 and AC06 each mapped to named tests? [Completeness, Spec §Acceptance-to-test map]
- [x] CHK004 Are the crosswalk/invariant-map changes for E51/E52 specified (which file, which rows, which values)? [Completeness, Spec §FR-010]

## Requirement Clarity

- [x] CHK005 Is the fallback limited to named fields with a stated relative bound, declared before any run? [Clarity, Spec §FR-002]
- [x] CHK006 Is "byte-identical" defined on which stream (stdout; stderr first line for rejections)? [Clarity, Spec §FR-001, §FR-005]
- [x] CHK007 Is "synthetic replay passage" defined so it cannot be read as experiment output? [Clarity, Spec §US3, §Key Entities]
- [x] CHK008 Is "product link denied" tied to a concrete check? [Clarity, Spec §FR-009]

## Requirement Consistency

- [x] CHK009 Do run counts agree across clarifications, scenarios, FR and SC? [Consistency, Spec §US1 #1, §SC-001]
- [x] CHK010 Are timeouts consistent between spec, plan and quickstart? [Consistency, Spec §SC-005, Plan §Technical Context]
- [x] CHK011 Is the no-Python-change rule (FR-011) consistent with the plan's added oracle subcommand and test-program edit (not Python, not product)? [Consistency, Spec §FR-011, Plan research R3]

## Acceptance Criteria Quality

- [x] CHK012 Is non-vacuity measurable (per-switch count, 4/4 required)? [Measurability, Spec §FR-004, §SC-002]
- [x] CHK013 Are boundary pass and planted-failure outcomes countable (6/6, 2/2)? [Measurability, Spec §SC-004]
- [x] CHK014 Is the fallback count reported, with a target, so a silent rise is visible? [Measurability, Spec §SC-001]

## Scenario and Edge Case Coverage

- [x] CHK015 Are oracle failure modes for consumers specified (missing executable, non-zero exit, invalid JSON) with no silent skip? [Exception Flow, Spec §US2 #3, §US3 #2]
- [x] CHK016 Is the behaviour without Python defined for each test? [Edge Case, Spec §Edge Cases]
- [x] CHK017 Is the one-sided refusal case (one program refuses, the other does not) covered? [Edge Case, Spec §Edge Cases]

## Dependencies, Constraints and Assumptions

- [x] CHK018 Is the run-window deferral of the entry call sites stated with the files that must not change? [Constraint, Spec §FR-011, §Edge Cases]
- [x] CHK019 Is the shared-file order (S8 map rows, S11 governance list, MG-1049's Register.cmake) stated with its effect on scheduling? [Dependency, Spec §Assumptions, Plan §Structure Decision]
- [x] CHK020 Is the data boundary (committed files only; never out/, experiment outputs or the holdout) stated? [Constraint, Spec §FR-012]
- [x] CHK021 Is keeping the Python reference (not deleted) stated as a requirement? [Constraint, Spec §FR-011]

## Research protocol review (2026-12-09 via PM)

- [x] CHK022 Are divergence rows, their proposed classes and research's ruling role specified, with no silent edit of oracle, goldens or tolerances? [Completeness, Spec §FR-013]
- [x] CHK023 Is the shared fixture-generator input disclosed as a requirement on the log and the protocol? [Completeness, Spec §FR-014]
- [x] CHK024 Is the claim of a green parity result limited to port fidelity, with the frozen file list named? [Clarity, Spec §FR-014]
- [x] CHK025 Do the Assumptions and Clarifications agree that the fixture-generator ruling is made (no longer open)? [Consistency, Spec §Assumptions]

## Notes

- Evaluated before /speckit-tasks: 21/21 after fixes (CHK004 FR-010 names invariants.tsv rows and leaves entries.tsv; CHK006 stdout and rejection comparison; CHK011 and CHK019 shared files and the test-only subcommand in Assumptions; CHK016 boundary test without Python; research R7 wording fixed).
- Re-evaluated after the research protocol review (2026-12-09 via PM): 25/25; FR-013, FR-014, Clarifications and Assumptions agree.
