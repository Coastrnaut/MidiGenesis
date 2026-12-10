# Release Checklist Requirements Quality: Typed release checklist and exact-candidate binding (MG-1051)

**Purpose**: Unit tests for the requirements of exact-candidate binding, stale/rerun rules, statuses, owner
authorization (RR4) and owner rules
**Created**: 2026-12-09
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied; not implementation progress.

## Requirement Completeness

- [x] CHK001 - Are all fifteen §8 areas named, with the blocking rule for each stated? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK002 - Are all fields of an evidence record listed, including who recorded it and the file digests? [Completeness, Spec §FR-003]
- [x] CHK003 - Are all stale reasons enumerated (other commit, dirty record, dirty evaluation tree, missing file, changed file)? [Completeness, Spec §FR-004]
- [x] CHK004 - Are the owner authorization record's fields (action, candidate, tag, owner's words, time) defined? [Completeness, Spec §Key Entities]
- [x] CHK005 - Is the content of the evaluation report (per-area status, used and rejected records, verdict, decision, recorder limit) specified? [Completeness, Spec §FR-010]

## Requirement Clarity

- [x] CHK006 - Is the status vocabulary and its worst-first order defined without overlap? [Clarity, Spec §Edge Cases, FR-006]
- [x] CHK007 - Are the three verdict values and the conditions for each unambiguous? [Clarity, Spec §FR-006]
- [x] CHK008 - Is "the candidate" defined as a full commit id, with the format rule for invalid ids? [Clarity, Spec §Clarifications, Edge Cases]
- [x] CHK009 - Is the rule for which recorders may supply which kinds stated (human kinds owner only, research sign-off research only)? [Clarity, Spec §US2.5, Clarifications]

## Requirement Consistency

- [x] CHK010 - Do FR-007 (decision) and FR-008 (RR4 tags) agree on what an authorization must name? [Consistency]
- [x] CHK011 - Is the "MG-571 tool unchanged" rule consistent between Context, Clarifications and FR-012? [Consistency]
- [x] CHK012 - Is the evidence-folder location consistent between Clarifications, Assumptions and the agent rule that .autonomy/evidence is never touched by agents? [Consistency, Conflict]

## Acceptance Criteria Quality

- [x] CHK013 - Is each acceptance id (R8F42-AC01, R8F45-AC03, R8F45-AC05) traced to a story and a success criterion? [Traceability]
- [x] CHK014 - Can SC-003 (refs byte-identical) be measured objectively? [Measurability, Spec §SC-003]

## Scenario Coverage

- [x] CHK015 - Are the binding-time refusals (pass from a dirty tree) specified as well as evaluation-time staleness? [Coverage, Spec §FR-009]
- [x] CHK016 - Is the case of an authorization for another candidate covered? [Coverage, Spec §US3.3]
- [x] CHK017 - Is the case "no repository / tags not readable" specified? [Coverage, Spec §Edge Cases]

## Edge Case Coverage

- [x] CHK018 - Are path-escape evidence files (`..`, absolute) and unknown area/kind records specified as refusals? [Edge Case, Spec §Edge Cases]
- [x] CHK019 - Is the duplicate-record rule (worst status wins) specified? [Edge Case]

## Non-Functional and Owner Rules

- [x] CHK020 - Is it stated that the engine never changes refs, index or work tree and never tags, pushes or merges? [Safety, Spec §FR-002, US3.5]
- [x] CHK021 - Is it stated that checklist data is outside docs and never read by a docs check? [Owner rule, Spec §FR-001, FR-012]
- [x] CHK022 - Is the limitation that recorders are declared, not authenticated, stated honestly? [Honesty, Spec §Clarifications]

## Dependencies & Assumptions

- [x] CHK023 - Are the MG-1002/MG-1004 divergence and MG-1052/1097/1098 boundaries documented? [Dependency, Spec §Context, Clarifications]

## Notes

- Evaluated 2026-12-09: 20 met as written; CHK012 fixed (no default evidence folder; agents never write to
  .autonomy/evidence; spec Clarifications, Assumptions and plan Storage aligned), CHK015 fixed (US1 scenario 6, binding
  refusal from a dirty tree), CHK010 fixed (FR-008 names the candidate as FR-007 does). 23/23.
