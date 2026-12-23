# What did each recorded experiment really compare?

Group R82, 2026-12-23. Plan written at 05:54 EST, before the units were counted. No result is in this first version.

## Plan

**Question.** E51 was planned on 72 song versions, but only 15 were read. The refusals stood in the run folder and in no paper. Does another
entry hide the same?

**Entries.** The run of record of each entry, as named in the "Run path" column of `docs/lab/paper/experiments.md` section 5.3. Left out: E51
(done already) and the two sealed entries. E26 was never started, so it has no folder. E15, E32, E44 and E52 have no result by their own status.
They are listed, and their units are counted where the folder allows it.

**Steps.**
1. A script beside this page reads the result, coverage, steps and recorded offline call files of each run. It never opens request logs,
   prompts or reply texts. It gives one row per entry: units planned, units with a value, units refused, failed, skipped or undetermined, and
   the reasons with counts.
2. The script looks inside every recorded call. A call with exit 0 counts as a hidden refusal when some part of its answer holds an `error`.
3. An entry is flagged when more than 5% of its units are missing, or when the missing units are of one kind.
4. For each flagged entry the three papers are searched for a line with the number. If there is none, a sentence is proposed as an old/new pair.
5. For each flagged entry: can the missing units change the stated outcome? No new outcome is computed.
6. One planted fault: in a copy, one good answer inside a call with exit 0 becomes a refusal. The script must report it.

**What counts as expected.** Some entries plant faults, so that refusals are their measured outcome (E05, E06, E34, E35, E36, E47, E49, E50, E60).
There a refusal is a value. A missing unit is one that has no verdict at all.
