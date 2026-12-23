# RP-779: three defaults that stay without a measured reason

Research lead, 2026-12-23, 04:11 EST. Code read at main 496b67fb6a. Results from `docs/lab/paper/manuscript.md`.

Three choices were to be made "after the experiment". The experiments ended on 2026-12-12 and gave no reason for or against any of
them. **All three are design choices, not measured results.**

| Choice | Value today | What the experiment showed | So |
|---|---|---|---|
| Order of candidates (ranker) | `Pareto` (`include/midigenesis/analysis/ranking.h:174`, `:190`) | E11 (`manuscript.md:1091`): the pass value differed between the four rankers in 0 of 48 pools, because all candidates of a pool share one pass value; the first pick differed in 24 | The test could not tell the rankers apart. The default stays |
| Rounds of critique and repair | Iteration: 3 by default, at most 8 (`critique_iteration.h:38`, `:35`). Full-song workflow: 1 by default, at most 3 (`full_song_workflow.h:42` and `:132`) | E29 (`manuscript.md:1148`): 0 of 24 briefs gave a difference, at least 5 were needed; not estimable | The numbers stay. No measured curve supports them |
| Check of the AI's comment | Runs on every AI comment of the independent critic; there is no switch (`independent_critic.cpp:243-256`). It adds marks to a copy and removes nothing | E48 (`manuscript.md:1097`): the part with stored critiques was not run. On the critic's own sentences all 377 "contradicted" labels were wrong | It is on without a measured benefit, and it has a known fault: MG-4291 |

**Correction to group R71.** `rp763-inventory-gaps.md` calls the third one an optional guard. That is wrong: it is always on when
there is an AI comment. The recorded build 3190b5597e has it, the papers' pin f30c9b8d does not.

**Where the marks appear.** The marked copy is stored in the critic's report, and the command line gives the counts
(`studio_critique.cpp:255-262`). I found no use of the marked copy in the studio window (one search by name in `src` and
`include`; the window itself was not run).

**What would settle them.** Ranker: pools whose candidates differ in pass value. Rounds: briefs where the first song fails. Check:
the study of RP-314, after MG-4291. None is planned as a paid run.
