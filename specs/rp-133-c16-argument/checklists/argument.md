# Argument Node Requirements Quality Checklist: C16 (RP-133)

**Purpose**: Unit tests for the requirements of the C16 argument node (six fields, traceability, counterargument,
experiments, edges, word limit)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement well written, not that the work is done.
Defaults (autonomous): depth standard, audience integration lead / adversarial reviewer. `/speckit-implement` reads
checklist state but does not modify markers.

## Requirement Completeness
- [x] CHK001 - Are all six node fields required and named? [Completeness, Spec §FR-001] (Met: FR-001)
- [x] CHK002 - Is the content required in the warrant ("claim, because ...", how R1-R4 combine) specified? [Completeness, Spec §FR-003] (Met: FR-003 and US1 scenario 1)
- [x] CHK003 - Are the qualifiers that must appear (learned models only, audio-only cross-part alignment, style-relative ranges, no MidiGenesis listening claim) listed? [Completeness, Spec §Context, Gap] (Met: new FR-014 lists the four qualifiers)
- [x] CHK004 - Is the Open items block (pending merged items, "counted N + merged pending M") specified with its location outside the six fields? [Completeness, Spec §FR-011] (Met: FR-011 and Clarifications)
- [x] CHK005 - Is a trace table mapping every statement to a source required, with a location? [Completeness, Spec §SC-003, plan] (Met: SC-003; plan Storage and contract item 8 put the trace table in research.md)

## Requirement Clarity
- [x] CHK006 - Is "strongest counterargument" defined by a rule two reviewers would apply the same way? [Clarity, Spec §FR-006, §Clarifications] (Met: FR-006 (defeats the most reasons) and Clarifications name the register entry)
- [x] CHK007 - Is the split between conceded part (adherence is not quality) and rebutted part (measurability) stated precisely? [Clarity, Spec §US2] (Met: US2 Independent Test)
- [x] CHK008 - Is the word-count rule (field bodies only, 250 target, 275 hard) unambiguous? [Clarity, Spec §FR-002, §Clarifications] (Met: FR-002 and Clarifications word-count Q)
- [x] CHK009 - Are the relation labels (supports, depends on, qualifies) defined? [Clarity, Spec §Clarifications] (Met: Clarifications edges Q)

## Requirement Consistency
- [x] CHK010 - Is the final-wording requirement consistent with the revised claim in `lit/C16.json` and FR-009 (no quality claim)? [Consistency, Spec §US1] (Met: US1 scenario 1 and FR-009)
- [x] CHK011 - Are the experiment requirements consistent between FR-005, FR-012 and the Clarifications (X3 for and limit, X1 counterargument only)? [Consistency] (Met: FR-005, FR-012 and Clarifications agree (X3 for and limit, X1 counterargument only, X2/X4-X7 not bearing))
- [x] CHK012 - Is the C01 edge direction ("C16 depends on C01") consistent with the map's "C01 enables C16" and the C01 node's edges? [Consistency, Spec §Clarifications] (Met: Clarifications; C01 node says 'enables C15-C18', matching 'C16 depends on C01')

## Acceptance Criteria Quality
- [x] CHK013 - Can SC-003 (0 untraced statements) be judged objectively from the trace table? [Measurability, Spec §SC-003] (Met: SC-003 against the research.md trace table)
- [x] CHK014 - Can SC-004 (every provisional edge decided) be judged without interpretation? [Measurability, Spec §SC-004] (Met: new Clarification defines a decided (proposed) edge)

## Scenario and Edge Case Coverage
- [x] CHK015 - Are requirements defined for the case where re-review counts the listening counterevidence before the node is written? [Coverage, Spec §Clarifications] (Met: Clarifications strongest-counterargument Q (fold into concession if counted))
- [x] CHK016 - Are requirements defined for the X3 truncation deviation (sampled vs post hoc levels)? [Edge Case, Spec §Edge Cases] (Met: Edge Cases third bullet)
- [x] CHK017 - Is reopening the node after later wording changes covered? [Coverage, Spec §Edge Cases] (Met: Edge Cases second bullet)

## Dependencies and Assumptions
- [x] CHK018 - Is the dependency on RP-098..RP-101 and the lead's "proceed" stated as a precondition? [Dependency, Spec §FR-010] (Met: FR-010)
- [x] CHK019 - Is the lead-owned adversarial check and manuscript alignment stated as outside this feature? [Assumption, Spec §Assumptions] (Met: Assumptions second bullet)

## Notes
- Items are left unchecked for the adversarial reviewer.
