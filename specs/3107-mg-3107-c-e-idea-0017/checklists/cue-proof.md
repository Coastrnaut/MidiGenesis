# Cue Proof Checklist: Album cue sheet and transitions proof

**Purpose**: Unit tests for the requirements of the cue-sheet cumulative proof (reviewer, standard)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it is not implementation progress.

## Requirement Clarity

- [ ] CHK001 - Is the independent length rule defined (what is measured, which tempo, rounding)? [Clarity, Spec §FR-002, Clarifications]
- [ ] CHK002 - Is "equal" defined with its precision (exact milliseconds)? [Clarity, Spec §FR-003]
- [ ] CHK003 - Is the written form the check reads named (JSON, and the CSV row rule)? [Clarity, Spec §FR-003]

## Requirement Completeness

- [ ] CHK004 - Are all validator rules listed: row count and order, starts, lengths, total, previews and their files? [Completeness, Spec §FR-003, §FR-005, data-model]
- [ ] CHK005 - Are the three planted runs each defined precisely enough to reproduce? [Completeness, Spec §FR-006]
- [ ] CHK006 - Is the expected file set of a transition preview (MIDI, audio, report) named? [Completeness, Spec §FR-005]

## Scenario and Edge Coverage

- [ ] CHK007 - Is the refused third transition (no next song) covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK008 - Is the unchanged album stated as a requirement? [Coverage, Spec §FR-007]

## Non-Functional

- [ ] CHK009 - Is temp-only audio (never in the repository) stated? [Spec §Edge Cases, §FR-004]
- [ ] CHK010 - Is determinism measurable (byte-identical second run)? [Measurability, Spec §SC-004]
- [ ] CHK011 - Are offline, no provider, no spend and no registry row stated? [Spec §FR-007, §FR-008]

## Traceability

- [ ] CHK012 - Is the evidence (test name and pass line) named? [Traceability, contract, quickstart]

## Notes

- `/speckit-implement` reads checklist state but does not change the markers.
