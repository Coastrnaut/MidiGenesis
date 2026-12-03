# Argument Node Requirements Quality Checklist: C16 (RP-133)

**Purpose**: Unit tests for the requirements of the C16 argument node (six fields, traceability, counterargument,
experiments, edges, word limit)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement well written, not that the work is done.
Defaults (autonomous): depth standard, audience integration lead / adversarial reviewer. `/speckit-implement` reads
checklist state but does not modify markers.

## Requirement Completeness
- [ ] CHK001 - Are all six node fields required and named? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is the content required in the warrant ("claim, because ...", how R1-R4 combine) specified? [Completeness, Spec §FR-003]
- [ ] CHK003 - Are the qualifiers that must appear (learned models only, audio-only cross-part alignment, style-relative ranges, no MidiGenesis listening claim) listed? [Completeness, Spec §Context, Gap]
- [ ] CHK004 - Is the Open items block (pending merged items, "counted N + merged pending M") specified with its location outside the six fields? [Completeness, Spec §FR-011]
- [ ] CHK005 - Is a trace table mapping every statement to a source required, with a location? [Completeness, Spec §SC-003, plan]

## Requirement Clarity
- [ ] CHK006 - Is "strongest counterargument" defined by a rule two reviewers would apply the same way? [Clarity, Spec §FR-006, §Clarifications]
- [ ] CHK007 - Is the split between conceded part (adherence is not quality) and rebutted part (measurability) stated precisely? [Clarity, Spec §US2]
- [ ] CHK008 - Is the word-count rule (field bodies only, 250 target, 275 hard) unambiguous? [Clarity, Spec §FR-002, §Clarifications]
- [ ] CHK009 - Are the relation labels (supports, depends on, qualifies) defined? [Clarity, Spec §Clarifications]

## Requirement Consistency
- [ ] CHK010 - Is the final-wording requirement consistent with the revised claim in `lit/C16.json` and FR-009 (no quality claim)? [Consistency, Spec §US1]
- [ ] CHK011 - Are the experiment requirements consistent between FR-005, FR-012 and the Clarifications (X3 for and limit, X1 counterargument only)? [Consistency]
- [ ] CHK012 - Is the C01 edge direction ("C16 depends on C01") consistent with the map's "C01 enables C16" and the C01 node's edges? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality
- [ ] CHK013 - Can SC-003 (0 untraced statements) be judged objectively from the trace table? [Measurability, Spec §SC-003]
- [ ] CHK014 - Can SC-004 (every provisional edge decided) be judged without interpretation? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage
- [ ] CHK015 - Are requirements defined for the case where re-review counts the listening counterevidence before the node is written? [Coverage, Spec §Clarifications]
- [ ] CHK016 - Are requirements defined for the X3 truncation deviation (sampled vs post hoc levels)? [Edge Case, Spec §Edge Cases]
- [ ] CHK017 - Is reopening the node after later wording changes covered? [Coverage, Spec §Edge Cases]

## Dependencies and Assumptions
- [ ] CHK018 - Is the dependency on RP-098..RP-101 and the lead's "proceed" stated as a precondition? [Dependency, Spec §FR-010]
- [ ] CHK019 - Is the lead-owned adversarial check and manuscript alignment stated as outside this feature? [Assumption, Spec §Assumptions]

## Notes
- Items are left unchecked for the adversarial reviewer.
