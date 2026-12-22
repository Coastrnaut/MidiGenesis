# Several roles, tools, critics and repair loops: what our records already answer

Code read at origin/main 39b9708eaf and adb051a866 (2026-12-22), by reading only. No product program, build, test or
model call. Two small counting scripts read recorded cells in `MidiGenesis-out` (status, repairs, cost, plan hash).
One line per item is in `rp-loop-t.tsv`; exact old and new sentences are in `rp-loop-t-patches.tsv`.

| Result | Items |
|---|---|
| duplicate | RP-239 to RP-243 (split parents), RP-503 (RP-333), RP-506 and RP-560 (RP-331), RP-508 (RP-341), RP-528 (RP-343), RP-619 (RP-331, RP-333, RP-511) |
| owner | RP-344, RP-366 |
| not-worth-it | RP-349, RP-367 |

## The shared question, settled as far as the records go

All results are for Claude (`claude-opus-5-5`), medium effort, the frozen bench and the 30 development briefs. The only
outcome is whether the validator accepts the plan. Nothing here is about how a song sounds. Results 1b, 2 and 3 are post
hoc: the totals per arm were known before the definitions were written.

1. **Tools against plan-only.**
   a. With the plan checker as a tool (at most 6 calls), more plans were accepted: +0.317 (T1), +0.300 (RR-1), +0.333 (P3).
   Slot K has this. The tool is the same check that decides acceptance, so part of the gain is built in.
   b. At equal cost the gain is gone. P3: one tool attempt gave 0.833 for 0.359 USD. Up to three direct attempts,
   stopped at the first accepted plan, give 0.875 for 0.204 USD (tools minus direct -0.042, 90% interval -0.142 to 0.075).
   T1 with RR-1 gives 0.858 against 0.858, and RR-1 with P3 gives 0.828 against 0.835.
2. **Repair against a fresh plan.** One repair call beats a new draw at a similar cost. RP-031: 38 of 101 refused plans were
   repaired (arm A and var-A); 59 of 300 fresh plans were accepted (arm D). Mean difference per brief +0.198, 90% interval
   0.112 to 0.284; higher in 20 briefs, the same in 3, lower in 7. The repair call shows the refused plan and the full
   diagnostics, so this does not say which of the two helps. T1, RR-1 and P3, each taken alone against its own first
   plans, point the same way (+0.250, +0.278, +0.200; every interval is above 0).
3. **Repeats.** The same request never gave the same accepted plan twice (for example 0 of 95 pairs in arm D).
4. **Roles against one agent.** No run of ours tests it. The literature in the technical report (Section 1.2) mostly finds
   parity or loss at a matched budget; none of it is a matched music study.
5. **Critics.** No run of ours compares a model critic with no critic. The rule-based critic is only checked against
   planted faults (E47, E48). A 0 USD protocol for local Qwen as critic is written but was never run (RP-212, parked).

**This changes two earlier lines.** `rp-loop-c.tsv` says that only a new model run can compare located feedback with
resampling (RP-511). For accepted plans, result 2 answers one contrast of it. Verdict-only feedback, self-critique, Qwen
and faults in the music stay open. The same holds for RP-337.

**Pooling rule.** The manuscript never pools RC1 with later studies. The patches therefore use RP-031 alone or P3 alone.

## What is wrong or missing in the papers

- Wrong: `manuscript.md:164` and `:1553` say there is no test or no difference about tools, but Slot K reports one (T-P1, T-P2).
- Out of date: repair against resample is called untested, at line 1609 and in the CS-5 row (T-P5, T-P9).
- Missing: the tool results and their equal-cost reading (T-P4), the built-in advantage (T-P7), the role literature (T-P3),
  R-1's 89 cells (T-P6) and our own repeat count (T-P8).
- Wrong in `docs/lab/songwriter-guide.md:38`, also on main: "plan-only versus tool use is not yet measured" (T-P10).

## Real gaps in the product

1. **The single-agent comparison cannot be run.** MG-1275 is recorded pass, but only its test calls the planner
   (`src/orchestration/matched_budget_arms.cpp:34`). Its acceptance asks for a plan only, so the pass is right. No task,
   because the study (RP-331) waits for the owner.
2. **The critic does not check the brief** (`src/orchestration/independent_critic.cpp:92`). MG-2019 AC-2, pending.
3. **Bench tool limit.** The default is still 6 (`include/midigenesis/evolution/comparative_benchmark.h:181`). T1b met its
   rule for 12. MG-1812 AC-2 (pending) changes it only when the owner approves. This affects the bench, not the studio.
4. **Role answers are still cut at 400 tokens** (`src/orchestration/specialists/specialist_util.cpp:155`,
   `theorist.cpp:443`). MG-1313 AC-1, pending.

No engineering task without an id was found. Words searched in the engineering ledger: single agent, matched budget, tool
iteration, role answer, same family, critic and brief, resample, redraw, wrong fact, identical notes, persona, lead sheet, judge.

## How the counts were made

- Cells: `claude-direct-mgl` and `claude-tools` in `midi/T1-s2`, `T1-s3`, `rc1-supp/RR/RR-1a`, `RR-1b`, `rc1-supp/RRX/P3-33`
  to `P3-36` with `P3-33-e2` and `P3-34-r2`, and `rp031` (stage 1, stage 2, var-a). All record the same system prompt hash,
  medium effort and 8,192 tokens, except the two interrupted runs, which have no result file.
- Accepted = status `ok`. Rows copied forward by a resumed run count once. The last attempt of a cell counts.
- Up to k direct attempts: the exact average over every order of a brief's recorded direct cells, without replacement.
- Repair: cells with one repair, accepted or not. Fresh: first plans accepted with no repair.
- Intervals: whole briefs resampled 10,000 times, seed 20261222, 90% percentile.
- Two corrections after a first run: copied rows had been counted twice in the cost, and RR-2 was dropped because it holds
  only the tool arm. A random-order simulation over T1, RR-1 and P3 gave the same k = 3 values (0.855 for 0.201 USD).
- Limits: the arms ran at different times, the number of direct attempts was chosen after seeing the totals, and
  a brief's own refused first plans are in the T1, RR-1 and P3 fresh rates, which lowers those rates a little.

## Not checked

The literature was taken from the technical report and the claim records; no source was reopened. Request bytes were not
compared. The items marked "not checked" in the table stay open.
