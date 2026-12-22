# Taste Requirements Quality Checklist: MG-2601

**Purpose**: Requirements quality for take bindings, the taste model and provenance labels
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Note: `[x]` means the reviewer judged the requirement text adequate, not that code is done. `/speckit-implement` reads
checklist state but does not change markers.

## Bindings

- [x] CHK001 - Is it stated that a binding uses the order file's declared position, not a list index? [Clarity, Spec §Clarifications, US1-2]
- [x] CHK002 - Are refusals defined for unknown, reused and missing positions and takes, each with its code? [Completeness, Spec §US1-3..5]
- [x] CHK003 - Is a malformed order file defined (schema, fields, duplicate positions)? [Clarity, Spec §US1-6]
- [x] CHK004 - Is the no-binding route stated as unchanged MG-632 output? [Consistency, Spec §FR-003]
- [x] CHK005 - Is the handling of unbound positions defined? [Edge Case, Spec §Edge Cases, FR-002]

## Taste model

- [x] CHK006 - Is the model (ridge, penalty, standardization, unpenalized intercept) stated? [Clarity, Spec §FR-004, Clarifications]
- [x] CHK007 - Is the prediction interval formula given? [Clarity, Spec §Clarifications]
- [x] CHK008 - Is a zero-width interval excluded in every case, including a perfect fit? [Edge Case, Spec §US3-1, Edge Cases]
- [x] CHK009 - Are feature mismatch refusals itemised (missing, extra, renamed, non-finite, zero spread)? [Completeness, Spec §US2-5, Edge Cases]
- [x] CHK010 - Is the minimum number of compared takes quantified? [Clarity, Spec §US2-6]
- [x] CHK011 - Is the prediction order defined, including ties? [Clarity, Spec §FR-005]
- [x] CHK012 - Is the agreement with a planted taste measurable (Spearman 0.8, coverage 70%)? [Measurability, Spec §SC-003]
- [x] CHK013 - Is the scale on which planted and learned strengths are compared defined? [Clarity, Spec §Clarifications]

## Provenance and uncertainty

- [x] CHK014 - Is the prediction label wording tied to the source provenance? [Clarity, Spec §US2-4, FR-006]
- [x] CHK015 - Is it stated that predictions never count as owner listening? [Completeness, Spec §FR-006]
- [x] CHK016 - Is the uncertainty interval of a ranked take defined (strength +/- 1.96 SE)? [Clarity, Spec §Terms]
- [x] CHK017 - Is the never-compared take's interval defined? [Edge Case, Spec §US3-2]

## Scope and tests

- [x] CHK018 - Is the chooser display stated as a separate studio-window split? [Scope, Spec §US3, Assumptions]
- [x] CHK019 - Are the five planted behaviours named? [Measurability, Spec §US4-1, FR-008]
- [x] CHK020 - Are no provider calls, no files written and synthetic-test-only fixtures stated? [Completeness, Spec §FR-008]
