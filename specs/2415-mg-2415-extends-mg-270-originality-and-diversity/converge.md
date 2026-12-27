# Converge draft (writer): MG-2415 (group-6 build agent): PART (no released path)

Date: 2026-12-23. Commit: the group-6 branch commit that adds this file (feat/group-6-evaluation, from integ/gate-2 50da34ec22).
Outcome (writer's draft; the outside converge after the build decides): converged by reading for the specified scope; PART by the acceptance template. Nothing built or run yet (no builds
before the end of gate 2); task boxes stay open until the agent's own logs exist. Tests carry no `history`/`full` label.
No product PATH: research.md R2 keeps the figures in the core report; the only product caller
(src/evolution/diversity_search.cpp:310) passes no references, so a person cannot reach the reference figures yet. A batch
diversity command or panel would be a new id. Deviation: mode `unchanged` pins the MG-270 values from the hand computation of
research.md R5 instead of a branch-base run (no runs before the gate). Plants (patches outside the repository):
C:/GIT/MidiGenesis-tmp/spec-handover/planted-2415-{self-as-nearest,reversed-difference}.patch; the in-test plant is mode planted.

Code: analysis::analyzeBatchDiversity (src/analysis/diversity.cpp, block "MG-2415" after the coverage block) writes only
BatchDiversityReport::referenceComparison (include/midigenesis/analysis/diversity.h, struct ReferenceComparison).

| Item | Code | Registered test (tests/core/CMakeLists.txt, after core.diversity_descriptor_rule) |
|---|---|---|
| FR-001 reference duplicate rate, mean and minimum nearest | diversity.cpp MG-2415 block | backlog.r8_142.ac01 |
| FR-002 pairwise means inside and between | same | backlog.r8_142.ac01 |
| FR-003 differences batch minus reference; SC-001 | same | backlog.r8_142.ac01 |
| FR-004 known flags, unknown never a number | ReferenceComparison flags | backlog.r8_142.ac01 (one reference, no reference, a reference without a fingerprint) |
| SC-002 MG-270 reverted fails | mode planted | backlog.r8_142.ac01_planted |
| FR-005, SC-003 MG-270 values, provenance rule, disclaimer unchanged | written after every MG-270 value | backlog.r8_142.unchanged; regression core.r6_simrepr_deterministic, test_diversity |

```
PATH   none released (core report only, research.md R2); a command or panel is a later id
INPUT  four batch songs (two copies) and four original references (research.md R5)
SEES   -
STORED -
KILL   not applicable
NOT    -
TEST   backlog.r8_142.ac01, ac01_planted, unchanged call the library in process, not a PATH
```
