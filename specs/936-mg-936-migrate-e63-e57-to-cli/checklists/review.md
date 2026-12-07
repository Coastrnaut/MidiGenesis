# Requirements Review Checklist: E63 and E57 migration (MG-936)

**Purpose**: Review the E63/E57 migration requirements against research's equivalence checklist (conditions 1-9, row
O10, section 5.5, the E63 and E57 rows, T3), B1/B2, sealed-brief custody and the no-provider rule
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied, not that code is done.
`/speckit-implement` reads these markers and does not change them.

## Requirement Completeness

- [x] CHK001 - Are the run files of each entry whose byte identity is required named? [Completeness, Spec §US1-2, §US2-2, §SC-002]
- [x] CHK002 - Are the studio calls of both entries (argv, order, count, conditional follow-up calls) specified for row O10? [Completeness, Spec §FR-002]
- [x] CHK003 - Are the recorded-input refusals and their technical-failure record specified for both entries? [Completeness, Spec §FR-007]
- [x] CHK004 - Are the overridable constants of each entry listed and every other name refused? [Completeness, Spec §FR-008]
- [x] CHK005 - Are both equivalence reports' contents required (oracle commit, inputs and classes, per-field verdicts, census, failure paths, path-map rows)? [Completeness, Spec §FR-011]
- [x] CHK006 - Are the keys read from studio output named for the key-presence test? [Completeness, Spec §FR-010, data-model.md]

## Requirement Clarity

- [x] CHK007 - Are the E63 and E57 verdict rules stated precisely (text-stated only vs every stated attribute; 0.5 BPM; church-mode handling)? [Clarity, Spec §FR-003]
- [x] CHK008 - Is the E63 primary defined with its resamples, seed, margin, one-sided bound, p rule and rounding? [Clarity, Spec §FR-004]
- [x] CHK009 - Is the E57 random-plan requirement explicit that attempted plans are byte-identical to the old sequence? [Clarity, Spec §FR-006]
- [x] CHK010 - Is the argv comparison with temporary paths defined (shortened argv, old file names)? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK011 - Are the E57 input classes consistent between the clarifications, FR-012 and the Assumptions (S/P in the slot, class I proposed)? [Consistency]
- [x] CHK012 - Is "E63 MUST NOT load E57's script" consistent with the oracle exporting both old scripts? [Consistency, Spec §FR-001, §Clarifications]
- [x] CHK013 - Do the outcome branches in FR-004/FR-005 match the data-model outcome transitions? [Consistency, data-model.md]

## Acceptance Criteria Quality

- [x] CHK014 - Are SC-001..SC-005 objectively measurable (line counts, field counts, 6 of 6 failure cases, census, four named tests)? [Measurability, Spec §SC]
- [x] CHK015 - Do the named tests match the plan's acceptance regex for MG-936? [Acceptance Criteria, Spec §SC-005]

## Scenario Coverage

- [x] CHK016 - Are the pinned behaviours of both rows (sealed briefs never read; attribute rule and version of prompt_attributes.json; seed-2026 primary and seed-7 description) each given a scenario? [Coverage, Spec §US1-3, §US3-5]
- [x] CHK017 - Is a per-entry planted technical failure, not_estimable and not_run case required? [Coverage, Spec §US3-3]
- [x] CHK018 - Are the E63 T3 assertions required on the new code with a load-path-only change of the old tests (B2)? [Coverage, Spec §FR-009]
- [x] CHK019 - Are grammar naming per arm and the separation of parse misses from realisation misses required? [Coverage, Spec §US3-5]

## Edge Case Coverage

- [x] CHK020 - Are crash, refusal, no_text_attribute, no_seed, round1 grammar, fewer-than-2, E57-check-unavailable, sha256 mismatch, failed cell and skipped random-plan cases defined? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK021 - Is sealed brief text barred from steps.json and every file the analysis writes? [Privacy, Spec §FR-013]
- [x] CHK022 - Are provider and paid calls excluded, with LLM arms only from synthetic fixture cells and mocks never real models? [Security, Spec §FR-012]
- [x] CHK023 - Are out/r6-holdout, its backup and registered runs excluded? [Custody, Spec §FR-012]
- [x] CHK024 - Is the section 5.5 rule (recorded files need a manifest of the same run) stated? [No-peek, Spec §FR-007]

## Dependencies & Assumptions

- [x] CHK025 - Are the predecessors (MG-907, MG-909, MG-923; stats MG-899, MG-900, MG-902) and the wait before implementation documented? [Dependency, Spec §Assumptions]
- [x] CHK026 - Is it documented that corpus.py stays the source of holdout lookup and cell loading until G6? [Assumption, Spec §Assumptions]
- [x] CHK027 - Is the frozen text required byte-unchanged with `freeze --check`? [Assumption, Spec §SC-005]

## Notes

- Evaluate against spec.md, plan.md, research.md, data-model.md and contracts/ before /speckit-analyze.

## Review (2026-12-07)

27/27 met after two spec fixes: FR-003 names prompt_attributes.json (schema and sha256 pinned) as the source of the
attribute rule and version (CHK016); the Assumptions list the G7a stats predecessors (CHK025).

Recheck 2026-12-07 after the strict-reader FR (research condition 10): all items still met; the FR defines required vs optional from the emitter source with citations in the contracts, and adds one planted missing-required-key case per entry.
