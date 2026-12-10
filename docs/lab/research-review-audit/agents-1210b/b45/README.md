# b45: RR arm samples (RR-1 direct as A, RR-2, RR-3, RR-4, RR-5)

Research doc-only agent, 2026-12-10. Exploratory post-RC1 replication supplement; not evidence, not an RC1 entry.
Outcome-blind: no MidiGenesis-out file, run log or wire log was opened. Field layouts come from source at 3190b5597
through `git show` (real_validation.cpp cmdAiSong :2896-3211, wireLogTotals :575-620, bench mgl names :2390;
studio_core.cpp emit :467-490; studio_lab.cpp cmdRank :491-500; ranking.cpp selectionJson :547-578). The tests use
synthetic files only.

RR-1's own replication verdict and its pooled T1 + RR-1 row stay with agents-1210b/b31 (`paired_analysis.py rr1`).
This folder covers everything else the protocol registers for the RR samples. It imports b31's cells.jsonl reader,
G2 dedupe and G3/G4 classifier (`../b31/paired_analysis.py`), so both scripts share one rule set.

## Files

| File | sha256 | What |
|---|---|---|
| rr_samples.py | 0bd4e3cb4d54886d04ca1bf2aa43518004a96baa49148ec08ab2309c1684a836 | three steps: `lines`, `pools`, `arms` |
| make_fixtures.py | 67dc5df3ccd8925ee5b73264d2474ba4486f48e1cc3e23ec5d73356c68913965 | synthetic RR-1..RR-5 trees in the rr.sh layout, RR-1a/RR-1b split, segment copies, a stray -a2 folder, rank files, scored arms CSV; planted answers |
| test_rr_samples.py | a8267d24ce5052fb5656aac6faba3b50597093c15c44a8576233a2f429b5a0ac | 26 tests, all pass (`python -I -B test_rr_samples.py`); b31's own tests still pass |

Python standard library only. Run with `python -I -B`.

## What each step does

**`lines`** reads process fields only. It runs no binary and sends nothing.
- Bench lines (RR-1, RR-2, RR-4): the cells.jsonl records.
  - G2 per (line, arm, prompt, seed): the last attempt with input + output tokens > 0 (§45.1).
  - G3: a 0-token cell, or 0 output tokens with a provider or transport code, is refused. It is out of the primary
    and counts 0 in the sensitivity row.
  - G4: a cap or budget code is operational missingness, also 0 in the sensitivity row.
  - A cell absent from cells.jsonl was never started (missing, not failed). The bench writes no record for a
    refusal before sending (real_validation.cpp:2379-2383).
  - Records outside the registered arm, seeds or briefs are listed and dropped.
- **Rulings §52 split:** RR-1 may be given as `--bench RR-1a=DIR --bench RR-1b=DIR`. Both folders are read in that
  order as one RR-1 sample. `--billed RR-1a=..`/`RR-1b=..` are summed. `--cut RR-1a` with RR-1b present is an error.
  The A sample is RR-1's claude-direct-mgl cells at seeds 31 and 32.
- **RR folders (rulings §62).** On a key refusal rr.sh copies the folder to `<folder>-seg<N>-copy` and resumes in
  `<folder>` from its checkpoint, so nothing is resent and the final folder holds the whole resumed record.
  - One cell or brief is the final folder. `-segN-copy` folders are segment evidence only: they are counted and
    listed per line, never read as a separate attempt or sample, and their USD is shown but not added.
  - Bench: the final folder's cells.jsonl is deduped by G2 over the whole resumed record; sibling segment copies are
    listed. A segment copy given as a line folder is an error.
  - A `-aN` folder at or under a given RR folder (or beside it) is an error, and it is never read.
- Aisong lines (RR-3, RR-5): `--aisong RR-3=<RR dir>` reads `<RR dir>/RR-3-P0nn` (final) and
  `<RR dir>/RR-3-P0nn-segN-copy` (segments). RR-3 and RR-5 may share one parent folder; each line skips the other's
  folders. Two final folders for one brief, or segment copies without a final folder, are errors.
  - G2 over the whole resumed record: the brief reached the model if the final folder or any segment copy has
    `wire_log_totals` tokens. The outcome fields are the final folder's.
  - A usable plan is `plan.real_path == "ok"`. Otherwise the result is a failed outcome (ITT 0; includes the
    1386e257b plan refusal), unless a cap code makes it G4.
  - The route after a usable plan is completed (`final.committed`), route_failed, or cap_after_plan (§20.6: the plan
    is still realised, and the route failure is counted).
- RR-4 (D draw 3):
  - With `--rank`, each brief's `rank.json` envelope is read. The selection is the first `ranking.order` entry with
    the lowest rank, and its file and seed come from `pool.members`.
  - A brief with no compiled plan is failed when all 10 cells are model outcomes (see Q9).
- Cost (G5, §45):
  - Bench lines take billed USD only from `--billed`. cells.jsonl `usd` is not used.
  - Aisong lines use the sum of the final folders' `wire_log_totals.charged_usd` (the wire-log sum, §35) unless
    `--billed` is given.
  - `--booked` is shown beside as booked-not-billed.
  - The total is checked against the 150.00 cap. A missing billed figure makes the total not estimable.
- Cut rule (§3): with `--cut LINE`, any later line given is an error. A line missing before the last given line is
  also an error.
- Outputs:
  - RR-T4 (per arm sample: units, plans usable, ITT 0, route failures, missing_s0, not_run);
  - per-line counts, expected counts (b4 check 2) and billing reruns;
  - the aisong 6.00 USD per-brief tail alarm;
  - with `--cells-out`, a CSV skeleton of RR rows for the offline scoring step.

**`pools`** writes RR-4's `P0nn/pool.json` in the candidates form and `missing.csv` exactly as R-5 D1 (rulings §3):
- every existing `mgl/claude-direct-mgl_P0nn_<seed>.mgl` for seeds 21-30 at its own cell seed;
- absolute paths;
- an empty candidates list when there is none.

The lead then runs `studio lab rank --pool .. --ranker composite --json` with the frozen binary.

**`arms`** runs after the registered offline realisation and scoring. Its input is one CSV for all arm samples, RC1
and RR: `arm, brief, sample, set (rc1 | rc1x | rr), primary (1 = the registered RC1 cell), cls (ok | failed |
missing_s0 | not_run), v1..v5` (e63 `share` at engine seeds 1-5).
- Cell value is the mean over the 5 seeds (rp031-report step 9).
  - ITT: failed = 0.
  - PP: only cells where all 5 seeds realised.
  - s0: ITT with missing_s0 = 0 (the G3/G4 sensitivity row).
- RR-T5, per arm and scenario (RC1; RC1 + RR; and, if rc1x rows exist, RC1 + RC1 extra with and without RR):
  - median over briefs of the per-brief range and SD;
  - the per-brief sample counts;
  - the number of briefs where validity differs.
- RR-T6: per-brief contrasts C - A, C - B, C - D with n, median difference, Hodges-Lehmann shift, min, max and sign
  counts.
  - The rows are the registered cells (a cross-check only; RC1's own values come from the registered analysis), then
    each scenario.
  - The output has no test, no p value and no Holm adjustment.

## Usage

```
python -I -B rr_samples.py pools --line RR-4=<OS>/RR-4 --out <OS>/RR-4-rank
python -I -B rr_samples.py lines --bench RR-1a=<OS>/RR-1a --bench RR-1b=<OS>/RR-1b --bench RR-2=<OS>/RR-2 \
    --aisong RR-3=<OS>/RR --bench RR-4=<OS>/RR-4 --rank RR-4=<OS>/RR-4-rank --aisong RR-5=<OS>/RR \
    --billed RR-1a=<USD> --billed RR-1b=<USD> --billed RR-2=<USD> --billed RR-4=<USD> [--booked ..] [--cut RR-n] \
    --cells-out rr-cells.csv --md rr-lines.md --json rr-lines.json
python -I -B rr_samples.py arms --cells all-arm-samples.csv [--brief-agg mean|median] --md rr-arms.md --json rr-arms.json
```

`arms` waits until T6 (RC1's registered analysis) exists (b4 Part 3 check 5). RR rows never replace RC1 rows.

## Ambiguities: the protocol leaves these open (the script's choice is labelled and needs a ruling)

- **Q1. C sample numbering collides with R-6.** Rulings §34 maps C4 = RR-3 and C5 = RR-5, but R-6 already ran a "C4
  tail" (a fourth C sample on P001-P015, spend plan rank 6). The registered C variance set (S1) is C, C2 and C3.
  - Script: RR-3 and RR-5 are labelled by line. The R-6 tail goes in as `set = rc1x` and is reported in separate
    scenarios, never silently in "RC1".
  - Needs a ruling: is the R-6 tail part of the "without RR" baseline?
- **Q2. A and B numbering gap.** RR adds "samples 6-7" to arms that have 4 RC1 samples, so sample 5 does not exist.
  This does not affect the statistic, and the script labels samples by line and seed.
- **Q3. SD convention.** The registered "per-brief SD" does not say n - 1 or n. Script: sample SD (n - 1,
  `statistics.stdev`).
- **Q4. Which values feed the variance statistic.** T6 says "adherence" without ITT or PP. Script: reports both, plus
  the s0 row.
- **Q5. Per-brief arm value with several samples, for "contrasts recomputed with all samples".** Script: the mean over
  the brief's available samples. `--brief-agg median` is the alternative. (In RC1, each draw for D is one sample.)
- **Q6. A plan that realises at only some engine seeds.** Script: an unrealised seed counts 0 under ITT (mean over 5),
  and the cell is not PP.
- **Q7. `share` null (no stated attribute).** Script: the brief is dropped from every arm and listed.
- **Q8. Arm C cap stop after the plan exists.** G4 (cap mid-cell = missingness) and §20.6 (plan exists, so realise
  it; route failure counted) disagree.
  - Script: the plan is usable, and the route is recorded as cap_after_plan and counted among route failures.
- **Q9. D draw with no compiled plan and some cells refused, capped or not run.** Script:
  - failed only when all 10 cells are model outcomes;
  - not_run when none ran;
  - otherwise missing_s0.

  Briefs with a usable plan but no rank.json are `pending_rank`, which `arms` refuses.
- **Q10. RR pool membership.** As R-5 D1, a pool lists every existing .mgl, not only status-ok cells. The bench writes
  an .mgl whenever the answer held one (real_validation.cpp:2390), so a plan that failed bench validation could enter
  the pool.
- **Q11. Settled by rulings §62** (lead's answer): see "RR folders" above. One assumption remains for the lead to
  confirm: the resumed process appends to the final folder's wire log, so its `wire_log_totals.charged_usd` covers
  segment 1 too. The script bills the final folder only and shows the segment copies' USD beside it, never added.
- **Q12. Tail alarm on bench lines.** The 6.00 USD per-cell alarm cannot be checked from G5 sources, because
  cells.jsonl `usd` is not billed USD. The script checks the per-brief alarm on aisong lines only. The driver's own
  alarm log is the record for bench lines.
- **Q13. Hodges-Lehmann with zero differences.** These are descriptive rows, so zeros are kept in the Walsh averages.
  The registered Wilcoxon drops zeros.
- **Q14. Briefs left with one sample after missingness.** They are left out of the range and SD medians and counted
  in `samples_per_brief`.

Not checked by the script (process fields from the driver logs): the 22:30 EST start limit, the per-line cap value C,
re-hash 46/46, key switches, and whether MIDI, T1b or T2 ran between lines.
