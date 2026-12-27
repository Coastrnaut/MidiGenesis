# Ranges checklist (MG-4576)

**Purpose**: Check that the requirements on ranges are complete and clear

**Created**: 2026-12-25

**Feature**: [spec.md](../spec.md)

**Ownership**: A reviewer other than the writer ticks these boxes. `[x]` means that the requirement is well written, not that the work is done.

## Completeness

- [x] CHK001 Are note, bar and lane each required in the message? [Completeness, Spec §FR-001]
- [x] CHK002 Is it stated what happens for lanes and dialects without a range? [Coverage, Spec §FR-004, §Story 3]
- [x] CHK003 Is the source of the ranges named? [Completeness, Spec §FR-002]

## Clarity

- [x] CHK004 Is it clear whether the ends of a range belong to it? [Clarity, Spec §Story 1, §SC-002]
- [x] CHK005 Are "not playable", "silent" and "not tested" told apart? [Clarity, Spec §FR-003]
- [x] CHK006 Is it clear which form of a note counts: written, moved, bent, muted? [Clarity, Spec §FR-005, §Edge Cases]

## Consistency

- [x] CHK007 Can the check and the judge never give different limits? [Consistency, Spec §FR-002, §SC-003]
- [x] CHK008 Is the part that needs Music's key map named as a dependency? [Dependency, Spec §Assumptions]

## Proof

- [x] CHK009 Does each acceptance point name a planted fault? [Measurability, Spec §Acceptance points]

## Added 2026-12-25, after the second reading

- [x] CHK010 Are the three states of a key defined so that a key nobody tested can never be read as silent or as fine? [Clarity, Spec §FR-008]
- [x] CHK011 Is it stated how a lane finds its entry in the map, and what happens when that isn't sure? [Completeness, Spec §FR-009]
- [x] CHK012 Is it stated what holds when the kit is another one, or can't be compared? [Coverage, Spec §FR-010]
- [x] CHK013 Is the difference to the check with the caller's own list of lanes stated? [Consistency, Spec §Border, §FR-002]
- [x] CHK014 Is it clear which bar is named for a note that sounds early? [Clarity, Spec §FR-005, §Story 3]
- [x] CHK015 Is it stated that the feature needs neither another chart version nor MG-4575? [Dependency, Spec §FR-012]
- [x] CHK016 Do the examples speak of a made-up map and none of them as a fact about every kit? [Assumption, Spec §Story 2]
