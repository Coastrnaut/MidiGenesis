# Three P1 items to the end: RP-193, RP-031, RP-189 (2026-12-23)

**Answer.** RP-193 and RP-031 are met once the texts below are in. RP-189 is met after one number and two table rows are changed. I compared
859 printed values with my own count from the stored files: **0 differ**. One sentence in both papers is wrong (P021, below); no result changes.

The second reads were not finished before today. RP-193 had one on 12 December (`slotk-rp193-second-read.md`), without the raw adherence scores.
RP-031 had its numbers counted again (`xc13-referee.md`), but its trace rows and its review sheet were empty.

**Say this with the result.** The reader of 12 December was refused the score files in `MidiGenesis-tmp/xc13` by the permission system. I read the
stored copies in `MidiGenesis-out/rc1/round-level/xc13`, a folder my brief opens for reading. I did not open the refused folder.

## RP-193, supplement R-1 to R-6

| Part of the acceptance | Verdict | Evidence |
|---|---|---|
| Each block's 15 to 21 checks reported with source | met | 105 rows (15, 17, 18, 21, 16, 18), each with a source. The read of 12 December covered 57. Of the other 48 I checked 26 in full and 12 in part (below) |
| Frozen protocol sha256 unchanged | met | 0802454d...4205 at 943095e2f and today; paid-supplement-draft.md cbab5b65...138b, equal |
| 0 pooled or inferential statements | met | word search in the report and in `rp-paid-items.md`: the only hits are the lines that forbid them |
| Spend shown billed and booked | met | booked 88.974656, billed 88.765016 USD; mine are the same |
| Second read of the adherence values | **met here** | all cells, not a sample |

The other 48 checks, from the lead's logs (`checks.py`). In full: K02 (4 blocks), K04 (6), K07 (5), K09 (5: the program hash at each of the 111
starts), K14 (6: the blocks ended on 10 December at 06:23 EST, the quiet entries started on 12 December at 03:17 EST). In part: K11 (only
`result.json`, 111 files, all equal to the provenance table) and K12 (no output folder used twice, except R-1's second part, which continued the
first). Not checked: K08 for R-1, R-2, R-5 and R-6, and K15 (what research opened; no log can show it).

## RP-031, paid study

| Part of the acceptance | Verdict | Evidence |
|---|---|---|
| `rp031-report.md` has no empty slot | met by its successor | `v2/rp031-report-v2.md` has 0. The old file still has 288 on purpose: v2 replaced it (deviation 003, rulings §180) |
| Every number traced to a released file and its sha256 | met once the row below is in | the adherence cells had no row. `trace.tsv`: 270 cells, 700 score files, one sha256 each |
| Method-8 bytes unchanged | met | stats.py b037dabb...fe59 and experiment_stats_proportion.cpp 01b08b87...bf1e at 3190b5597, equal. The program's hash is as recorded; I did not hash the program again |
| Non-writer PASS | **PASS**, with one sentence to correct | this page; the sheet is filled in below |

## What I counted again

From 1,808 stored score and rank files (each equal to its line in the stored hash lists): 718 values, 0 differ. From status, cost and stop reason
per cell (`cells.jsonl`, `room.log`, `attempts.md`, `xc07-provenance.tsv`): 141 values, 0 differ.

Included: the 195 cells of R-2 to R-6; report tables T3, T3b, T3c, T4, T5, T6 and all of T7; the supplement and cost tables of the manuscript.

| Value | Printed | Mine |
|---|---|---|
| C against A: signed-rank sum, raw p, Holm p | 157, 0.000317, 0.0006 | 157, 0.000317, 0.0006 |
| C against B | 351, 1.49e-08, <0.0001 | 351, 1.49e-08, <0.0001 |
| C against D | 40.5, 0.1172, 0.1172 | 40.5, 0.1172, 0.1172 |
| Planned, accepted, failed (and 1 excluded) | 1,065, 328, 736 | 1,065, 328, 736 |
| RP-031 booked, USD | 71.075888 | 71.075888 |
| Power at the printed shifts (20,000 draws of my own) | 0.80; 0.36 for n 10, d 0.48 | 0.79 to 0.81; 0.358 |

Fixed-seed sample (`random.Random(1223)`, 30 cells, 0 differ): R-2 high P007 P008 P010 P015 P016 P017 P022 P026 P029 P030; R-2 low P001 P002
P004 P010 P019 P024; R-3 P009 P018 P020 P026; R-4 low P004 P008 P012; R-4 high P008 P020; R-5 P016 P022 P028; R-6 P001 P005.

**Can the comparison fail?** Yes. Three score cells changed on purpose gave 27 differences, three changed plan records gave 11.

## The wrong sentence

The papers say that P021 (D mixolydian) could not score above 1/3. The frozen scorer (3190b5597, `src/analysis/brief_adherence.cpp:1032`) compares
the notes of the two keys. G major has the same notes as D mixolydian and counts as right. P021 scored 1.000 in R-3 and in R-4 low, and the
supplement table prints that. It came from `xc13-referee.md:46`, which looked at the RP-031 arms only.

`docs/lab/paper/manuscript.md:1320-1321` and `docs/lab/paper/v2/rp031-report-v2.md:460-461` (once in each file):

- OLD: "The estimate is only ever major or minor,⏎so the one mixolydian brief (P021) could not score above 1/3." (⏎ is the line break)
- NEW: "The estimate is only ever major or minor. For the one mixolydian brief (P021, D mixolydian) the rule counts G major as right, because it
  has the same notes, and D major as wrong. Every scored RP-031 song of that brief was read as D major and got 1/3."

## RP-189, inventory

The correction is 19 to **22**, not the other way round. The acceptance text and `rp-189/merge-map.md` say 19; the later list
(`lab-dispositions.md`, rulings §211) has 22, and I counted 22 in it (21 exist, `design/orchestration.md` is still to be written). 22 + 9 + 6 = 37,
under 40, only because records are counted apart (47 with them). In `docs/lab/paper/ledger.json`, once each:

- OLD "research target = 19, total < 40" → NEW "research target = 22 living documents (rulings §211; records counted apart), total < 40"
- OLD "one of the 19 research targets" → NEW "one of the research targets (22 since 2026-12-12)"

Main has 249 research files under `docs/lab`; 2 have no disposition. Both stay. Rows for `lab-dispositions.tsv` (tabs, CRLF line ends):

| path | on_main | size | last_commit | readers (code, doc, all) | disposition | reason | main_action |
|---|---|---|---|---|---|---|---|
| docs/lab/paper/rules/RP-723-rules.md | yes | 80499 | 2026-12-16 | - - - | keep-main | the one rules file, replaces the eleven old ones; folder read by the rules check (research_rules.cpp) | keep |
| docs/lab/paper/v2/closing-records-2026-12-12.md | yes | 32912 | 2026-12-12 | - - - | keep-main | closing record of the experiments, append-only, cited by deviations.md and the deviation log | keep |

Ten rows of the old rules files (`paper/rules/RP-239` to `RP-723-ledger-schema`) name files that are on neither branch. NEW reason for each: "merged into
RP-723-rules.md on 2026-12-16". **Copy to refresh:** the closing record on this branch lacks 32 lines that main has. Of the branch's 3,483 files 495 have no row, nearly all
written after 12 December. The other parts are met as `merge-map.md` records them; I did not walk the files again.

## Texts for the lead

- `rp-031/fill-record.md` §4, new row: "T7 adherence cells, and T3 to T6 which follow from them | as printed |
  `rc1/round-level/xc13/score-*/ARM/stdout/BRIEF_sPLAN-eSONG.txt` (arm R: `BRIEF.txt`) | 211edc707 | per file in `XC13-FILES.sha256` (66366852...4c12) | 9, 12".
- Same file, §5: Reviewer "R115, wrote no part of the fill"; Time "2026-12-23, 12:11 EST"; Items "all of T3 to T7"; Findings "P021 sentence, report line 461";
  Re-check "open until the new sentence is in"; Verdict "PASS for every number".
- `agents-1210b/rp193-supplement-report.md` §8, add: "Done on 2026-12-23: all values equal (p1-items-to-the-end-1223.md)."
- `docs/lab/paper/README.md`, below the known gaps (the signed text stays): "2026-12-23: the adherence values of R-1 to R-6 and of RP-031 were counted again
  by a second reader; none differs. This closes the second reads of RP-031 and RP-193."
- Ledger, RP-193: "done: 105 checks with source, protocol unchanged, second read finished 2026-12-23, 0 of 859 values differ (shared count with RP-031)".
- Ledger, RP-031: "done after the P021 sentence and the trace row are in: non-writer PASS 2026-12-23, method-8 bytes unchanged".
- Ledger, RP-189: "done after 19 is 22 and two rows are added; the recount and its test are MG-1126".

## Not checked

- **Closed (request logs, checkpoints):** token medians, wall times and tool-call share of arms C and C2; the cut-answer column of T7 for C and C2 (sums
  90 and 85) and the narrower cut counts; the split of the billed amounts per request. The failure codes of C and C2 were not compared either.
- The key estimates themselves: I read the key the tool stored, not the notes. The tool's own random draws for the T4 intervals (I used mine).
- The 73 attempt rows one by one, and the provenance table of the supplement report (its section 3).
- Scripts, outputs and `trace.tsv` (sha256 982712b9...2602) are in `MidiGenesis-tmp/research-r/runs115/`; run `recount.py`, `counts.py` or `checks.py`
  with `python -I`, the results folder and the worktree.

## Plan (written before anything was recomputed)

1. Look first whether the second reads already exist (rulings, git log, the pages of 12 to 23 December).
2. RP-193: count again from the stored score file of every song, with a script that shares no code with `rp_supplement.py`. All 195 cells of R-2
   to R-6 and the 90 of R-1, not only a sample. Each score file is checked against the stored hash list first, and each verdict is judged again
   from the asked and found value inside it. Then every number of these blocks in the manuscript and `experiments.md`. A fixed-seed sample
   (`random.Random(1223)`, 30 cells) is listed by name for a later reader.
3. RP-031: the same count for arms A, B, C, C2, D, R and var-A; tests written out here; one trace row for each adherence number.
4. RP-189: count the living documents, look up the two files. 5. Method check: each comparison must find a planted wrong value.
6. Closed and not opened: request logs, checkpoints, reply texts.

## Second reading (research lead, 2026-12-23)

- The P021 finding holds: I opened the stored scores. They name G major in all 5 songs of R-3 and of R-4 low (score 1.000), and D major in all songs of C, D, var-A, R and R-4 high. The sentence is corrected in both places.
- The trace row, the review sheet, the note in the supplement report and the two table rows are in. The ten old rows of `paper/rules/` stay as they were on 12 December; the table is a dated count.
- **Not taken:** changing the acceptance text of RP-189 from 19 to 22. An acceptance is not rewritten afterwards; the ledger outcome says what replaced it (rulings section 211).
- On the refusal of 12 December: that reader's brief did not name the working folder, and the refusal was right. The copies read today are the published results folder, which this brief names.
- The closing record on this branch was refreshed from main (32 lines that the lead had added there).
