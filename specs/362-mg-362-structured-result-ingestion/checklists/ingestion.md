# Ingestion Requirements Quality Checklist: MG-362 Structured result ingestion

**Purpose**: Reviewer-owned unit tests for the requirements of result ingestion (validation layers, quarantine, staged proposals, invariants, privacy, evidence).
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement quality satisfied; it does not mean the implementation is complete. Generated items are left unchecked for the lead.

## Requirement Completeness

- [x] CHK001 - Are all validation layers (isolation, schema, semantics) and their order specified? [Completeness, Spec §FR-002]
- [x] CHK002 - Are every field, bound and closed-object rule of the role result format documented? [Completeness, Spec §FR-001, data-model.md]
- [x] CHK003 - Are requirements defined for tool calls, tool results and staged proposals separately? [Completeness, Spec §FR-007, §FR-008]
- [x] CHK004 - Is the content of the recorded outcome event fully enumerated, including what it must never hold? [Completeness, Spec §FR-012]
- [x] CHK005 - Are provider failures (truncated, refused, failed responses) covered by ingestion requirements? [Completeness, Spec §Edge Cases]

## Requirement Clarity

- [x] CHK006 - Are "accepted", "summarized" and "quarantined" defined with mutually exclusive conditions? [Clarity, Spec §FR-009]
- [x] CHK007 - Is "inside the task's scope" quantified for section scope, track lists and whole-song scope (margin)? [Clarity, Spec §FR-004, Assumptions]
- [x] CHK008 - Is the result hash defined over a canonical, ordered representation? [Clarity, Spec §FR-006, data-model.md]
- [x] CHK009 - Is "cleaned" text (summary, findings) defined by concrete character classes and byte bounds? [Clarity, Spec §FR-010, §FR-015]
- [x] CHK010 - Is it explicit which fields a modification may change? [Clarity, Spec §FR-015]

## Requirement Consistency

- [x] CHK011 - Is the all-or-nothing rule consistent between single results and tool runs? [Consistency, Spec §FR-014]
- [x] CHK012 - Are lock rules consistent with the MG-202 lock invariant and the workspace service lock check? [Consistency, Spec §FR-005]
- [x] CHK013 - Is the footprint definition the same one used by the coordinator merge (no second definition)? [Consistency, Spec §FR-004]
- [x] CHK014 - Do the staged-proposal rules agree with MG-329/MG-331 (draft branch, base token, hash equality on approval)? [Consistency, Spec §FR-008]

## Acceptance Criteria Quality

- [x] CHK015 - Is the size and coverage of the invalid fixture set measurable (count and issue classes)? [Measurability, Spec §SC-001]
- [x] CHK016 - Can "0 silent mutations" be objectively verified (content hash and branch heads named)? [Measurability, Spec §SC-002]
- [x] CHK017 - Is "no fragment of the reply text" in events testable with a defined fixture marker? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK018 - Are conflicting patch entries (same id removed and modified, modified twice) addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK019 - Are moves out of scope and onto locked tracks addressed for modifications (before and after positions)? [Edge Case, Spec §Edge Cases]
- [x] CHK020 - Is the case of a staged proposal on main, on a different base or with a wrong hash specified? [Coverage, Spec §FR-008]
- [x] CHK021 - Is the case of the main head moving during a tool run specified? [Coverage, Gap]
- [x] CHK022 - Are empty results (no patch, no findings) defined? [Edge Case, Spec §Edge Cases]
- [x] CHK023 - Are duplicate track names in the base score addressed for additions by track name? [Edge Case, Gap]

## Non-Functional Requirements

- [x] CHK024 - Are privacy requirements explicit that outcome records hold no model text, prompts or tool content? [Privacy, Spec §FR-012]
- [x] CHK025 - Is "no unintended network" stated (ingestion never sends or retries)? [Security, Spec §Assumptions]
- [x] CHK026 - Are bounds on patch size, findings and issues specified to keep ingestion finite? [Non-Functional, data-model.md]
- [x] CHK027 - Is determinism required and testable? [Non-Functional, Spec §FR-013, §SC-005]

## Human Control, Durability and Evidence

- [x] CHK028 - Is it explicit that only the person can approve and that approval uses the unchanged base token? [Human control, Spec §FR-011]
- [x] CHK029 - Is the boundary with MG-363 (candidate persistence) stated so durability expectations are not ambiguous? [Dependency, Spec §Assumptions]
- [x] CHK030 - Are mock providers required to be labelled and excluded from real-model claims? [Evidence, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; layered ingestion with whole-run quarantine, hash-verified candidate records, read-set invalidation, rebase-or-conflict and edit sync cross-checked against tests.
