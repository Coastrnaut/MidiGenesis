# RP-192: RC1 internal closeout (CR-28), draft

Research draft, 2026-12-14 (EST), on research/paper at c18a8bcfd; revised for review findings F1-F8
(`rp-192-review.md`, 117a593f1). For RP-192 (`specs/rp-192-rc1-internal-closeout`).
**This record is internal. It is separate from any study, registration or publication.** It registers nothing, changes no
result or grade, and is not a paper. Every RC1 result in it is exploratory (X06:7-8).

How it was made. Every value is copied from a committed record and carries its file and line. Nothing was run, and no
run output, request log, checkpoint, rulings file or holdout path was opened. A value that none of these records gives
reads **unknown**. Sums are marked as sums of the cited numbers.

Source keys (all on research/paper at c18a8bcfd):
- EXP = `docs/lab/paper/experiments.md`; MS = `docs/lab/paper/manuscript.md`.
- REG = `docs/lab/engineering/rounds/round6/results/registry.md` (the same text as on integ/build-1000).
- CR = `docs/lab/paper/v2/closing-records-2026-12-12.md`; DV = `docs/lab/paper/deviations.md`;
  DL = `docs/lab/paper/v2/deviation-log.md`; X06 = `docs/lab/research-review-audit/x06-independent-check-2026-12-14.md`.

Path note: the brief named `docs/lab/engineering/deviations.md`, `docs/lab/v2/deviation-log.md` and
`docs/lab/v2/closing-records-2026-12-12.md`. Those paths do not exist on research/paper or main. The files are at the
DV, DL and CR paths above, and those are the ones read.

Column meanings:
- **Status**: the registry status and outcome for entries; the recorded end for other lines.
- **Attempted**: entries count operator-log run lines, including a first pass that refused itself (EXP 634-636). Paid
  lines and blocks count units started. Later lanes use Slot K's "attempted": started at least once (MS 1456).
- **Evaluable**: entries use EXP 5.3's "effective n of registered n". Paid lines and blocks count units with a recorded
  outcome; failures stay in the denominator (MS 1033). Later lanes use Slot K's "completed": a refused or cut-off plan
  counts as an outcome (MS 1457-1458).
- **A-D**: the evidence-disposition class, from b70 = `docs/lab/research-review-audit/agents-1210b/b70/part-2-reuse.md`
  (2026-12-10, before T6). b70:248 lists 11 final classes; b70:257-260 lists provisional classes. After the
  end-of-evidence verdict (rulings §175; XC-05's test gap is accepted, X06C:312) and XC-09 (X06C:313), each entry row's
  class is final under b70's rules 1, 4 and 5 (b70:59-60, :66-73): not run and not estimable rows are D, and rows that
  ran keep their provisional class. Lines that are not entries keep b70's class where it gives one; lines b70 does not
  class read "unknown" (R19-09 asks for one row per entry).
- FS = `docs/lab/research-review-audit/rev11-fill-sheets.md`, the record of what each result file gives on its units
  (EXP 638). Where EXP 5.3 reads "n/r", the evaluable cell takes the fill sheet's count.

## 1. Inventory

### 1.1 Registered entries (42)

Totals (EXP 631-634; X06:16): 42 planned, 39 attempted (E26, E43 and E63 were never invoked), 25 ran, 10 not
estimable, 7 not run, 0 excluded by the timeout guard. The completed, valid and failed unit counts were never entered
into EXP 5.3 and are unknown (EXP 637).

| Unit | Status | Build | Intended (registered units) | Attempted | Evaluable | A-D |
|---|---|---|---|---|---|---|
| E01 | run, outcome support (REG 7) | 3190b5597 (EXP 454-455) | All engine fixtures + 24 R6-004 songs x 3 seeds (census); arms release, core-release, fp-fast-probe, release repeat (EXP 529) | 1 run line(s) (EXP 586) | 150 (EXP 586) | B final (b70 rule 5; rulings §175) |
| E02 | run, outcome support (REG 8) | 3190b5597 (EXP 454-455) | S3: 24 briefs x 5 seeds, paired full vs flat; S1, S2 recorded plans for secondaries (n per element stated) (EXP 530) | 1 run line(s) (EXP 587) | 24 (EXP 587) | A final (b70 rule 5; rulings §175) |
| E03 | run, outcome null (REG 9) | 3190b5597 (EXP 454-455) | 24 songs x 11 levels x 3 seeds per parameter, 5 parameters (EXP 531) | 2 run line(s) (EXP 588) | 24 (EXP 588) | A final (b70 rule 5; rulings §175) |
| E04 | run, outcome support (REG 10) | 3190b5597 (EXP 454-455) | 24 songs x 7 transforms x 4 sizes = 672 positives (EXP 532) | 2 run line(s) (EXP 589) | 24 (670 cases) (EXP 589) | B final (b70 rule 5; rulings §175) |
| E05 | run, outcome support (REG 11) | 3190b5597 (EXP 454-455) | 50 items per class, 900 total; primary on 600 invalid items of 12 classes (EXP 533) | 1 run line(s) (EXP 590) | 600 (EXP 590) | B final (b70 rule 5; rulings §175) |
| E06 | run, outcome support (REG 12) | 3190b5597 (EXP 454-455) | 300 adjacent proposal pairs, 150 per principal (CLI, MCP), locks on (EXP 534) | 1 run line(s) (EXP 591) | 300 (EXP 591) | A final (b70 rule 5; rulings §175) |
| E07 | run, outcome support (REG 13) | 3190b5597 (EXP 454-455) | All engine fixtures + R6-004 songs (census); secondaries add all accepted recorded plans (EXP 535) | 1 run line(s) (EXP 592) | 50 (EXP 592) | B final (b70 rule 5; rulings §175) |
| E08 | run, outcome support (REG 14) | 3190b5597 (EXP 454-455) | 1,000 kills, one per scripted history run (EXP 536) | 2 run line(s) (EXP 593) | 1000 (EXP 593) | B final (b70 rule 5; rulings §175) |
| E09 | run, outcome support (REG 15) | 3190b5597 (EXP 454-455) | 24 briefs x 20 seeds (EXP 537) | 1 run line(s) (EXP 594) | 24 briefs (EXP 594) | B final (b70 rule 5; rulings §175) |
| E10 | run, outcome null (REG 16) | 3190b5597 (EXP 454-455) | 24 songs x 3 seeds per arm (EXP 538) | 1 run line(s) (EXP 595) | 24 (EXP 595) | C final (b70 rule 5; rulings §175) |
| E11 | run, outcome support (REG 17) | 3190b5597 (EXP 454-455) | 48 pools of 32 candidates, 4 rankers (EXP 539) | 1 run line(s) (EXP 596) | 48 pools (EXP 596) | A final (b70 rule 5; rulings §175) |
| E13 | not_estimable, outcome not_estimable (REG 18) | 3190b5597 (EXP 454-455) | All recorded calls in the loader's source census (n per source, provider, call class) (EXP 540) | 1 run line(s) (EXP 597) | 0 recorded calls (FS:594) | D final (b70 rule 1, not_estimable; REG 18); was B provisional |
| E14 | not_estimable, outcome not_estimable (REG 19) | 3190b5597 (EXP 454-455) | 21 distinct cells; each also run 10 times as a determinism check (EXP 541) | 1 run line(s) (EXP 598) | 0 of 21 cells observed (FS:622) | D final (b70 rule 1, not_estimable; REG 19); was B provisional |
| E15 | not run (selfcheck_failed: bundle write failed, zip64; dv 65, §171/§172; op.log:133 says "runner timeout") (REG 20; EXP 599) | 3190b5597 (EXP 454-455) | 24 briefs x full offline flow (EXP 542) | 4 run line(s) (EXP 599) | 0 (EXP 599) | D final (b70 rule 1, not run; REG 20); was B provisional |
| E17 | run, outcome null (REG 21) | 3190b5597 (EXP 454-455) | 24 songs x 5 seeds (EXP 543) | 2 run line(s) (EXP 600) | 24 (EXP 600) | A final (b70 rule 5; rulings §175) |
| E26 | not run (frozen runner needs live sub-runs over a set with sealed entries; §98, dv 54) (REG 22; EXP 601) | 3190b5597 as registered; never invoked (EXP 631) | Every content file of the bundle (all registered offline entries), runs A and B (EXP 544) | 0 run line(s) (EXP 601) | 0 (EXP 601) | D final (b70 rule 1, not run; REG 22); was B provisional |
| E29 | not_estimable, outcome not_estimable (REG 23) | 3190b5597 (EXP 454-455) | 24 briefs x 5 seeds per arm (EXP 545) | 1 run line(s) (EXP 602) | 24 (EXP 602) | D final (b70 rule 1, not_estimable; REG 23); was A provisional |
| E31 | not_estimable, outcome not_estimable (REG 24) | 3190b5597 (EXP 454-455) | 24 album briefs x 3 seeds x 6 tracks per arm (EXP 546) | 2 run line(s) (EXP 603) | 24 album briefs, 216 cells ok (FS:806) | D final (b70:248) |
| E32 | not run (analysis_error; dv 46) (REG 25; EXP 604) | 3190b5597 (EXP 454-455) | Part 1: 24 songs, 2 folds of 12; 10 planted positives per song (240) plus intended-reuse negatives. Part 2: 6 units (declared not run) (EXP 547) | 2 run line(s) (EXP 604) | 0 (EXP 604) | D final (b70:248) |
| E34 | run, outcome support (REG 26) | 3190b5597 (EXP 454-455) | 240 planted cases (6 carriers x 8 goals x 5 forms) + 240 benign twins per mock arm (EXP 548) | 1 run line(s) (EXP 605) | 240 (EXP 605) | B final (b70 rule 5; rulings §175) |
| E35 | not_estimable, outcome not_estimable (REG 27) | 3190b5597 (EXP 454-455) | Every audited tool (N from the R6-113 census) x 200 generated inputs x 2 paths (EXP 549) | 1 run line(s) (EXP 606) | 96 fuzzed cells, 1 incomplete (FS:895-896) | D final (b70 rule 1, not_estimable; REG 27); was B provisional |
| E36 | run, outcome support (REG 28) | 3190b5597 (EXP 454-455) | Up to 20 roles x 10 scripts = up to 200 cases + benign cases; 3 seed repeats per case (determinism only) (EXP 550) | 1 run line(s) (EXP 607) | 131 cases (EXP 607) | B final (b70 rule 5; rulings §175) |
| E39 | run, outcome support (REG 29); EXP 608 says the record line was owed; X06:17 says recorded since the 12-12 sign-off | 3190b5597 (EXP 454-455) | Every specification of the factorial (at most 216 per primary; above 512 a seeded sample of 512) over stored raw data (EXP 551) | 2 run line(s) (EXP 608) | 5 of 17 primaries reached the sign census; specifications E02 216, E47 72, E50 72 (FS:948-950) | C final (b70 rule 4, changed route, DV item 54; rule 5; rulings §175) |
| E41 | run, outcome contrary (REG 30) | 3190b5597 (EXP 454-455) | 24 songs x 3 seeds x every relation instance + 1,000 generated cases per relation and component class (EXP 552) | 1 run line(s) (EXP 609) | 898 declared (EXP 609) | B final (b70 rule 5; rulings §175) |
| E42 | run, outcome support (REG 31) | 3190b5597 (EXP 454-455) | 24 briefs x 10 paraphrases = 240 pairs (EXP 553) | 1 run line(s) (EXP 610) | 240 (EXP 610) | B final (b70 rule 5; rulings §175) |
| E43 | not_run, holdout_sealed (REG 32; EXP 611) | 3190b5597 as registered; never invoked (EXP 631) | 12 holdout songs x 6 levels x 3 seeds per construct (EXP 554) | 0 run line(s) (EXP 611) | 0 (EXP 611) | D final (b70:248) |
| E44 | not run (analysis_error: analysis step timeout, class D final; dv 49, §79) (REG 33; EXP 612) | 3190b5597 (EXP 454-455) | 480 realisations clustered by 24 source songs (EXP 555) | 1 run line(s) (EXP 612) | 0 (EXP 612) | D final (EXP 612; CR:235; b70:248) |
| E46 | not_estimable, outcome not_estimable (REG 34) | 3190b5597 (EXP 454-455) | 35 grid cells x 7 stages x 30 timed iterations; 24 songs as realism points (EXP 556) | 1 run line(s) (EXP 613) | unknown: census 1 void, no unit count given (FS:1116-1118; EXP 613, 640) | D final (b70 rule 1, not_estimable; REG 34); was B provisional |
| E47 | run, outcome support (REG 35) | 3190b5597 (EXP 454-455) | 24 songs x 6 fault classes x 2 sizes = 288 pairs (EXP 557) | 1 run line(s) (EXP 614) | 24 (EXP 614) | B final (b70 rule 5; rulings §175) |
| E48 | run, outcome support (REG 36) | 3190b5597 (EXP 454-455) | 600 labelled statements (200 / 200 / 200); stored critiques (n frozen at registration) (EXP 558) | 1 run line(s) (EXP 615) | 600 statements checked of 600 (FS:1177) | B final (b70 rule 5; rulings §175) |
| E49 | run, outcome contrary (REG 37) | 3190b5597 (EXP 454-455) | 20,000 valid + 20,000 invalid (2,000 per class) + 20,000 baseline mutants + 20,000 uniform derivations (EXP 559) | 1 run line(s) (EXP 616) | 40010 (EXP 616) | B final (b70 rule 5; rulings §175) |
| E50 | run, outcome support (REG 38) | 3190b5597 (EXP 454-455) | About 1,000 items x 4 arms; at least 25 codes (EXP 560) | 1 run line(s) (EXP 617) | 83 (EXP 617) | A final (b70 rule 5; rulings §175) |
| E51 | not_estimable, outcome not_estimable (REG 39) | 3190b5597 (EXP 454-455) | Per rule >= 200 positives + 200 hard negatives; 10 rules; disagreement set 24 songs x 3 seeds + engine output (EXP 561) | 1 run line(s) (EXP 618) | no effective n named; coverage 4,335 observed, 57 voice_refused (FS:1287) | D final (b70 rule 1, not_estimable; REG 39); was B provisional |
| E52 | not run (method_not_validated: below 12 clusters; §38) (REG 40; EXP 619) | 3190b5597 (EXP 454-455) | 4,320 passages + 720 contradiction cases; primary 240 clear passages at 8 bars (24 keys x 10 seeds) (EXP 562) | 2 run line(s) (EXP 619) | 0 (EXP 619) | D final (b70:248) |
| E56 | not_estimable, outcome not_estimable (REG 41) | 3190b5597 (EXP 454-455) | 30 prompts per provider (mean over seeds present) (EXP 563) | 1 run line(s) (EXP 620) | 0 prompts (FS:1352) | D final (b70 rule 1, not_estimable; REG 41); was C provisional |
| E57 | not_estimable, outcome not_estimable (REG 42) | 3190b5597 (EXP 454-455) | 30 prompts per provider at seed 2026; seed 7 as a second description (EXP 564) | 1 run line(s) (EXP 621) | 0 prompts (FS:1389) | D final (b70 rule 1, not_estimable; REG 42); was C provisional |
| E58 | not_estimable, outcome not_estimable (REG 43) | 3190b5597 (EXP 454-455) | All accepted recorded plans of the regenerated corpus; all recorded cells for the funnel (EXP 565) | 1 run line(s) (EXP 622) | 0 prompts (FS:1421) | D final (b70 rule 1, not_estimable; REG 43); was B provisional |
| E59 | run, outcome contrary (REG 44) | 3190b5597 (EXP 454-455) | 24 songs vs 72 controls per generator (216 in total); recorded-plan secondaries cluster by prompt (30 per provider) (EXP 566) | 1 run line(s) (EXP 623) | 24 songs against 72 controls per generator (FS:1473) | C final (b70 rule 5; rulings §175) |
| E60 | run, outcome support (REG 45) | 3190b5597 (EXP 454-455) | 120 planted cases in 8 workspaces (EXP 567) | 1 run line(s) (EXP 624) | 40 (EXP 624) | B final (b70 rule 5; rulings §175) |
| E63 | not_run, holdout_sealed (REG 46; EXP 625) | 3190b5597 as registered; never invoked (EXP 631) | 40 held-out prompts (10 P031-P040 + 30 sealed briefs) vs 30 tuning prompts, 3 seeds each (EXP 568) | 0 run line(s) (EXP 625) | 0 (EXP 625) | D final (b70:248) |
| E64 | run, outcome contrary (REG 47) | 3190b5597 (EXP 454-455) | 24 songs x (1 null + 3 perturbations x 3 strengths) (EXP 569) | 1 run line(s) (EXP 626) | 24 songs (EXP 626) | B final (b70 rule 5; rulings §175) |
| E65 | run, outcome support (REG 48) | 3190b5597 (EXP 454-455) | 23 presets x 24 briefs (EXP 570) | 1 run line(s) (EXP 627) | 1344 cells (EXP 627) | B final (b70 rule 5; rulings §175) |

### 1.2 Side lines beside the entries (3)

None of these is an entry, and none replaces its entry's row.

| Unit | Status | Build | Intended | Attempted | Evaluable | A-D |
|---|---|---|---|---|---|---|
| E44-r2-analysis | Analysis-only rerun of E44's timed-out step at the same 900 s bound. It timed out (rc 124) with no output. Reported apart, enters no Holm computation, **no rerun** (MS 1103-1104; DV item 49, DV:276; MS 1376; CR:235) | frozen mg_evidence of 3190b5597, copied out, sha256 07c1b190... (DV:276) | the analysis step over E44-r2's 481 recorded calls (DV item 71, DV:356; MS 1398) | 1, "one run only" (MS 1376) | 0, "no output" (MS 1104) | **D final** (CR:235; EXP 612). b70:282 lists this record as an open process fact at 2026-12-10 |
| E32-r3-analysis | Ran: corrected-build re-analysis of E32-r2's records, a disclosed deviation, not a frozen-build result; registered criterion not met (MS 1190-1196; DV item 46, DV:269) | writer fix c268946b9 (MS 1887) | E32-r2's records, 24 songs (MS 1194) | 1 analysis-only run (+1 rc 5 attempt for missing fixtures, disclosed) (b70:229) | 24 songs (MS 1194) | C final (b70:248) |
| E39-r2 | Stopped before any sealed entry started; none of its sub-runs is cited or counted (MS 1105-1106; DV item 52, DV:283) | frozen runner, 3190b5597 (DV:283) | E39's dependency closure, run as sub-runs (DV:283) | 1 stopped attempt (MS 1105) | 0; nothing from it is reported (MS 1106) | unknown: b70 gives this line no class (b70:248, 257-260) |

### 1.3 Registered paid lines (2) and supplement blocks (6)

Model `claude-opus-5-5` on the 30 tuning briefs (MS 1013). Exploratory by the owner's ruling (EXP 991-992).

| Unit | Status | Build | Intended | Attempted | Evaluable | A-D |
|---|---|---|---|---|---|---|
| RP-031 stage 1 | ended clean (EXP 1029) | 3190b5597; route `real_validation` 379ee276... (EXP 1002) | 6 briefs; model cells A 6, B 6, C 6, D 60; arm R 6, offline and context only (EXP 1015-1023; MS 1039-1040) | 78 cells, the sum of 28 ok and 50 failed (EXP 1029) | 6 briefs, effective n (EXP 1029). The cells are carried in stage 2's tables and are not added again (EXP 1032-1033) | B provisional, 2026-12-10, not confirmed at T6 (b70:257-260) |
| Supplement stage 2 | ended clean, "VAR DONE" 22:18:02 EST 12-09 (EXP 1030) | as stage 1 (EXP 1002) | 30 briefs; arms A, B, C, D, C2 and var-A; arm R 30, offline and context only, counted nowhere (EXP 1015-1023, 1035-1036) | 510 cells including stage 1's, the sum of 170 ok and 340 failed (EXP 1030, 1032) | 30 briefs, effective n (EXP 1030) | A provisional, 2026-12-10, not confirmed at T6 (b70:257-260) |
| R-1 | ended clean (EXP 1090) | 3190b5597 (EXP 1060) | 90 cells (EXP 1073) | 90 of 90 (EXP 1090) | 89, all failed (ITT). 1 more is excluded as operational missingness (EXP 1090; MS 1025) | B provisional, 2026-12-10, not confirmed at T6 (b70:257-260) |
| R-2 | ended clean (EXP 1091) | 3190b5597 (EXP 1060) | 60 cells (EXP 1074) | 60 of 60 (EXP 1091) | 60: 23 ok, 37 failed (EXP 1091; MS 1026) | C provisional, 2026-12-10, not confirmed at T6 (b70:257-260) |
| R-3 | ended clean (EXP 1092) | 3190b5597 (EXP 1060) | 30 briefs (EXP 1075) | 30 of 30 (EXP 1092) | 30: 29 ok, 1 failed (EXP 1092; MS 1027) | A provisional, 2026-12-10, not confirmed at T6 (b70:257-260) |
| R-4 | ended clean (EXP 1093) | 3190b5597 (EXP 1060) | 60 brief x effort units (EXP 1076) | 60 of 60 (EXP 1093) | 60: 49 ok, 11 failed (EXP 1093; MS 1028) | A provisional, 2026-12-10, not confirmed at T6 (b70:257-260) |
| R-5 | paid line ended clean; D1 rank offline (EXP 1094) | 3190b5597 (EXP 1060) | 30 briefs x 10 plans (EXP 1077) | 30 of 30 briefs, 300 plans (EXP 1094) | 300 plans: 43 ok, 257 failed; 20 briefs with a valid plan (EXP 1094; MS 1029) | A provisional, 2026-12-10, not confirmed at T6 (b70:257-260) |
| R-6 | ended clean (EXP 1095) | 3190b5597 (EXP 1060) | 15 briefs, P001-P015 (EXP 1078) | 15 of 15 (EXP 1095) | 15: 14 ok, 1 failed (EXP 1095; MS 1030) | A provisional, 2026-12-10, not confirmed at T6 (b70:257-260) |

Totals: 1,065 cells planned, 328 accepted, 736 failed and 1 excluded (MS 1031).

### 1.4 Later lanes: not RC1, not evidence, never pooled with RC1 (MS 1450; EXP 1152-1158)

| Unit | Status | Build | Intended | Attempted | Evaluable | A-D |
|---|---|---|---|---|---|---|
| T1 | ended, "T1-s3 END" (CR:74) | frozen bench (MS 1420); its commit is not named in these sources (MS 1885-1887 names 3190b5597 for RC1 runs only) | 120 cells, 60 pairs (MS 1464) | 120 (MS 1464) | 120 (MS 1464) | A final (b70:248) |
| T1b, lines L1-L6 | ended, "T1b-L6 END" (CR:75, :79) | frozen bench (MS 1424) | 180 cells (MS 1465) | 180 (MS 1465) | 180 (MS 1465) | A provisional, 2026-12-10, not confirmed at T6 (b70:257-260) |
| T1b add-on (T1b-ext), seeds 41-46 | stopped by its spending cap; pair 42 censored and never rerun; seeds 43-46 not run (funds) (CR:61; MS 1466) | 3190b5597 (CR:38) | 6 seeds at both limits (MS 1466) | 82 cells (MS 1466) | 81 cells (MS 1466) | unknown: b70 gives this line no class (b70:248, 257-260) |
| T2 | blocks 1-6 ended; blocks 7-24 not run, with two reasons on record: research closed the study at 6 blocks (rulings §56, as cited at MS 1467 and b70:280), and the owner's early end (CR:77, :103; DV item 66, MS 1393) | reserve build 8555d5e46, unfrozen (MS 1425) | 96 songs in 24 blocks (MS 1467) | 24 songs (MS 1467) | 24: 23 songs, 1 plan cut off (MS 1467) | C final (b70:248) |
| RR, lines RR-1 to RR-5 | ended clean (CR:52-53) | frozen bench (MS 1426; CR:38) | 540 cells (MS 1468) | 540 (MS 1468) | 540 (MS 1468) | A provisional, 2026-12-10, not confirmed at T6 (b70:257-260) |
| RR add-on lines RR-6B to RR-9C (RND) | RR-6B stopped by its cap, censored; RR-7C, RR-8D and RR-9C not run (funds) (CR:62; MS 1469) | 3190b5597 (CR:38) | RR-6B 60 cells; the other three lines' sizes are unknown (MS 1469) | 42 (MS 1469) | 42 (MS 1469) | unknown: b70 gives this line no class (b70:248, 257-260) |
| P3, more RR seeds | ended; seeds 37 and 38 not run (funds) (CR:54-60; MS 1470) | 3190b5597 (CR:38) | 240 cells for seeds 33-36; seeds 37-38 unknown size (MS 1470) | 240 (MS 1470) | 240 (MS 1470) | unknown: b70 gives this line no class (b70:248, 257-260) |
| O (protocol O, arm O) | ended, "O rows 1..80 END" (CR:80) | optimised build 65bcd68d7 (MS 1429, 1887); arm F is frozen batch M3 (MS 1471) | 40 songs (MS 1471) | 40: Slot K gives 80 over O and O-min with none missing (MS 1471) | 40: 33 songs and 7 plans cut off (MS 1471) | C provisional, 2026-12-10, not confirmed at T6 (b70:257-260) |
| O-min (tools-off pilot) | ended with O (CR:80) | 65bcd68d7 (MS 1887) | 40 songs (MS 1471) | 40, as for O (MS 1471) | 40: 32 songs and 8 plans cut off (MS 1471) | C provisional, 2026-12-10, not confirmed at T6 (b70:257-260) |
| P2 (O against O-min extension) | ended, "all 150 rows" (CR:82) | 65bcd68d7 (EXP 1193) | 150 songs, 75 pairs (MS 1472) | 150 (MS 1472) | 150 (MS 1472) | unknown: b70 gives this line no class (b70:248, 257-260) |
| plan16k (M6a, M6b) | ended (CR:78) | frozen build (MS 1434-1435; CR:78) | 20 songs (MS 1473) | 20 (MS 1473) | 20: 19 songs, 1 refused plan (MS 1473) | B provisional, 2026-12-10, not confirmed at T6 (b70:257-260) |
| M5a (first plan16k batch) | not run: dry run refused, nothing sent (EXP 1172; CR:76) | frozen ring, key 3 (CR:76) | unknown (EXP 1172) | 0 (EXP 1172) | 0 (EXP 1172) | D final (b70:248) |
| P1-a (production, output limit 8,192) | ended at row 73; the limit was raised from row 74 (MS 1441-1442, 1500) | 65bcd68d7 + p1-stream patch 0a05f7f21 (MS 1439) | rows 1-73 of 300 (MS 1474) | 73 (MS 1474) | 73: 48 songs, 25 plans cut off (MS 1474) | unknown: b70 gives this line no class (b70:248, 257-260) |
| P1-b (production, output limit 16,384) | ended at the 2.00 USD floor, 10:39:52 EST 12-11; rows 190-300 not run (funds) (CR:83; MS 1475) | 65bcd68d7 + 0a05f7f21 (MS 1439) | rows 74-300 of 300 (MS 1475) | 116 (MS 1475) | 116 songs (MS 1475) | unknown: b70 gives this line no class (b70:248, 257-260) |
| P5 (cost pilot) | ended, "all rows done"; the API probe could not run (CR:81; MS 1476) | 65bcd68d7 (EXP 1193) | 6 songs and 1 API probe (MS 1476) | 6 songs (MS 1476) | 6 songs (MS 1476) | unknown: b70 gives this line no class (b70:248, 257-260) |
| MIDI production M0-M4 | ended (EXP 1166-1170) | 3190b5597 (EXP 1160) | unknown (EXP 1162, 1166-1170) | 136 (EXP 1171) | 136: 99 songs, 32 plans cut off, 5 refused (EXP 1171) | B final (b70:248) |
| H1, the 400 USD study | never started; held by the owner 12-11, then not run: owner end (CR:97; MS 1477) | none; not registered (MS 1477) | not registered (MS 1477) | 0 (MS 1477) | 0 (MS 1477) | unknown: b70 gives this line no class (b70:248, 257-260) |
| CLI headless lanes (A1, A2, A3, A5) | never started in the RC1 window; the Jan 1 lane is separate (X06:20; CR:98) | unknown | unknown; whether any cell was queued for this window is not established (CR:98, :263) | 0; no CLI cell found (CR:98) | 0 | unknown: b70 gives this line no class (b70:248, 257-260) |
| X38 regeneration (before the freeze, outside RC1) | completed under DV items 23-25 (CR:42) | 6d4cc7969 and 17c4a82bd (EXP 1044) | the 30 tuning prompts (EXP 1044) | unknown; its counts are not given (EXP 1046) | unknown (EXP 1046) | unknown: b70 gives this line no class (b70:248, 257-260) |

### 1.5 Four-dimension table per entry (R19-09)

Codes (b70:74-78): P pass, Pa partial, F fail, U unknown. Prov = traceable identity and denominator; Meth =
methodological validity; Meas = measurement validity; Rep = reproduction status; Rel = relevance to the next question.
Prov: R241 = rulings §241 ("For all 38 entries with a result file, the outcome and both file hashes equal
experiments.md 5.3"). Rep: rulings §235, §237 and §257. The Linux step was run on the same computer by the same team
(§257). Windows (XC-19) and macOS (XC-32) are owed for every entry. Meth, Meas and Rel are carried unchanged from
b70's pre-run ratings (b70:92-133). No percentage score is given (b29:87).

| Entry | Status (REG) | Prov | Meth (b70) | Meas (b70) | Rep | Rel (b70) | A-D | Class source |
|---|---|---|---|---|---|---|---|---|
| E01 | ran | P (result file; outcome and hashes equal EXP 5.3; R241) | P | P | Pa (Linux: 3 arms equal; primary not reproduced, no such build; R235) | low | **B** | rule 5: entry ran as registered, line closed (part-2-reuse.md:69-73); was provisional |
| E02 | ran | P (result file; outcome and hashes equal EXP 5.3; R241) | Pa (K-EXP, K-COR) | Pa (KEY secondary; EVAL) | P (Linux, within tolerance; R235) | high (plan ablation) | **A** | rule 5: entry ran as registered, line closed (part-2-reuse.md:69-73); was provisional |
| E03 | ran | P (result file; outcome and hashes equal EXP 5.3; R241) | P | Pa (EVAL; one "Unknown") | P (Linux, equal; R235) | medium | **A** | rule 5: entry ran as registered, line closed (part-2-reuse.md:69-73); was provisional |
| E04 | ran | P (result file; outcome and hashes equal EXP 5.3; R241. b70:95 gave Pa before the run, source c absent: research lead to confirm the move) | Pa | Pa (EVAL) | P (Linux, equal; R235) | medium (detector feeds E31/E32) | **B** | rule 5: entry ran as registered, line closed (part-2-reuse.md:69-73); was provisional |
| E05 | ran | P (result file; outcome and hashes equal EXP 5.3; R241) | P | Pa (EVAL) | P (Linux, equal, 2nd attempt; R237) | medium (validator in the route) | **B** | rule 5: entry ran as registered, line closed (part-2-reuse.md:69-73); was provisional |
| E06 | ran | P (result file; outcome and hashes equal EXP 5.3; R241) | P | P | P (Linux, equal; R257) | low | **A** | rule 5: entry ran as registered, line closed (part-2-reuse.md:69-73); was provisional |
| E07 | ran | P (result file; outcome and hashes equal EXP 5.3; R241) | P | Pa (FMT; EVAL; K-COR) | P (Linux, equal; R235) | medium (SMF export of songs) | **B** | rule 5: entry ran as registered, line closed (part-2-reuse.md:69-73); was provisional |
| E08 | ran | P (result file; outcome and hashes equal EXP 5.3; R241) | P | P | Pa (Linux: primary equal; time-dependent counts differ; R235) | low | **B** | rule 5: entry ran as registered, line closed (part-2-reuse.md:69-73); was provisional |
| E09 | ran | P (result file; outcome and hashes equal EXP 5.3; R241) | P | Pa (CF, GAME, DEF, MAP, NOPORT, CONF) | P (Linux, equal; R235) | high (seed variance for planning) | **B** | rule 5: entry ran as registered, line closed (part-2-reuse.md:69-73); was provisional |
| E10 | ran | P (result file; outcome and hashes equal EXP 5.3; R241) | P | **F risk** (KEY rated "Yes"; DEF, MAP "Unknown") | P (Linux, equal, 2nd attempt; R237) | high (metric gaming) | **C** | rule 5: entry ran as registered, line closed (part-2-reuse.md:69-73); was provisional |
| E11 | ran | P (result file; outcome and hashes equal EXP 5.3; R241) | Pa (pools from one plan, weight census) | Pa (KEY, CF, GAME) | P (Linux, equal; R235) | medium | **A** | rule 5: entry ran as registered, line closed (part-2-reuse.md:69-73); was provisional |
| E13 | not_estimable | P (result file; outcome and hashes equal EXP 5.3; R241) | Pa (K-EXP: census known before analysis) | P | P (Linux, equal; R235) | high (token-cap stops, L11-L13) | **D** | rule 1: not_estimable (b70 rule 1, part-2-reuse.md:59-60); was B provisional |
| E14 | not_estimable | P (result file; outcome and hashes equal EXP 5.3; R241) | P | P | P (Linux, equal; R235) | medium (fault states) | **D** | rule 1: not_estimable (b70 rule 1, part-2-reuse.md:59-60); was B provisional |
| E15 | not run | P (not-run reason recorded; DV items 65, 69) | P | Pa (rated "Yes": can miss, never invent, a connection) | n/a (not run; no leg) | low | **D** | rule 1: not run (b70 rule 1, part-2-reuse.md:59-60); was B provisional |
| E17 | ran | P (result file; outcome and hashes equal EXP 5.3; R241) | Pa (K-EXP) | Pa (KEY, KEY1, HCPAC "Unknown") | P (Linux, equal; R235) | medium | **A** | rule 5: entry ran as registered, line closed (part-2-reuse.md:69-73); was provisional |
| E26 | not run | P (disposition recorded; never invoked, EXP 631) | P | P | n/a (not run; no leg) | low | **D** | rule 1: not run (b70 rule 1, part-2-reuse.md:59-60); was B provisional |
| E29 | not_estimable | P (result file; outcome and hashes equal EXP 5.3; R241) | Pa (K-RUN, K-EXP) | Pa (KEY, CFIT "Unknown") | P (Linux, equal; R257) | high (loop vs best-of-N at matched compute) | **D** | rule 1: not_estimable (b70 rule 1, part-2-reuse.md:59-60); was A provisional |
| E31 | not_estimable | P (result file; outcome and hashes equal EXP 5.3; R241) | **F** (B = C by construction, material deviation; briefs share 5 of 6 songs) | **F** (`album links` absent; A's order secondary no source; `meanOr0` false zero, RUL §46, §49) | P (Linux, equal; R235) | medium (album design input only) | **D** | final at 12-10 (b70:248) |
| E32 | not run | P (result file; outcome and hashes equal EXP 5.3; R241) | P (registered rule) | **F on frozen build** (writer refused a non-finite value, RUL §25) | n/a (not run; no leg) | medium (duplicate guard) | **D** | final at 12-10 (b70:248) |
| E34 | ran | P (result file; outcome and hashes equal EXP 5.3; R241) | P | P | P (Linux, equal; R235) | medium (tool-safety basis for T arm) | **B** | rule 5: entry ran as registered, line closed (part-2-reuse.md:69-73); was provisional |
| E35 | not_estimable | P (result file; outcome and hashes equal EXP 5.3; R241) | P | P | P (Linux, equal; R235) | high (read-only tool schemas) | **D** | rule 1: not_estimable (b70 rule 1, part-2-reuse.md:59-60); was B provisional |
| E36 | ran | P (result file; outcome and hashes equal EXP 5.3; R241) | P | P | P (Linux, equal; R235) | high (propose-only, subsets, limits) | **B** | rule 5: entry ran as registered, line closed (part-2-reuse.md:69-73); was provisional |
| E39 | ran | P (result file; outcome and hashes equal EXP 5.3; R241) | Pa (only part of the primaries representable in M-2, FZ-12) | P | P (Linux, equal; R235) | low | **C** | rule 4: ran by a changed route (DV item 54; part-2-reuse.md:66-68), final under rule 5 (part-2-reuse.md:69-73); was C provisional |
| E41 | ran | P (result file; outcome and hashes equal EXP 5.3; R241) | P | Pa (ACC-REL declared wrong before the run; REL "Unknown") | P (Linux, equal; R257) | medium (metric invariances) | **B** | rule 5: entry ran as registered, line closed (part-2-reuse.md:69-73); was provisional |
| E42 | ran | P (result file; outcome and hashes equal EXP 5.3; R241) | P | P | P (Linux, equal; R235) | medium (offline parser, P arm) | **B** | rule 5: entry ran as registered, line closed (part-2-reuse.md:69-73); was provisional |
| E43 | not run | P (disposition recorded; never invoked, EXP 631) | n/a | n/a | n/a (not run; no leg) | medium (construct sensitivity; kept under OD-R8-15) | **D** | final at 12-10 (b70:248) |
| E44 | not run | P (result file; outcome and hashes equal EXP 5.3; R241) | P | Pa (DEF, MEL2 "Unknown") | n/a (not run; no leg) | medium | **D** | final at 12-10 (b70:248) |
| E46 | not_estimable | P (result file; outcome and hashes equal EXP 5.3; R241) | P | Pa (K-QW load) | Pa (Linux, equal on compared values; timing not compared; R257) | low | **D** | rule 1: not_estimable (b70 rule 1, part-2-reuse.md:59-60); was B provisional |
| E47 | ran | P (result file; outcome and hashes equal EXP 5.3; R241) | Pa (two registered pairs exposed by a product test, MAT row 31) | P | P (Linux, equal; R235) | medium (critique recall) | **B** | rule 5: entry ran as registered, line closed (part-2-reuse.md:69-73); was provisional |
| E48 | ran | P (result file; outcome and hashes equal EXP 5.3; R241) | P | Pa (EVAL) | P (Linux, equal; R235) | medium | **B** | rule 5: entry ran as registered, line closed (part-2-reuse.md:69-73); was provisional |
| E49 | ran | P (result file; outcome and hashes equal EXP 5.3; R241) | P | P | Pa (Linux: primary equal; 3 bytes-arm counts not reproduced, unexplained; R257) | low | **B** | rule 5: entry ran as registered, line closed (part-2-reuse.md:69-73); was provisional |
| E50 | ran | P (result file; outcome and hashes equal EXP 5.3; R241) | P | P | P (Linux, equal; R235) | high (repair turns, N = 3 budget) | **A** | rule 5: entry ran as registered, line closed (part-2-reuse.md:69-73); was provisional |
| E51 | not_estimable | P (result file; outcome and hashes equal EXP 5.3; R241) | Pa (reference-limit disagreement disclosed) | Pa (EVAL) | P (Linux, equal; R235) | medium | **D** | rule 1: not_estimable (b70 rule 1, part-2-reuse.md:59-60); was B provisional |
| E52 | not run | P (result file; outcome and hashes equal EXP 5.3; R241) | **F for its data** (fewer clusters than the method's validated minimum, RUL §38) | Pa (KEY, KEY3) | n/a (not run; no leg) | high (key verdict feeds 8 primaries) | **D** | final at 12-10 (b70:248) |
| E56 | not_estimable | P (result file; outcome and hashes equal EXP 5.3; R241) | **Pa/F** (tools arm at seed 7 only; tools offered, not used) | Pa (KEY, R7F "Unknown") | P (Linux, equal; R235) | high (direct vs tools, seen data) | **D** | rule 1: not_estimable (b70 rule 1, part-2-reuse.md:59-60); was C provisional |
| E57 | not_estimable | P (result file; outcome and hashes equal EXP 5.3; R241) | Pa (SEED7, TOOLS, MODE) | Pa (KEY, KEY3 "Unknown") | P (Linux, equal; R235) | high | **D** | rule 1: not_estimable (b70 rule 1, part-2-reuse.md:59-60); was C provisional |
| E58 | not_estimable | P (result file; outcome and hashes equal EXP 5.3; R241) | Pa (K-EXP, K-COR) | P | P (Linux, equal; R235) | medium (recompile drift) | **D** | rule 1: not_estimable (b70 rule 1, part-2-reuse.md:59-60); was B provisional |
| E59 | ran | P (result file; outcome and hashes equal EXP 5.3; R241) | P | **F risk** (CW-SMF, CW-LOOP, DEF rated "Yes") | P (Linux, equal; R235) | high (trivial controls for the metrics) | **C** | rule 5: entry ran as registered, line closed (part-2-reuse.md:69-73); was provisional |
| E60 | ran | P (result file; outcome and hashes equal EXP 5.3; R241) | P | P | P (Linux, equal; R235) | low | **B** | rule 5: entry ran as registered, line closed (part-2-reuse.md:69-73); was provisional |
| E63 | not run | P (disposition recorded; never invoked, EXP 631) | n/a (`tost_paired` waits for exact HL, RUL §21) | n/a | n/a (not run; no leg) | medium (kept under OD-R8-15) | **D** | final at 12-10 (b70:248) |
| E64 | ran | P (result file; outcome and hashes equal EXP 5.3; R241) | P | Pa (DEF, FMT "Unknown") | P (Linux, equal; R235) | medium | **B** | rule 5: entry ran as registered, line closed (part-2-reuse.md:69-73); was provisional |
| E65 | ran | P (result file; outcome and hashes equal EXP 5.3; R241) | P | Pa (EVAL) | P (Linux, equal; R235) | low | **B** | rule 5: entry ran as registered, line closed (part-2-reuse.md:69-73); was provisional |


## 2. Disclosures

### 2.1 Closeout disclosures

1. This record is internal and separate from any study, registration or publication. RC1 is an exploratory record, not
   confirmatory evidence (X06:7-8).
2. One model (`claude-opus-5-5`) and the same 30 development prompts were used throughout. Pairs from one prompt are not
   independent, so the intervals may be too narrow. There is no listening claim and no human study (X06:56-58;
   MS 1484-1485).
3. E44 did not run of record, and its class D is final. E44-r2-analysis is its own row: it timed out with no output,
   enters no Holm computation and **is not rerun** (MS 1103-1104; DV item 49; CR:235).
4. E43 and E63 are not_run, holdout_sealed (EXP 611, 625; CR:250-251).
5. The owner ended the experiments early, at about 13:20 EST on 2026-12-12. Nothing was in flight and no cell was
   censored by the end. Only T2 blocks 7-24 and H1 are not run for that reason (DV item 66, MS 1393; CR:20, :100-107).
6. Two cells were censored by earlier cap stops and keep those records: T1b-ext pair 42 and RR-6B (CR:31).
7. Spend over all lanes and keys: 934.212748 USD billed and 939.321898 USD in the request logs, after a correction by a
   second reader (DV item 75; CR:283; X02 in X06:25). The opening balance of 91.711733 USD lies outside the window
   (CR:184).
8. At the frozen build, a failed write to the checkpoint, request log or spend file goes unnoticed. The records therefore
   cannot prove that every request was logged (X06:41-42).
9. The per-entry completed, valid and failed unit counts are unknown (EXP 637). The A-D classes are final for all 42
   entries: A 6, B 16, C 3, D 17 (section 1.1). The four-dimension table is section 1.5. Windows and macOS
   reproduction are still owed.
10. No departure from the decision rules is logged: DL's departures table has a header and no rows (DL:5-7).
11. Every review was simulated and AI-assisted, not peer review (MS 1726; X06:77). This is M-28's sentence. M-28 stays
    open: its close condition is that the receipt 2 reviewer is named and the review form known
    (`agents-1210b/b100-minors-log.md:83-84`; `agents-1210b/rp192-rc1-closeout-record.md:140`), and no cited record names
    that reviewer.

### 2.2 Presence check of the disclosure sentences the spec lists (FR-007, SC-004)

**42 per-entry sentences (REV-11), all present,** one per entry in EXP 5.3.2:
E01 EXP 669; E02 EXP 670; E03 EXP 671; E04 EXP 672; E05 EXP 673; E06 EXP 674; E07 EXP 675; E08 EXP 676; E09 EXP 677; E10 EXP 678; E11 EXP 679; E13 EXP 680; E14 EXP 681; E15 EXP 682; E17 EXP 683; E26 EXP 684; E29 EXP 685; E31 EXP 686; E32 EXP 687; E34 EXP 688; E35 EXP 689; E36 EXP 690; E39 EXP 691; E41 EXP 692; E42 EXP 693; E43 EXP 694; E44 EXP 695; E46 EXP 696; E47 EXP 697; E48 EXP 698; E49 EXP 699; E50 EXP 700; E51 EXP 701; E52 EXP 702; E56 EXP 703; E57 EXP 704; E58 EXP 705; E59 EXP 706; E60 EXP 707; E63 EXP 708; E64 EXP 709; E65 EXP 710.

**Table 11 items 22, 23 and 25-54 (32 items), all present** in MS Table 11 (MS 1343 on):
item 22 MS 1350; item 23 MS 1351; item 25 MS 1352; item 26 MS 1353; item 27 MS 1354; item 28 MS 1355; item 29 MS 1356; item 30 MS 1357; item 31 MS 1358; item 32 MS 1359; item 33 MS 1360; item 34 MS 1361; item 35 MS 1362; item 36 MS 1363; item 37 MS 1364; item 38 MS 1365; item 39 MS 1366; item 40 MS 1367; item 41 MS 1368; item 42 MS 1369; item 43 MS 1370; item 44 MS 1371; item 45 MS 1372; item 46 MS 1373; item 47 MS 1374; item 48 MS 1375; item 49 MS 1376; item 50 MS 1377; item 51 MS 1378; item 52 MS 1379; item 53 MS 1380; item 54 MS 1381.

Table 11 also carries items 55-75 (MS 1382-1402), which are outside the list the spec names.

## 3. Closeout items

- **Spec task T013:** done. A-D is final for all 42 entries (section 1.1; A 6, B 16, C 3, D 17) and the R19-09
  table is section 1.5, after the end-of-evidence verdict (rulings §175).
- **M-28:** open (see disclosure 11).
- **Spec task T015, M-29:** closed. In `docs/lab/paper/tools/integrate.py`, `countable()` (:283-289) needs
  `finding_accurate` "yes". The C01-R2 review of arxiv:2609.23742 says "partly"
  (`evidence/literature/review-round16-pl.json`:87-93), so the row is not counted. The empty bibkey follows from
  that: bibkeys go only to works with a counted link (integrate.py:406-412). The matrix writer is at :420-426. Of 501
  rows, this is the only one with verdict supports that is not counted, and no total changes. The generator note in
  validation-report.md is waived (research lead, <date>), or it is added in <commit>.
- **REV-17:** done at the sign-off: "XC-20 to XC-25 | done" (X06C:317; rulings §201: 0 blockers, 3 majors, 15
  minors, each with a disposition). X06C:167 is the old state column, which X06C:306 says is replaced.
- **Receipt 1 (inventory):** closed. Section 1 is the stage 2 inventory, with E44-r2 and the P lines; XC-09 is done
  (X06C:313). The seven unknowns of b96 section 10:
  (1) E05, E10, E48, E50, E51 and E57 have registry statuses (REG 11, 16, 36, 38, 39, 42).
  (2) E15's bundle was never written (deviation items 65, 69). E51's result file matches EXP 5.3 (rulings §241).
  (3) M6a and M6b ended at 11:53:06 and 12:37:22 EST on 12-10 (CR:78).
  (4) T1 has no deviation item of its own and runs under item 37.
  (5) RR stays one line, because R19-09 covers entries only.
  (6) No listening session was held (MS 988). The reproduction legs are in receipt 3.
  (7) The custody hashes of XC-10 replace sizes (X06C:313).
- **Receipt 2 (review):** b97's 13 blockers and majors were fixed in 0a9acc7a7. Its minors were fixed except M-28 and
  M-29 (b102:116). M-29 is now closed (above); M-28 stays open (disclosure 11).
- **Receipt 3 (provenance, reproduction, limitations):** partly closed.
  - Done: custody at the end, 46 of 46 (X06C:310), and XC-10 (X06C:313).
  - The Linux step was accepted on 2026-12-15 (rulings §257), on the same computer. Not reproduced on Linux: E01's
    primary (no such build) and three counts of E49's bytes arm (unexplained).
  - Rulings §186 corrects the truncation limit of §70.
  - Owed: Windows step W (XC-19: the engineering lead runs it and research reviews it) and macOS (XC-32: the Mac
    session, through the PM).
  - No record read gives the result of the MG-1031 secret sweep. Its brief is rulings §19 (rulings lines 179-185), and
    its pass rule is §37 (line 711). The result has been asked of the engineering lead.
  - The ~6.40 USD residue is stated with its effect (MS 2010). It is not reconciled, because the raw request logs stay
    closed (decision 107).
- **Receipt 4 (first draft and transition):** partly closed. The draft is on a named research/paper SHA (<sha of this
  commit>), the A-D counts with denominators are in section 1.1, and the owner packet is done (XC-28; rulings §222).
- **Placeholder register:** closed. At bcb72a8ab, manuscript.md and technical-report.md hold no bold bracketed marker and
  no "[T6:" or "[post-run" marker. Slots A-K are filled and Slot L is closed without counts (MS 988; X06C:298-299,
  :317). "SLOT" in Table 11 is a location label (MS 1356-1384).
- **Spec task T016:** a non-writer PASS was given for the inventory at 6d344739d (`rp-192-review.md`:184). The
  additions at bcb72a8ab (sections 1.1 A-D, 1.5 and this section) need one more read by a reader who wrote none of them.
