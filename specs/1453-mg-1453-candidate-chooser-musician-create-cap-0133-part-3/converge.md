# Converge MG-1453
Date: 2026-12-24 · Branch: feat/group-21-roles (slot-8) · Outcome: library part built, test green; plan stays Attached (lead ruling)

| ID | Entry-point caller | Test | Gap |
|----|----|----|----|
| FR-001 | `orchestration/candidates/reorder_candidate.cpp:118` validation (`cand.reorder.permutation`, `cand.reorder.identity`) | core.candidate.section_reorder_inverse | no product caller: CLI/MCP/studio reorder command is a split |
| FR-002, SC-002 | staged on the source version first, then committed on `reorder/<n>`; main never moves | same | - |
| FR-003 | MG-437 section moves (FollowSection) + `analysis::mr::permuteDocumentSections` for the plan | same (sections, chords per section) | - |
| FR-004, SC-001 | inverse restores plan canonical bytes, SMF bytes and chord/key bytes for 3 permutations | same | - |
| FR-005 | locked section refused (`section.*`), nothing stored | same | - |
| FR-006 | permutation and inverse recorded in the version's scope text; `inverseReorderCandidate` `:124` reads it | same | - |
| FR-006a | `cand.reorder.plan` | same | - |
| FR-007 | no provider | same | - |
| SC-003 | planted F1 (reorder on main) and F2 (dropped chord) caught | same | - |

Deviation (lead decision, reversible): T003 moved nothing to a new `mgl/section_permutation.*` file; the existing internal permutation is
exposed as `analysis::mr::permuteDocumentSections` beside `invertPermutation` (same behaviour, one function, no new files).

```
PATH   library only (reorder command split for CLI/MCP/studio)
INPUT  a five-section song with a plan; permutation [4,3,2,1,0], then its inverse from the candidate branch
SEES   candidate on reorder/1 with sections and plan sections in the new order; inverse candidate equal to the original
STORED two draft branches; main head and token unchanged
KILL   not applicable (no paid step; one commit per call, staged first)
NOT    identity, repeated or missing index, locked section: refused, no branch created
TEST   core.candidate.section_reorder_inverse
```
Plant: planted-1453-reorder-on-main.patch. Red: core.candidate.section_reorder_inverse ('main unchanged' fails for every reorder) in C:/GIT/MidiGenesis-tmp/slot8-g21/plants/red-A-ctest.log. Green after revert: C:/GIT/MidiGenesis-tmp/slot8-g21/plants/green-ctest.log (27 of 27, 12-25). Plants applied together in one build with the others of group 21 (disjoint files; C:/GIT/MidiGenesis-tmp/slot8-g21/plants/red-A.patch).
