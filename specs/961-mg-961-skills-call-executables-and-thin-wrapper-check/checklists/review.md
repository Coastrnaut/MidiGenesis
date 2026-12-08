# Requirements Review Checklist: Skills call the executables, and the thin-wrapper check (MG-961)

**Purpose**: Requirements-quality review of the skill command mapping, row O9, the thin-wrapper check, research
conditions 5 and 10, the OK-line rule, inputs, registration and the build split
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation
is done. `/speckit-implement` reads these markers and does not change them.

## Requirement Completeness

- [x] CHK001 Are all four skills and all seven family runbooks named as in scope? [Completeness, Spec §FR-001]
- [x] CHK002 Is every old command form mapped to a new one, including the r6-new-experiment run step (prereg form)? [Completeness, Plan command mapping]
- [x] CHK003 Is the O9 table required for every command path the skills call, with one planted case per listed exit code? [Completeness, Spec §FR-004, Contract O9]
- [x] CHK004 Is the retained set of the thin-wrapper check enumerated, with reasons and end conditions? [Completeness, Clarifications, Data model]
- [x] CHK005 Are the logic-site categories enumerated? [Completeness, Clarifications, Research R3]
- [x] CHK006 Is research condition 10 stated in full (emitter classes with file:line, old defaults kept, exit 5 naming key and file, fix-and-rerun, old silent defaults listed)? [Completeness, Spec §FR-009]
- [x] CHK007 Is research condition 5 stated (each studio.py raise on a skill path maps to the same exit and error code)? [Completeness, Spec §FR-010]
- [x] CHK008 Is the delivery into MG-960's section (O9 log, path-map rows) required? [Completeness, Spec §FR-014]

## Requirement Clarity

- [x] CHK009 Are report-only and enforce modes defined, with their output lines and who switches them? [Clarity, Spec §FR-006, Clarifications]
- [x] CHK010 Is "the old side" of the skills comparison pinned to a named revision? [Clarity, Clarifications]
- [x] CHK011 Is the treatment of exit code 1 stated with its reason? [Clarity, Edge Cases, Research R5]
- [x] CHK012 Is the difference between allowed wrapper work (argv, start, exit code, envelope) and a logic site defined? [Clarity, Clarifications, Edge Cases]

## Requirement Consistency

- [x] CHK013 Do the new skill lines agree with the op and run contracts of MG-951 and MG-956..MG-959 (verbs, options, MG_EVIDENCE_PYTHON; drift 2026-12-08: not MG_OP_PYTHON)? [Consistency, Plan, Contract]
- [x] CHK014 Is keeping the existing skill checks' names, labels and pass conditions consistent with T2? [Consistency, Clarifications]
- [x] CHK015 Is the transcript skill-hash change declared under rule 5.3 consistently in spec and plan? [Consistency, Spec §FR-005, Plan 5.3]

## Acceptance Criteria Quality

- [x] CHK016 Is the OK-line rule stated for both new CTests, each with a planted failing case and a FAIL regular expression? [Acceptance, Spec §FR-007, §FR-008]
- [x] CHK017 Are the success criteria countable (0 old lines, 4/4 skills, 100% O9 match, 1/1 planted)? [Measurability, Spec §SC-001..SC-005]

## Scenario and Edge Case Coverage

- [x] CHK018 Are old transcripts recorded with the old skill text covered (verify and replay unchanged)? [Edge Case, Spec Edge Cases]
- [x] CHK019 Is the absent-executable case covered (skip line, text still checked)? [Edge Case, Spec Edge Cases]
- [x] CHK020 Is `MG_EVIDENCE_PYTHON` unset covered (drift 2026-12-08: default python)? [Edge Case, Spec Edge Cases]

## Safety, Registration and Build Split

- [x] CHK021 Are allowed inputs stated (dev entry E01 dry path, dev transcripts, planted copies, synthetic experiments; never --bin-root, holdout, backup or sealed briefs; no walk of out/)? [Safety, Spec §FR-011]
- [x] CHK022 Is the registration rule stated (frozen.json, pinned files, deviation-log registration rows byte-unchanged; no Python under scripts/experiments edited)? [Registration, Spec §FR-012]
- [x] CHK023 Is the build split stated (thin-wrapper check needs no target; skills test only where midigenesis_ws and mg_evidence exist; mg_evidence Qt-free, no network)? [Build split, Spec §FR-013]

## Dependencies and Assumptions

- [x] CHK024 Are the predecessors (MG-950..952, MG-956..959, MG-960) and the stop-before-implement rule documented? [Dependency, Spec Assumptions]
- [x] CHK025 Is it stated that the client usage (`from studio import Client`) stays because the client is retained Python? [Assumption, Spec §FR-001]

## Notes

- Review 2026-12-07: 25/25 met after one fix. CHK003: the op run exit-7 cell was vague ("as op run's refusal
  table"); the contract now names the first exit-7 refusal row of MG-956's op run table, recorded in the log.
