# S4: Round 8 engineering progress (read-only input for steer.md section 13)

Research agent, doc-only, 2026-12-10, refs read about 10:17 EST. Branches were read with `git log`, `git show` and
`git ls-tree` only, from the research-paper worktree. Nothing was built, run, committed or sent. The refs moved while
this was being read: `origin/round8/integ` went from 597bcf918 (23:26 Dec 9) to 5d44e5c5d (10:15 Dec 10), which equals
the `round8/integ-next` line. The local `round8/integ` (463505914) is stale. All counts below use the refs as they stood
at 10:17 EST.

## 1. What the plan asks for

- Master plan: `docs/lab/engineering/rounds/round8/round8-master-plan.md`, 1595 lines, last changed in 73926b254
  (`round8/refactor`, the same bytes on `round8/integ-next`). It defines contracts R8F01..R8F46 (section 6) in five waves
  and 22 groups (G1..G22, `round8-plan.md`).
- An unmerged chore, `chore/r8-living-backlog` 5fdd61e89, turns the plan into a 22-line stub that points to
  `docs/lab/engineering/backlog.md` Part B. It is in neither main nor `round8/integ`.
- Ledger allocation: `mg_ledger extend --round 8` appended **127 records, MG-1000..MG-1126, all `pending`**. The
  pending ledger is in `.autonomy/ledger.json` on `origin/round8/integ` and on `round8/integ-next`, where
  `round8.new_count` is 127. The ledger has 1120 records in total: 931 pass, 186 pending (the 127 plus 59 older ones)
  and 3 blocked. The stale local `round8/integ` still shows 111 (MG-1000..1110). Main's ledger has no Round 8 change:
  993 records, max MG-993, MG-769 pass.
  Command: `git show <ref>:.autonomy/ledger.json`, then counting `state` over ids >= 1000 with `python -I`.

## 2. What has converged (computed)

| Measure | Value | Command / source |
|---|---|---|
| Round 8 commits not in main (all `round8/*`, local and origin) | 1818 | `git log --oneline --branches='round8/*' --remotes='origin/round8/*' --not main \| wc -l` |
| Subjects containing "converge" (any case) | 107 | same range, `--format=%s \| grep -ic converge` |
| Strict Spec Kit converge-step subjects (`MG-x converge...`) | 73 | `grep -iE '^(MG-[0-9a-z/ ,.-]+) (/speckit-)?converge'` |
| Distinct ids named in converge subjects | 76 (67 ledger ids, plus 9 sub-ids such as MG-1031b, MG-1079b, MG-1083b/e/f/h/j/k) | `grep -oE 'MG-1[0-9]{3}[a-z]?' \| sort -u` |
| Round 8 spec folders on `origin/round8/integ` | 100 (these include sub-id folders) | `git ls-tree -d specs/ \| grep 'specs/1[0-9]{3}-mg-1'` |
| ...with every task in tasks.md ticked | 90 | count of `- [ ]` = 0 per tasks.md |
| Ledger ids with no spec folder on any `round8/*` ref | 29 | listed in section 3 |

The brief estimated "about 79" converge commits. There is no single count. It is 73 strict, 76 distinct ids or 107
loose matches, depending on the rule used. Several groups ran converge inside implement commits and never wrote a
"converge" subject. MG-1000..1004 (G1), MG-1047 and MG-1059 are examples, and their tasks are fully ticked. The best
proxy for "implemented and converged" is therefore **about 90 spec folders fully ticked on the integration line.**
The `integ-next-report.md` on `round8/integ-next` lists 26 group branches merged, with conflicts and fixes. Still in
progress: `round8/mg-1074-1077-taskpaths` (MG-1074 17/17, MG-1075 14/18, MG-1076 0/11, MG-1077 0/12) and
`round8/mg-1083bcd-famd` (MG-1083c2 at T011, f2c0206b0).

## 3. Biggest gaps

1. **Wave 5 (G22) has barely started.** It is 21 ids. 20 have no spec on any branch: MG-1095..1098, MG-1100 and
   MG-1112..1126. The one that has a spec, MG-1099 "docs below 40", has 0/19 tasks done. These ids cover
   qualification, final readiness, the 14 final documents and the doc-consolidation waves F43-A..G. Research's
   paper-side merge map (rulings §26, a9) is ready but runs only after the experiments end.
2. **Python closure (G19) is not done.** MG-1084 (no-Python policy and retirement) and MG-1085 (entry retirements)
   have no spec. Both are gated on X06 by the plan.
3. **Reliability and DAW tail.** MG-1091 (DAW support claims) and MG-1094 (sanitizers, platform matrix) have no
   spec. MG-1090 is at 8/12: Part B is open "for the owner REAPER run" (937eea273).
4. **Content ids without specs.** MG-1104..1107 (REV12 composites and the independent port of the baseline composite
   members) and MG-1111 (E32 album route) have none.
5. **Partly built.** MG-1022 0/15, MG-1027 0/13, MG-1058 0/12, MG-1109 9/24, MG-1103 7/14, MG-1079 24/29.
6. **Integration-line debt** (`integ-next-report.md`, "Left open"):
   - `governance.r6_evidence_build_record` (EBR-007) fails by design until a new evidence build record exists
     after the merge.
   - The new arrange<->analysis include cycle (MG-1054) is recorded, not fixed.
   - 54 disposition rows were defaulted to "keep" for the owners to review.
   - The targeted chunks for evidence, oracle, research, core, cli, mcp, studio and gui were not run, because
     builds were paused for 0xc0000142 popups.
7. **Research rulings to land on branches** (rulings-2026-12-10 §21, §23; agents-1210/a5, a6, a7):
   - MG-1048 PD-01/PD-01b: the Wilson endpoint residue is fixed in product and stats.py after the window. No
     tolerance is widened.
   - PD-02 "no trials" null.
   - A dated amendment for `mg.stats.indices/1`.
   - MG-1083j: the reference stays, with parity at relative 1e-10.
   - TOST conventions become contract text. `tost_paired` waits for the exact HL interval.
   - MG-1109 FR-005 wording and MG-1046 counting units.
   - MG-1054..1057 spec wording fixes before their gate.
   - MG-1059 sentinel default.
   - MG-1102 PL-01..05. N_base/N_scope need a named product component under a new id before S11-8.
   - The MG-1103 fixture texts.
   - The OD-R8-15 audit of the 34 historical-parity files: 24 migrate, 8 keep then migrate, 2 keep (E43, E63),
     0 retire.

## 4. C++ migration status

- **Python census** (MG-1082, `tests/governance/r8/python_census.tsv` on `round8/integ-next`) has 272 rows:
  - 187 `pending` (MG-1083: 138, MG-1085: 42, MG-1084: 7);
  - 74 `historical`;
  - 11 `exception` (Spec Kit 6, theory-reference 2, stats-oracle 1, citations 1, daw-host 1).

  Tracked `.py` files outside holdout-named paths: 271 on main and on integ-next, and 267 on
  `round8/mg-1083bcd-famd`. **No Python has been deleted on the integration line yet.** Family D
  (`tests/governance/r8/family_d.tsv`) has 22 active-check, 34 historical-parity, 80 helper and 2 oracle rows.
- **Stats parity oracle.** MG-1047/1048 (G11) have a native independent oracle under `tests/oracles/stats_methods`.
  The three-way parity is reported as "identical 1976, divergences 0" (a2a4da289), and MG-1048 converged (5caae8d58).
  MG-1083j (3-way parity at relative 1e-10) converged at 3ee5ad548. `scripts/experiments/stats.py` stays as the
  parity oracle under CLAUDE.md until `governance.r6_stats_parity` covers every method. The TOST/HL item (a5 §5) is
  still open.
- **mg_evidence.** C++ files under `tools/evidence` grew from 153 (main) to 198 (integ-next). Oracle C++ files under
  `tests/oracles` grew from 35 to 83 (`git ls-tree -r ... \| grep -cE '\.(cpp\|h)$'`). The kit (MG-1042..1046) and
  the native sources check (MG-1017) were added. Research's a6 §4.2 asks that the SQLite fault oracle become a native
  judge under a new id, not a third Python exception.
- **Docs Python exception.** It is not started and the plan conflicts with it:
  - No `manual/`, Sphinx config or docs CI job exists on any ref (`git log --all -- 'manual/*'
    '.github/workflows/docs*' 'docs/conf.py'` is empty). The census has no docs row.
  - The master plan still says "No Sphinx/MyST/Sphinx-Needs" (policy A, line 37). It retires DM-031/DM-033, and its
    R8F35 allows "only Spec Kit/required Ableton" Python.
  - CLAUDE.md (547e7db7f, steer 11.10) now names a narrow locked docs-Python environment from Wave 0.

## 5. Merge rule

CLAUDE.md on main, "Freeze transition", owner amendments 2026-12-09:
- Round 8 lives only on `round8/*` branches.
- Its ledger allocations live only on `round8/integ`. Main's ledger has no Round 8 change, which is confirmed above.
- Round 8 merges into main through batch gates only once the experiments are done: RP-031 stage 2, R-1..R-6, all 40
  offline entries recorded, E43/E63 `not_run holdout_sealed`, and research's T6 verdict.
- The merge happens while the MIDI lane runs. Gates never touch the frozen bin-root or the run folders.

At 08:55 EST, a4 §2 reported:
- no offline entry had a valid run of record;
- the quiet window (E06/E29/E41/E46/E49) is set for Sunday;
- paid lines (T1b, T2, RR, plan16k) are still running or queued (rulings §27).

So the merge condition is not met. The integ-next line exists so that the later merge is fast.

## Open questions for ChatGPT

1. Wave 5 (21 ids) and G19 (Python retirement) are almost entirely unspecified, and both depend on X06. Should they be
   specified now on branches, during the run window, or should the slots go to finishing the 10 partly built
   features and the a5/a6/a7 rulings first?
2. The master plan forbids Sphinx, but CLAUDE.md now permits a narrow docs-Python environment. Which one should
   `backlog.md` Part B carry, and should the census gain a `docs` exception class before Wave 0?
3. EBR-007 cannot pass until a new evidence build record exists after the merge. Should the first Round 8 batch gate
   on main take a recorded EBR-007 exception, or should a fresh evidence build record be its first step?
4. The converge count depends on the rule used: 73 strict converge commits, 76 ids, or 90 folders with every task
   ticked. Should `mg_ledger premerge` require a dedicated converge commit per id, so the evidence for convergence is
   uniform before the Round 8 passes are recorded?
5. Is a single large integration merge of about 1800 commits and 26 groups into main safer than several smaller
   batch gates (by wave), given the 0xc0000142 test pauses and the untested chunks?
