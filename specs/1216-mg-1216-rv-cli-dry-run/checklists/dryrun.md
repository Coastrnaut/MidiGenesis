# Dry-run Requirements Checklist: real_validation CLI dry run (MG-1216)

**Purpose**: requirements quality for the no-send CLI dry run
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

`[x]` = reviewer judged the requirement text adequate (reviewed by the feature agent, autonomous run).

## No-send guarantee

- [x] CHK001 Is "nothing started" stated in observable terms (process, chain, send, wire log, cell record, checkpoint)? [Completeness, Spec §FR-001, §FR-006]
- [x] CHK002 Is the failure outcome of a dry run that did send defined? [Exception Flow, Spec §FR-006]
- [x] CHK003 Is the no-process guarantee measurable? [Measurability, Spec §SC-001, US1 scenario 2]

## Listed content

- [x] CHK004 Are the command lines (single-turn and loop) and bridge wiring required in the plan? [Completeness, Spec §FR-002]
- [x] CHK005 Are per-cell turn, output, time and process bounds all named? [Completeness, Spec §FR-003]
- [x] CHK006 Is the content of the tool list defined for fullsong and aisong loops? [Clarity, Spec §Clarifications]
- [x] CHK007 Is it stated that no prompt text appears in the plan? [Privacy, Spec §FR-002, §Clarifications]

## Estimates

- [x] CHK008 Is the estimate formula and its label defined? [Clarity, Spec §Clarifications]
- [x] CHK009 Is it stated that estimates are never booked and no share refusal applies? [Consistency, Spec §FR-004]

## Refusals

- [x] CHK010 Are refusal exit codes and the absence of dry-run.json on refusal specified? [Exception Flow, Spec §FR-008]
- [x] CHK011 Are API-key and flag refusals covered as edge cases? [Coverage, Spec §Edge Cases]

## API non-regression

- [x] CHK012 Is the API dry plan explicitly kept unchanged apart from the backend field? [Consistency, Spec §FR-007]
