# Requirements Quality Checklist: Factory model alias safety and identity (MG-3909)

**Purpose**: Unit tests for the requirements of MG-3909: consent, no silent switch, no resend, no send in
`factory models`, privacy of the person's `.claude` folder, byte identity of fixed-id arms, testability with planted fakes
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is the exact set of accepted aliases stated, with every other non-id named as refused, both at planning and on the command line? [Completeness, Spec §FR-001, §FR-002]
- [x] CHK002 - Are the places where the alias must be visible to the approving person (pinned arm, plan text, plan hash, label) each named? [Completeness, Spec §FR-003]
- [x] CHK003 - Is the field that records the answering model named for both alias and fixed-id arms? [Completeness, Spec §FR-004]
- [x] CHK004 - Is the run-folder state for the resolved model and its boundaries defined with its file name and fields? [Completeness, Spec §FR-006, Data Model]
- [x] CHK005 - Is the resume path after a boundary defined, including what consent records? [Completeness, Spec §FR-008]
- [x] CHK006 - Are the inputs `factory models` may read listed exhaustively, and the things it must never read or start named? [Completeness, Spec §FR-010, Contract factory-models]

## Requirement Clarity

- [x] CHK007 - Is "alias family" defined precisely enough to decide a match (prefix rule)? [Clarity, Spec §FR-005]
- [x] CHK008 - Is "likely resolution" defined by a deterministic rule (highest version, dated ids excluded)? [Clarity, Spec §FR-011, Clarifications]
- [x] CHK009 - Is the scan bound quantified (byte cap, chunking)? [Clarity, Spec §FR-010]
- [x] CHK010 - Is the pause code, exit code and the message shown to the person specified? [Clarity, Spec §FR-006, Contract arm-and-run]

## Requirement Consistency

- [x] CHK011 - Are the byte-identity rule for fixed-id arms (FR-012) and the record fields (FR-004) consistent, with no new field on fixed-id records? [Consistency, Spec §FR-004, §FR-012]
- [x] CHK012 - Is the studio path's alias refusal consistent with the factory route's opt-in? [Consistency, Spec §FR-002]
- [x] CHK013 - Do the clarification answers match the functional requirements (kept-as-delivered cell, folder-wide comparison, cli arms only)? [Consistency, Clarifications, §FR-006, §FR-014]

## Safety Rules Coverage

- [x] CHK014 - Is it stated that no cell is resent automatically after a boundary and that only `factory rerun` sends a cell again? [Coverage, Spec §FR-009]
- [x] CHK015 - Is it stated that no further cell starts while a boundary is pending, across new invocations and reruns? [Coverage, Spec §FR-007, §FR-014]
- [x] CHK016 - Is it stated that consent, the usage guard and no-silent-fallback are unchanged? [Coverage, Spec §FR-012]
- [x] CHK017 - Is the no-network, no-program-start and no-`.claude` rule for `factory models` stated as a requirement, not only an assumption? [Coverage, Spec §FR-010]

## Edge Case Coverage

- [x] CHK018 - Are an init line without a model, an out-of-family init model and parallel in-flight cells covered? [Edge Case, Spec §Edge Cases]
- [x] CHK019 - Is the unreadable or missing package case specified with its output and exit code? [Edge Case, Spec §FR-010, Contract factory-models]
- [x] CHK020 - Is a second change while a boundary is already pending covered? [Edge Case, Spec §Edge Cases]

## Acceptance Criteria Quality and Testability

- [x] CHK021 - Can each acceptance scenario be exercised with planted fakes only (fake claude with per-call fixtures, planted package files)? [Measurability, Spec §User Stories, Plan §Testing]
- [x] CHK022 - Are the success criteria countable (0 starts after a change, 0 resends, 0 programs started)? [Measurability, Spec §SC-001..SC-004]
- [x] CHK023 - Are the evidence tests named (core.factory_model_alias, cli.factory_model_alias) with the regression set? [Traceability, Quickstart]

## Dependencies & Assumptions

- [x] CHK024 - Is the assumption that the CLI accepts `--model opus` and reports the full id in its init line recorded with its source? [Assumption, Spec §Assumptions, Research R1]
- [x] CHK025 - Is the interaction with the existing CLI-version rule (a new CLI version is a new arm label) documented? [Dependency, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change it.
- Review 2026-12-22 (feature agent): all 25 items met after three spec fixes: FR-007 names `factory interleave` starts
  too; FR-012 and FR-014 reordered and split onto clean lines; the CLI-version assumption corrected (the host refuses
  another version with `factory.cli_version`, so a CLI update means a new arm file, not a code change).
