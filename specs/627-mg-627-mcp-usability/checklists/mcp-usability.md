# MCP Usability Requirements Checklist: MCP usability (MG-627)

**Purpose**: Reviewer-owned unit tests for the requirements of MG-627 (completeness, clarity, consistency, coverage)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contracts](../contracts/mcp-usability.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the
implementation is done. `/speckit-implement` reads these markers and never changes them.

## Requirement Completeness

- [x] CHK001 - Is every scope item of EP-19 (activity map, failing gene, styles list, track ids, per-track scope, compact output, score labels, roman numerals, degenerate bands) mapped to at least one functional requirement? [Completeness, Spec §FR-001..FR-010]
- [x] CHK002 - Are the exact new output fields and their presence rules (always, when known, when attributable) specified for each changed tool? [Completeness, Contract C-1..C-9]
- [ ] CHK003 - Are the error codes and JSON pointer paths for each new input refusal specified? [Completeness, Spec §FR-006]
- [x] CHK004 - Is the content of the improved `mcp.evolve.no_candidate` message specified, including the case where a refusal cannot be attributed to a gene? [Completeness, Spec §FR-003, Edge Cases]
- [x] CHK005 - Is the review outcome for the degenerate calibrated bands (list of affected style/metric pairs and where it is recorded) required? [Completeness, Spec §FR-010]
- [x] CHK006 - Are evidence artefacts (logs, journey line, source revision) required? [Completeness, Spec §NFR-008]

## Requirement Clarity

- [x] CHK007 - Is "improves a corpus song" defined by a measurable fit transition (below/above → within) on a named metric with a calibrated, non-degenerate band? [Clarity, Spec §SC-001, Assumptions]
- [x] CHK008 - Is the 8-call count defined, including which calls count and why closing the session does not? [Clarity, Spec §Clarifications]
- [x] CHK009 - Is "degenerate band" defined with a numeric rule? [Clarity, Spec §Clarifications, §FR-010]
- [x] CHK010 - Is the bar numbering of the metric scope unambiguous relative to `score.notes` and evolve genes? [Clarity, Spec §Clarifications]
- [x] CHK011 - Is "active in a section" defined (onset in the section's tick window) rather than left to interpretation? [Clarity, Data model]
- [x] CHK012 - Is "compact" defined by exactly which fields are omitted and by a size target? [Clarity, Spec §FR-007, §SC-003]
- [x] CHK013 - Are roman numeral derivation rules (key in force, chromatic roots, case, inversions) stated? [Clarity, Spec §FR-009, Assumptions]

## Requirement Consistency

- [x] CHK014 - Is the backward-compatibility rule (only additive fields, old names kept) consistent across FR-007, FR-008 and the clarifications? [Consistency]
- [x] CHK015 - Are track identifiers consistent across `score.summary` (`index`, `id`), gate (`track_id`, `track_index`) and diagnose (`track`, `track_name`)? [Consistency, Spec §FR-001, §FR-005]
- [x] CHK016 - Do the score-label requirements use one vocabulary (`score` = 0..1 satisfaction, `metric_value` = metric value) in rank, search and compare? [Consistency, Spec §FR-008]
- [x] CHK017 - Is the degenerate-band fallback consistent with the non-goal of not changing calibration data? [Consistency, Spec §FR-010, Non-goals]

## Acceptance Criteria Quality

- [x] CHK018 - Can SC-001 be verified objectively by a deterministic test without a model or listening? [Measurability, Spec §SC-001, §FR-012]
- [x] CHK019 - Does SC-002 require a test that would fail without each output change? [Measurability, Spec §SC-002]
- [x] CHK020 - Is the "gate still passing" condition tied to the stored candidate, not only to the project? [Measurability, Spec §US-1]
- [x] CHK021 - Is determinism (repeat run identical) part of the acceptance? [Measurability, Spec §US-1 scenario 2]

## Scenario Coverage

- [x] CHK022 - Are failure scenarios for the journey (search finds nothing in band, gate fails on candidate) addressed by requirements or recorded fallback? [Coverage, Research R-7]
- [x] CHK023 - Are empty scopes, silent tracks, zero-bar sections and repeated track names covered? [Coverage, Edge Cases]
- [x] CHK024 - Are key changes and chords of unknown quality covered for roman numerals? [Coverage, Edge Cases]
- [x] CHK025 - Is scoped measurement of a candidate (not only the project) covered? [Coverage, Edge Cases]

## Non-Functional Requirements

- [x] CHK026 - Is "no unintended network" stated for all changes (core Qt/network-free, no new outbound path)? [Coverage, Spec §NFR-001]
- [x] CHK027 - Are lock and base-revision invariants stated as unchanged for the search's candidate writes? [Coverage, Spec §NFR-002]
- [x] CHK028 - Are durability expectations stated (nothing written to disk; temporary candidates only; no durable workspace path)? [Coverage, Spec §NFR-002, Plan]
- [x] CHK029 - Is human control preserved (no new capability or grant, person promotes candidates)? [Coverage, Spec §NFR-006]
- [x] CHK030 - Is privacy addressed (no paths, credentials or extra user data in outputs)? [Coverage, Spec §NFR-006]
- [x] CHK031 - Is keyboard/accessibility scope explicitly stated as not applicable with a reason? [Coverage, Spec §NFR-007]
- [x] CHK032 - Are output size limits and paging bounds stated as preserved? [Coverage, Spec §NFR-003]

## Dependencies & Assumptions

- [x] CHK033 - Is the dependency on the unrecorded predecessor MG-626 documented as a divergence? [Dependency, Plan §Divergence]
- [x] CHK034 - Are prior regression suites (`test_mcp_*`, `core.mcp_*`, interop goldens) named as must-pass? [Dependency, Spec §SC-004]
- [x] CHK035 - Is the assumption that per-role in-app tool subsets stay unchanged documented? [Assumption, Spec §NFR-005]
- [x] CHK036 - Are concurrent edits to `src/mcp` by other Round 5 features acknowledged with a minimal-edit rule? [Dependency, Spec §Context]

## Notes

- Generated by `/speckit-checklist`; all items left unchecked for the reviewer (lead).
