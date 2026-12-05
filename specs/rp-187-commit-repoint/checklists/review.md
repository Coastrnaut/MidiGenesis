# Review Checklist: Re-point research commit citations (RP-187)

**Purpose**: Unit tests for the requirements on data integrity of the re-pointing (frozen files, map secrecy,
generated files, manifests, scope)
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the
work is done. `/speckit-implement` reads these markers and does not change them.

## Requirement Completeness

- [x] CHK001 - Is a commit citation defined precisely enough (length range, boundary rule, unique-prefix rule) to decide every hex token? [Completeness, Spec §FR-002]
- [x] CHK002 - Are hex values that must never change (64-character sha256, run numbers, tree or blob ids) excluded by an explicit rule? [Completeness, Spec §FR-002, Edge Cases]
- [x] CHK003 - Is every frozen or hash-pinned file enumerated together with the record that pins it? [Completeness, Spec §FR-005]
- [x] CHK004 - Are the location and content of each dated note specified? [Completeness, Spec §FR-006]
- [x] CHK005 - Are the location and wording of the manuscript sentence specified? [Completeness, Spec §FR-010]
- [x] CHK006 - Is the hand-off to engineering (what they are told and why) specified? [Completeness, Spec §FR-013]

## Requirement Clarity

- [x] CHK007 - Is the scope boundary unambiguous (tracked files only, engineering subtree excluded, which spec directories)? [Clarity, Spec §FR-001]
- [x] CHK008 - Is the hashing rule for a re-hashed manifest entry stated (raw vs LF sha256, blob id)? [Clarity, Spec §FR-008]
- [x] CHK009 - Is the treatment of snapshot hashes (audit register pin, engineering citation-integrity) defined separately from current-file manifests? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK010 - Is the generated-file rule (FR-007) consistent with the clarification that text shared with pinned outputs keeps its old id? [Consistency, Spec §FR-007]
- [x] CHK011 - Do the edge-case rule for engineering-recorded hashes and the FR-005 exempt list agree? [Consistency, Spec §FR-005, Edge Cases]

## Acceptance Criteria Quality

- [x] CHK012 - Can map secrecy (no pair table committed) be measured objectively? [Measurability, Spec §SC-003]
- [x] CHK013 - Does SC-001 name each category of ids allowed to remain, so "0 left" is checkable? [Measurability, Spec §SC-001]
- [x] CHK014 - Are the paper pin lengths to keep (8 and 40) stated? [Clarity, Spec §User Story 4]

## Scenario and Edge Case Coverage

- [x] CHK015 - Are line-ending and byte-order-mark preservation requirements stated? [Edge Case, Spec §Edge Cases]
- [x] CHK016 - Is a recovery path defined for a generator edit that changes a pinned output? [Exception Flow, Gap]
- [x] CHK017 - Are ownership exclusions (lead ledger, RP-185 scripts, engineering files) defined with how their ids are reported? [Coverage, Spec §FR-005]

## Dependencies and Assumptions

- [x] CHK018 - Is the assumption that content is identical at the mapped ids backed by a stated check? [Assumption]

## Notes

- Evaluated 2026-12-05 against spec, plan and research. Fixed before ticking: CHK012 (SC-003 now names a measurable
  diff check), CHK016 (FR-007 now reverts a source edit that changes a pinned output), CHK018 (Assumptions now state the
  tree check: for the pin and 60 random pairs only `.autonomy/evidence`, `.autonomy/checkpoints` and `.autonomy/logs`
  differ). All other items were met as written. 18/18 ticked.
