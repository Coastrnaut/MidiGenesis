# Converge: MG-2312 (speckit-converge, 2026-12-22, batch P)

Outcome: one gap found and closed (T009 in tasks.md Phase 6). Checked 9 FR, 4 SC, the acceptance scenarios of US1 and
US2, and the plan's touch-points. Tests: backlog.r8_039.ac01 (`refinement_trace_check trace`) and backlog.r8_039.ac02
(`refinement_trace_check rules`), both pass on the batch P branch.

| Item | Met by (code) | Test (tests/core_standalone/refinement_trace_check.cpp) | Gap |
|------|---------------|----------------------------------------------------------|-----|
| FR-001 | src/evolution/evolution.cpp:371-380 (one entry per new best: generation, from, to, operations, delta, scores) | :104-122 every entry against the independent diff; :130 the last entry is the best | none |
| FR-002 | evolution.cpp:246 noteDelta (match by stable id) | :121-125 per-track and total counts equal the independent count; :144 a song against itself is 0/0/0 | none |
| FR-003 | the trace is built after selection, with no random draw | :133-136 the seeded run twice gives the same best, scores, stop reason, lineage and trace | none |
| FR-004 | include/midigenesis/evolution/evolution.h:67 RuleContract, :82 config rules | :171-200 a contract with a repair (ceiling) and one without (even count) | none |
| FR-005 | evolution.cpp:269-303 passRules (checked once, repaired once, re-checked); :315-319 first batch; :362 children | :209-214 verified = population + children, repaired and rejected equal the recount | none |
| FR-006 | evolution.cpp:305 kRejectedScore, :363; :334-337 the fallback when no song passes and no elite is kept (T009) | :216-218 no rejected best while a passing one exists; :259-261 every song rejected with elites 0 still runs 3 generations | was a gap: with elites 0 and every song rejected, `keep` was empty and rng.below(0) was called; closed by T009 |
| FR-007 | evolution.cpp:270, :289, :299 counts; :388 bestPassesRules | :209-216, :247-252 (the exact reason line), :259 | none |
| FR-008 | rules empty: no check, no score change (evolution.cpp:315, :362) | :234-237 identical best, scores, stop reason and lineage to the run without rules | none |
| FR-009 | no provider, metric or network in evolution.cpp; locked notes left to MG-089 | by reading; mg_core links no Qt or network | none |
| SC-001 | as FR-001/002 | :104-125 | none |
| SC-002 | as FR-003/008 | :133-136, :234-237 | none |
| SC-003 | as FR-006/007 | :209-218 | none |
| SC-004 | planted faults | :126-129 (delta against the first song caught); :167-168 (a run that ignores the rules ends above the ceiling) | none |
| US1 AC1-4 | as FR-001..003 | :104-141 (AC4: :141 empty trace, not improved, stagnation) | none |
| US2 AC1-5 | as FR-004..008 | :209-261 (AC5: :247, :259) | none |
