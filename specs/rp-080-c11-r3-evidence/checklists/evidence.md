# Evidence Requirements Quality Checklist: Evidence C11-R3 (RP-080)

**Purpose**: Unit tests for the requirements of the C11-R3 evidence task (latency wording, labels, empty candidate
set, CoIn reassignment, write scope)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement well written, not that the work is done.
Defaults (autonomous): depth standard, audience integration lead / independent re-reviewer. `/speckit-implement`
reads checklist state but does not modify markers.

## Requirement Completeness
- [x] CHK001 - Are requirements defined for what the note must say about cost (per-call records needed) and latency (descriptive only)? [Completeness, Spec §FR-002] (Met: FR-002: per-call cost records needed, latency descriptive only, serving and tokenizer caveats conceded)
- [x] CHK002 - Is the logging of the empty candidate set (folders checked, RP tag) specified? [Completeness, Spec §FR-004] (Met: FR-004 and User Story 2: folders checked, tagged RP-080 (search-log-C11.jsonl line 38))
- [x] CHK003 - Are the fields required on the reassigned CoIn item listed (`target_reason_original`, `music_domain`, `merged_from`)? [Completeness, Spec §FR-005a] (Met: Clarification 1 and FR-005a: merged_from, target_reason_original, revision 3, music_domain false)

## Requirement Clarity
- [x] CHK004 - Is "no latency claim attributed to a counted link" phrased so a reviewer can decide it from the note text alone? [Clarity, Spec §SC-001] (Met: checklist-review Clarification defines a latency statement and attribution from the note text)
- [x] CHK005 - Is the condition for changing versus keeping the note (CoIn merged or not) unambiguous? [Clarity, Spec §Clarifications] (Met: Clarification 2: note changes only if CoIn is merged (one clause, revision 4), else unchanged and logged)
- [x] CHK006 - Is "review label" defined (which review file or matrix column wins)? [Clarity, Spec §FR-003] (Met: checklist-review Clarification: the matrix directness value from the latest reviewer column)

## Requirement Consistency
- [x] CHK007 - Is CoIn's placement consistent with RP-079's spec and its merge contract (verified once, placed once)? [Consistency, Spec §Clarifications] (Met: Clarification 1 (RP-079's verification reused, not verified twice) and RP-079 FR-004a, merge-record.md)
- [x] CHK008 - Does the unchanged reason text ("cost and latency records expose tradeoffs") conflict with the note's "latency descriptive" wording, and is the conflict acknowledged? [Conflict, Spec §Clarifications] (Met: Clarification 3 acknowledges the reason text keeps latency while the note records it descriptively; later revised text governed by review files (checklist-review Clarification))
- [x] CHK009 - Is the PDF cache location reconciled with the ledger acceptance text? [Conflict, Spec §Clarifications] (Met: Lead-decision Clarification: docs/pdf, out/paper-cache legacy fallback)

## Acceptance Criteria Quality
- [x] CHK010 - Are SC-001..SC-004 objectively measurable from the three lit files? [Measurability, Spec §SC-001..SC-004] (Met: SC-001 via checklist-review Clarification; SC-002/SC-003 from lit/C11.json and matrix; SC-004 from the RP-080 log line)
- [x] CHK011 - Is the end state "implemented, awaiting re-review" the acceptance outcome? [Acceptance Criteria, Spec §FR-006] (Met: FR-006: ends implemented, awaiting re-review)

## Scenario & Edge Case Coverage
- [x] CHK012 - Are requirements defined for a scout file appearing before Phase B and for CoIn failing verification? [Edge Case, Spec §Edge Cases] (Met: Edge Cases: RP-078 merge procedure for a new scout file; CoIn failing leaves the note with Tran and Kiela)
- [x] CHK013 - Is it specified what happens if a counted link's cached PDF hash no longer matches? [Gap, contracts/reason-check.md] (Met: contracts/reason-check.md step 3: hash recomputed in docs/pdf, mismatch logged)
- [x] CHK014 - Is the latency evidence gap recorded somewhere the lead will see it? [Coverage, Spec §Clarifications] (Met: checklist-review Clarification: spec, RP-080 log and screening lines, and the gaps field of lit/C11.json)

## Non-Functional / Constraints
- [x] CHK015 - Is the write scope (three lit files; no git writes; feature.json untouched) stated? [Constraint, Spec §FR-005] (Met: FR-005: three lit files, no git writes, feature.json untouched)
- [x] CHK016 - Is the dependency on RP-079 finishing first (CoIn) stated as an ordering requirement? [Dependency, plan.md] (Met: plan.md Constraints: writes after proceed and after RP-079 (CoIn placement))

## Notes
- Reviewed 2026-12-03 (checklist pass): all items met; spec/plan fixes noted inline.
