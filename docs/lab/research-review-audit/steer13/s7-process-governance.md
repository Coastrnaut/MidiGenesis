# Steer 13 input S7: process and governance

Research input for steer.md section 13 "Steering round 3", 2026-12-10 (EST). Doc-only. Measured on `research/paper`
at `d111ce2f0` and on local `main` at `64c2a9900`. Nothing was built, run, merged or moved. Every path search excluded
`':(exclude,icase)*holdout*'`.

## 1. Docs reduction to under 40 (MG-1099)

- **Where we are.** `doc-count-40.md` (research, `af657e285`) counts 11,854 tracked md/txt files (10,248 of them in
  `specs/`) and 13,579 under the Round 8 "union" basis. The research cut alone barely moves the total; `specs/`
  dominates it (section 2 of that file).
- **The counting rule is settled.** Owner, PM session, 2026-12-09 evening: "Also count tool READMEs" (option 2 in
  `doc-count-40.md`). Test, script and example READMEs (43) count and fold into one engineering testing volume.
  `specs/`, test fixtures and tool config (`.claude`, `.specify`) are excluded. The Round 8 plan's "12-14 total"
  becomes a hard cap of 39. The packet case lands at about 32.
- **Paper side mapped.** `agents-1210/a9-paper-merge-map.md` gives each of the 562 tracked files under
  `docs/lab/paper` one target: 527 into topic files, 7 records, 28 deleted with history in git. After the cut,
  research holds 11 topic files and 8 records, 19 in all. The packet sum is then 34 or 35 of 39.
- **Owner answers** (rulings-2026-12-10.md section 26, PM session 09:26 EST, verbatim): "Count them"; "researches
  merge plan, but dont lose the assertion outline"; "Count after fixing (Recommended)". So protected files count;
  research runs the merge; `assertionoutline.md` (20 claims, 80 reasons) stays whole (answer 8); the count is taken
  after fixing.
- **Still open.** A second map for research files outside `docs/lab/paper` (answer 6). `v2/reproduction-rules.md`
  stays until `mg_evidence reproduce` stops reading it by fixed path (answer 4; `tools/evidence/reproduce_track.cpp`).
  The 8 files `tools/integrate.py` writes merge only once the C++ citations work replaces it (answer 7). Hash-pinned
  working files are deleted only after X06 plus an amendment (answer 3). Execution waits until the experiments end.
- **Tool trap.** With Git 2.55.0.windows.3, `git ls-files -- docs/lab/paper ':(exclude,icase)*holdout*'` returns 0
  files. Every brief must use the `':(icase)docs/lab/paper/'` form (rulings section 26).

## 2. Branch consolidation

From `git branch -a` (holdout-filtered), 37 refs: 21 local branches, 15 remote, plus `local-main`. 14 local
branches are `round8/*`, and 8 of them are also on origin. Divergence against `main` and the integration branches,
from `git rev-list --count`:

| Branch | Ahead of main | Not in `round8/integ-next` | Last commit (EST) |
|---|---:|---:|---|
| `round8/integ-next` | 1,646 (106 merges; about 119 MG ids) | 0 | 12-10 10:00 `1c9d3c27f` |
| `round8/integ` (local / origin) | 62 / 68 | 0 | 12-09 21:46 / 23:26 `597bcf918` |
| `round8/refactor` (master plan) | 19, 45 behind | 0 | 12-09 16:53 `73926b254` |
| `round8/r8-rulings-a5a7`, `r8-positions-a6` | | 17, 15 | 12-10 10:14, 10:00 |
| `round8/mg-1074-1077-taskpaths`, `mg-1083bcd-famd` | | 43, 49 | 12-10 10:03, 09:48 |
| `round8/e32-nonfinite` | | 1 | 12-10 10:00 |
| 6 `round8/plan-*` branches (local only) | | 4-10 each | 12-09 17:34-17:43 |

Findings. (a) There are two integration branches. `integ` holds the pending ledger by the 2026-12-09 rule (CLAUDE.md,
"Freeze transition"), but `integ-next` carries about 25 times the work. (b) The six `plan-*` branches have been idle
since 12-09 17:43 and hold 4-10 unmerged planning commits each. (c) One merge of about 1,650 commits into `main` will
be a single, very large gate. Non-branch clutter: `.claude/worktrees/` holds 255 loose files, 195 of them `.log`
(56 `gate-*.log`), even though CLAUDE.md "Clean up after agents" says old build and gate logs are deleted at every
heartbeat.

## 3. Agent and slot throughput rules

CLAUDE.md (`547e7db7f`, 341 lines, about 5,500 words) splits the throughput rules across six overlapping blocks:
"Use multiple agents", "Speed rules", "Feature groups per agent", "Cycle-time rules" (9 items, item 6 rejected),
"Throughput rules" (5 items, item 2 superseded), and "Slot rules" (A-C plus three later token amendments). The
current state takes several reads to piece together:
- agent count: 6 → 5 → 6-7 → "6 to 8" (Freeze transition, 2026-12-09 ~17:10);
- tokens: 5 build tokens → 3 while a gate runs (12-06) → 4 build + 3 test pools, 3/2 during a gate (12-07,
  conditional on `build/test-token-pool` being gated);
- one group of about 5 features per agent on one branch (12-05 lesson);
- warm slots `slot-1..8` with Ninja and sccache;
- a heartbeat (`sleep 1800`; 45 minutes with no commit and no process means stalled) and a 30-minute bound on any
  agent step.
Every rule was added after a specific incident (the dated "lesson" lines). None of them has been removed; they were
only overridden in place.

## 4. The popup lesson (0xc0000142)

Under agent load, child processes failed DLL init (0xc0000142), and Windows showed a modal "Application Error" box
on the owner's desktop. The owner decided on 2026-12-06 to fix this in code only, with no machine-wide ErrorMode or
desktop-heap change (memory note `no-machinewide-errormode.md`). The fix took 12 commits mentioning 0xc0000142
(9 on 12-06, 2 on 12-07, 1 on 12-08). Among them: `8cd552687` (C6: `mg_job_run` sets the error mode first; gate and
token ctest run through it), `fc6b8df21` (C8 retry), `9fff85a10` (C17 fail closed), `e3a62ec32` (C26 private
non-interactive desktop) and `763083c5d` (MSBuild node reuse off in `cmake/gate.cmake`). The retry rule now sits in
`src/platform/*_windows.cpp`, `cmake/build_token.cmake`, `cmake/gate.cmake`, the MG-966 test harness and
`scripts/experiments/{evidence,freeze,run_experiment}.py`. CLAUDE.md keeps only a parenthetical at line 103. The
lesson held: the fix is in code and portable, not in the machine. The cost was spread over a dozen chores, because
load (too many processes started at once) was the root cause and was capped only later by the token pools.

## 5. Rule load in CLAUDE.md

There are 58 ISO dates from 2026-11-30 to 2026-12-09, and 53 of them are "owner …"/"lesson …" dated clauses. By day:
12-03 8, 12-04 9, 12-05 14, 12-06 9, 12-07 5, 12-08 2, 12-09 7. The file also has 10 "Owner amendment" blocks and
8 "lesson 20xx" items. The authoritative-scope line alone points at four plan generations (Round 8 master plan,
autocreator.md Round 6, archived Rounds 3-5). The Freeze-transition paragraph states three successive versions of
the Round 8 merge rule and marks which one replaces which. An agent has to resolve these supersessions by reading
every line. The project memory index has the same problem: several notes are listed twice under different names
(for example "Round 6 spend cap"/"Round 6 paid cap", "Post-experiments sweep" ×2, "Times in EST" ×2).

## 6. What to simplify (proposals)

1. **One rule card per topic, current state only.** Rewrite CLAUDE.md as about 120 lines of what is in force now
   (agents, tokens, gates, platforms, Python exceptions, offline/consent, git). Move the dated history into one
   `governance-history.md`, which counts against the 39-file cap and is cited by commit. Each rule names its owner
   decision by date in a single trailing tag, not inline prose.
2. **Merge the throughput blocks** into one table: agents 6-8; tokens 4 build + 3 test (3/2 during a gate); `-j 8`
   below-normal; groups of about 5 features; targeted tests; one full gate per batch; heartbeat 30/45 min.
3. **Collapse to one integration branch.** Retire `round8/integ` into `integ-next` (or rename it), carry the pending
   ledger there, and fold or delete the six idle `plan-*` branches after a one-line keep/drop audit. Then merge into
   `main` in 3-5 staged gates by subsystem rather than as one 1,650-commit gate.
4. **Make cleanup mechanical.** Have a CMake target or `mg_ledger` subcommand delete `.claude/worktrees/*.log` older
   than 24 h, so "clean continuously" stops being a rule an agent has to remember.
5. **Retire superseded lessons when their tool lands.** For example, once `mg_job_run` and the token pools enforce
   process caps, the 0xc0000142 note becomes a code comment, not a rule.
6. **Execute MG-1099 in two passes**: the paper map (ready), then the second research map and the engineering
   volumes. Gate the count with one CTest that fails at a 40th counted file (R8F44-AC01), so the cap stays enforced.

## Open questions for ChatGPT

1. Should CLAUDE.md hold only the current rules, with history in one separate file? Or does the inline dated
   provenance prevent re-litigating decisions enough to justify its cost to agents?
2. For a merge of about 1,650 commits and about 119 MG ids from `round8/integ-next` into `main`, which is safer:
   staged gates by subsystem, or one batch gate plus a fix round? How should the branch-local pending ledger be
   replayed?
3. MG-1099 sums to 34-35 of 39 with 8 research records kept byte-preserved. Is a git-tagged archive commit plus a
   history locator table a sound substitute for keeping registration files on disk after X06?
4. Six overlapping throughput rule sets grew out of incidents. What is a minimal, measurable set (for example tokens
   plus a heartbeat) that would have prevented the same incidents?
5. Should rules with a mechanical check (cleanup, the doc cap, the checklist ticks) be moved out of prose entirely
   and into CTest or tool checks?
