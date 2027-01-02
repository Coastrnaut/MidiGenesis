# Grid Checklist: A reference melody given to the originality check can state its time grid (MG-4009)

**Purpose**: Are the requirements on the time grid of a reference complete and clear?
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Review Ownership**: owned by the reviewer. `[x]` means that the wording of the requirement was reviewed, not that code exists.

- [x] CHK001 Are all routes named on which a reference is given as notes, and those that already know the grid? [Coverage, Spec §What happens today]
- [x] CHK002 Are the limits of the grid given as numbers? [Clarity, Spec §FR-001]
- [x] CHK003 Is it stated which values must be equal between grids and which may differ (ticks, content version)? [Clarity, Spec §User Story 1, §Edge Cases]
- [x] CHK004 Is the report's wording for a stated, an assumed and a song's grid defined? [Completeness, Spec §FR-003, §FR-004]
- [x] CHK005 Is the case of a stated grid beside a song decided? [Consistency, Spec §FR-005]
- [x] CHK006 Is it stated that older callers get the same result? [Completeness, Spec §FR-003, §FR-008]
- [x] CHK007 Is the effect on album reports in other grids stated? [Completeness, Spec §FR-007]
- [x] CHK008 Does every criterion name a planted fault that turns exactly one test red? [Measurability, Spec §SC-001 to SC-004]
- [x] CHK009 Which public page names this behaviour, and does it change with this feature? [Gap] (ruling 663: met, spec FR-006 names docs/mcp/README.md, which changes)
- [x] CHK010 Is it stated in which modes equal results between grids must be proven, for a missed copy and for a false hit? [Coverage, Spec §SC-001]
- [x] CHK011 Is the condition under which three grids give equal results stated, and what happens otherwise? [Clarity, Spec §Clarifications, §Edge Cases]
- [x] CHK012 Is the source of the grid defined for a reference that was given as notes and from which a tool builds a whole song? [Clarity, Spec §FR-004]
- [x] CHK013 Is the moment of the refusal defined relative to anything that is built from the grid? [Completeness, Spec §FR-005]
- [x] CHK014 Do FR-007 and FR-008 agree on what may change in an album report, also for songs in 480 ticks? [Consistency, Spec §FR-007, §FR-008]
- [x] CHK015 Is the order against MG-5009 and MG-4006 stated with its reason? [Dependency, Spec §Assumptions]
