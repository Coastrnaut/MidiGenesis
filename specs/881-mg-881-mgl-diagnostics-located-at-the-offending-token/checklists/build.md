# Build Requirements Quality Checklist: MGL diagnostics located at the offending token

**Purpose**: Validate that the MG-881 requirements are complete, clear and testable before tasks and implementation
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contracts/token-locator.md](../contracts/token-locator.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean implementation is complete.

## Requirement Completeness

- [x] CHK001 - Are the six stages in scope named, and are the other stages (lex, parse, schema, lint, transaction) stated as unchanged? [Completeness, Spec §FR-001, Gap]
- [x] CHK002 - Is the census baseline recorded per stage and overall, with the source of per-code baselines named? [Completeness, Spec §Census baseline, Plan §Testing]
- [x] CHK003 - Is the regeneration of the census report specified (tool and mode, never by hand)? [Completeness, Spec §FR-005]
- [x] CHK004 - Do both stories have Given/When/Then scenarios, including the JSON-input case? [Coverage, Spec §US1, §US2]

## Requirement Clarity

- [x] CHK005 - Is "next to the offending token" defined with the census window rule? [Clarity, Spec §Clarifications]
- [x] CHK006 - Is it stated which fields may change (line, column, offset) and which may not (code, message, hint, severity, pointer)? [Clarity, Spec §FR-002]
- [x] CHK007 - Is the name-versus-value rule for parameter diagnostics stated? [Clarity, Spec §Edge Cases, Plan §Design]

## Requirement Consistency

- [x] CHK008 - Do the targets agree between the ledger acceptance, FR-006 and SC-001..SC-003 (overall 0.90, each stage 0.80, no code lower)? [Consistency]
- [x] CHK009 - Is the errors-only scope of the targets consistent between Clarifications, Edge Cases and FR-006? [Consistency]

## Acceptance Criteria Quality

- [x] CHK010 - Are the per-stage targets given as hit counts as well as rates, so a reviewer can verify them from the report? [Measurability, Spec §SC-002]
- [x] CHK011 - Does the anchored ctest line name all four tests of the ledger acceptance? [Traceability, Spec §SC-004]

## Edge Cases

- [x] CHK012 - Are documents without token positions (JSON, built in code) and statement-level causes covered? [Edge Case, Spec §Edge Cases, §FR-004]
- [x] CHK013 - Is the treatment of a code whose seeded span lies in another statement (`mgl.motif.too_deep`) stated with its reason? [Edge Case, Plan §Design, Gap]

## Constraints

- [x] CHK014 - Are Qt-free placement, no grammar or version change, and no effect on canonical JSON, formatter and document equality stated? [Spec §FR-003, §FR-009]
- [x] CHK015 - Is the golden change rule (locator fields only, change note with file and reason) stated with where the note lives? [Spec §FR-007, Plan §Golden change note]

## Dependencies and Assumptions

- [x] CHK016 - Are the frozen census seeds and scoring stated as an assumption the feature must not change? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.

- Review 2026-12-06: CHK001 needed the unchanged stages named in FR-001; CHK013 needed the `mgl.motif.too_deep` exception stated in the spec Edge Cases (it was plan-only). All 16 items met after those fixes.
