# Graph-Based Composition Requirements Quality Checklist: MG-240

**Purpose**: Unit tests for the MG-240 requirements (completeness, clarity, consistency, measurability, coverage)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the lead reviewer judged the requirements-quality criterion satisfied; it does not mean implementation work is complete. `/speckit-implement` reads this state but never changes markers.

Defaults (no interactive answers in this autonomous run): depth standard; audience lead reviewer; focus graph oracle and disconnected failure, then locks/offline/licence/regression.

## Graph Oracle

- [x] CHK001 - Is each graph operation's expected result defined independently of the implementation (enumeration, closed form, edge multiset, independent MST)? [Measurability, Spec §US1, §Clarifications Q2]
- [x] CHK002 - Are tie-breaking rules specified wherever several optimal answers exist (equal-weight paths, equal-weight tree edges, circuit order)? [Clarity, plan.md]
- [x] CHK003 - Is the treatment of parallel edges, self-loops and directed graphs specified for each operation? [Completeness, Spec §US1]
- [x] CHK004 - Are the scale-step graph and chord-transition graph defined exactly (vertices, edges/arcs)? [Clarity, Spec §Clarifications Q3, data-model.md]

## Failure Paths

- [x] CHK005 - Is every failure (bad vertex, disconnected, not Eulerian) mapped to a typed error code? [Completeness, Spec §FR-001]
- [x] CHK006 - Is it explained how the disconnected failure is demonstrated given that strategy graphs are connected by construction? [Clarity, Spec §Clarifications Q1]
- [x] CHK007 - Are strategy-level infeasible inputs (bars, span, fewer than seven scale pitches, non-heptatonic scale, steps per bar) enumerated with error codes? [Coverage, Spec §US3, contracts]

## Musical Mappings

- [x] CHK008 - Does each strategy state exactly which graph structure is audible and how it can be read back from notes? [Clarity, Spec §US2]
- [x] CHK009 - Is the reachability rule that guarantees a tonic ending stated together with the prolongation arc that keeps short requests feasible? [Consistency, Spec §Edge Cases, §Clarifications Q3]
- [x] CHK010 - Are the motif shapes, variant definitions and distance measure specified so the form order is reproducible? [Completeness, Spec §Clarifications Q4]
- [x] CHK011 - Is the claim that the chord table is an original summary (not a sourced theory) stated? [Assumption, Spec §Assumptions, research.md]
- [x] CHK012 - Is it documented which aspects of each mapping are meaningful and which arbitrary? [Honesty, research.md]

## Locks, Offline, Licence

- [x] CHK013 - Is it stated that context chords are only read (including by the chord-graph strategy, which generates its own triads)? [Coverage, Spec §Edge Cases]
- [x] CHK014 - Are absence of network access and bundled data stated? [Coverage, Spec §FR-010]
- [x] CHK015 - Are added sources recorded with verification level and limitations? [Completeness, research.md]

## Regression and Distinctness

- [x] CHK016 - Are comparator strategies named and "fails" defined for FR-009? [Measurability, Spec §FR-009]
- [x] CHK017 - Are catalog growth, the new category, append-only ids and unchanged baseline fingerprints stated as acceptance? [Completeness, Spec §SC-003, plan.md]
- [x] CHK018 - Are the role sets per strategy specified (lead vs chordal roles)? [Clarity, Spec §FR-007]

## Notes

- `/speckit-implement` reads this checklist but never changes markers; the lead reviewer owns them.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spot-checked typed graph errors with independent oracles (exhaustive paths, Kruskal), tie-breaking, and that the chord-transition table is declared an original fixture with no source claimed.
