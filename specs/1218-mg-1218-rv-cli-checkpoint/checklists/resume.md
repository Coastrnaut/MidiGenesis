# Resume Requirements Checklist: real_validation CLI checkpoint and resume (MG-1218)

**Purpose**: requirements quality for CLI checkpoint, resume and attempt numbering
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

`[x]` = reviewer judged the requirement text adequate (reviewed by the feature agent, autonomous run).

## No-resend

- [x] CHK001 Is "uncertain" defined precisely (dispatched in an earlier process, no answer, not failed before start)? [Clarity, Spec §FR-003, §Edge Cases]
- [x] CHK002 Is the outcome of an uncertain loop (failure code, wire event, others continue) defined? [Completeness, Spec §FR-003, US1 scenario 2]
- [x] CHK003 Is the zero-process guarantee on resume measurable? [Measurability, Spec §SC-001]

## Replay identity

- [x] CHK004 Is the identity a saved loop must match (key, ordinal, request hash, tool names) stated? [Clarity, Spec §Clarifications, §FR-002]
- [x] CHK005 Is the divergence outcome defined with nothing served or started? [Exception Flow, Spec §FR-004]
- [x] CHK006 Is how staged state is rebuilt on replay, and its assumption, documented? [Assumption, Spec §FR-002, §Assumptions]

## Backend separation

- [x] CHK007 Is mixing backends across a checkpoint refused, including old checkpoints without a backend line? [Coverage, Spec §FR-007, §Edge Cases]

## Attempt numbering

- [x] CHK008 Are the attempt range, default, scope (both backends) and where it is recorded defined? [Completeness, Spec §FR-006]
- [x] CHK009 Is it stated that mg_real_run never chooses the attempt number? [Consistency with the key-switch rule, Spec §Clarifications]

## Recovery records

- [x] CHK010 Are the checkpoint line types and their fields defined? [Completeness, Spec §FR-001, plan data-model.md]
- [x] CHK011 Are resume counts reported in the result? [Observability, Spec §FR-008]
- [x] CHK012 Is single-turn CLI checkpoint behaviour stated as unchanged from the API replay? [Consistency, Spec §FR-005]
