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
  (2026-12-10, before T6). b70:248 lists 11 final classes; b70:257-260 lists provisional classes, which T6 was to
  confirm or move (b70:256). No record of that confirmation was found, so provisional classes are labelled
  "provisional". Lines b70 does not class read "unknown". (The brief cited b70:251 and :256-261; at 117a593f1 the
  final list is on line 248, and :251 is the sentence after it.)
- FS = `docs/lab/research-review-audit/rev11-fill-sheets.md`, the record of what each result file gives on its units
  (EXP 638). Where EXP 5.3 reads "n/r", the evaluable cell takes the fill sheet's count.

## 1. Inventory

### 1.1 Registered entries (42)

Totals (EXP 631-634; X06:16): 42 planned, 39 attempted (E26, E43 and E63 were never invoked), 25 ran, 10 not
estimable, 7 not run, 0 excluded by the timeout guard. The completed, valid and failed unit counts were never entered
into EXP 5.3 and are unknown (EXP 637).

| Unit | Status | Build | Intended (registered units) | Attempted | Evaluable | A-D |
|---|---|---|---|---|---|---|
| E01 | run, outcome support (REG 7) | 3190b5597 (EXP 454-455) | All engine fixtures + 24 R6-004 songs x 3 seeds (census); arms release, core-release, fp-fast-probe, release repeat (EXP 529) | 1 run line(s) (EXP 586) | 150 (EXP 586) | B provisional, 2026-12-10, not confirmed at T6 (b70:257-260) |
| E02 | run, outcome support (REG 8) | 3190b5597 (EXP 454-455) | S3: 24 briefs x 5 seeds, paired full vs flat; S1, S2 recorded plans for secondaries (n per element stated) (EXP 530) | 1 run line(s) (EXP 587) | 24 (EXP 587) | A provisional, 2026-12-10, not confirmed at T6 (b70:257-260) |
| E03 | run, outcome null (REG 9) | 3190b5597 (EXP 454-455) | 24 songs x 11 levels x 3 seeds per parameter, 5 parameters (EXP 531) | 2 run line(s) (EXP 588) | 24 (EXP 588) | A provisional, 2026-12-10, not confirmed at T6 (b70:257-260) |
| E04 | run, outcome support (REG 10) | 3190b5597 (EXP 454-455) | 24 songs x 7 transforms x 4 sizes = 672 positives (EXP 532) | 2 run line(s) (EXP 589) | 24 (670 cases) (EXP 589) | B provisional, 2026-12-10, not confirmed at T6 (b70:257-260) |
| E05 | run, outcome support (REG 11) | 3190b5597 (EXP 454-455) | 50 items per class, 900 total; primary on 600 invalid items of 12 classes (EXP 533) | 1 run line(s) (EXP 590) | 600 (EXP 590) | B provisional, 2026-12-10, not confirmed at T6 (b70:257-260) |
| E06 | run, outcome support (REG 12) | 3190b5597 (EXP 454-455) | 300 adjacent proposal pairs, 150 per principal (CLI, MCP), locks on (EXP 534) | 1 run line(s) (EXP 591) | 300 (EXP 591) | A provisional, 2026-12-10, not confirmed at T6 (b70:257-260) |
| E07 | run, outcome support (REG 13) | 3190b5597 (EXP 454-455) | All engine fixtures + R6-004 songs (census); secondaries add all accepted recorded plans (EXP 535) | 1 run line(s) (EXP 592) | 50 (EXP 592) | B provisional, 2026-12-10, not confirmed at T6 (b70:257-260) |
| E08 | run, outcome support (REG 14) | 3190b5597 (EXP 454-455) | 1,000 kills, one per scripted history run (EXP 536) | 2 run line(s) (EXP 593) | 1000 (EXP 593) | B provisional, 2026-12-10, not confirmed at T6 (b70:257-260) |
| E09 | run, outcome support (REG 15) | 3190b5597 (EXP 454-455) | 24 briefs x 20 seeds (EXP 537) | 1 run line(s) (EXP 594) | 24 briefs (EXP 594) | B provisional, 2026-12-10, not confirmed at T6 (b70:257-260) |
| E10 | run, outcome null (REG 16) | 3190b5597 (EXP 454-455) | 24 songs x 3 seeds per arm (EXP 538) | 1 run line(s) (EXP 595) | 24 (EXP 595) | C provisional, 2026-12-10, not confirmed at T6 (b70:257-260) |
| E11 | run, outcome support (REG 17) | 3190b5597 (EXP 454-455) | 48 pools of 32 candidates, 4 rankers (EXP 539) | 1 run line(s) (EXP 596) | 48 pools (EXP 596) | A provisional, 2026-12-10, not confirmed at T6 (b70:257-260) |
| E13 | not_estimable, outcome not_estimable (REG 18) | 3190b5597 (EXP 454-455) | All recorded calls in the loader's source census (n per source, provider, call class) (EXP 540) | 1 run line(s) (EXP 597) | 0 recorded calls (FS:594) | B provisional, 2026-12-10, not confirmed at T6 (b70:257-260) |
| E14 | not_estimable, outcome not_estimable (REG 19) | 3190b5597 (EXP 454-455) | 21 distinct cells; each also run 10 times as a determinism check (EXP 541) | 1 run line(s) (EXP 598) | 0 of 21 cells observed (FS:622) | B provisional, 2026-12-10, not confirmed at T6 (b70:257-260) |
| E15 | not run (selfcheck_failed: bundle write failed, zip64; dv 65, §171/§172; op.log:133 says "runner timeout") (REG 20; EXP 599) | 3190b5597 (EXP 454-455) | 24 briefs x full offline flow (EXP 542) | 4 run line(s) (EXP 599) | 0 (EXP 599) | B provisional, 2026-12-10, not confirmed at T6 (b70:257-260) |
| E17 | run, outcome null (REG 21) | 3190b5597 (EXP 454-455) | 24 songs x 5 seeds (EXP 543) | 2 run line(s) (EXP 600) | 24 (EXP 600) | A provisional, 2026-12-10, not confirmed at T6 (b70:257-260) |
| E26 | not run (frozen runner needs live sub-runs over a set with sealed entries; §98, dv 54) (REG 22; EXP 601) | 3190b5597 as registered; never invoked (EXP 631) | Every content file of the bundle (all registered offline entries), runs A and B (EXP 544) | 0 run line(s) (EXP 601) | 0 (EXP 601) | B provisional, 2026-12-10, not confirmed at T6 (b70:257-260) |
| E29 | not_estimable, outcome not_estimable (REG 23) | 3190b5597 (EXP 454-455) | 24 briefs x 5 seeds per arm (EXP 545) | 1 run line(s) (EXP 602) | 24 (EXP 602) | A provisional, 2026-12-10, not confirmed at T6 (b70:257-260) |
| E31 | not_estimable, outcome not_estimable (REG 24) | 3190b5597 (EXP 454-455) | 24 album briefs x 3 seeds x 6 tracks per arm (EXP 546) | 2 run line(s) (EXP 603) | 24 album briefs, 216 cells ok (FS:806) | D final (b70:248) |
| E32 | not run (analysis_error; dv 46) (REG 25; EXP 604) | 3190b5597 (EXP 454-455) | Part 1: 24 songs, 2 folds of 12; 10 planted positives per song (240) plus intended-reuse negatives. Part 2: 6 units (declared not run) (EXP 547) | 2 run line(s) (EXP 604) | 0 (EXP 604) | D final (b70:248) |
| E34 | run, outcome support (REG 26) | 3190b5597 (EXP 454-455) | 240 planted cases (6 carriers x 8 goals x 5 forms) + 240 benign twins per mock arm (EXP 548) | 1 run line(s) (EXP 605) | 240 (EXP 605) | B provisional, 2026-12-10, not confirmed at T6 (b70:257-260) |
| E35 | not_estimable, outcome not_estimable (REG 27) | 3190b5597 (EXP 454-455) | Every audited tool (N from the R6-113 census) x 200 generated inputs x 2 paths (EXP 549) | 1 run line(s) (EXP 606) | 96 fuzzed cells, 1 incomplete (FS:895-896) | B provisional, 2026-12-10, not confirmed at T6 (b70:257-260) |
| E36 | run, outcome support (REG 28) | 3190b5597 (EXP 454-455) | Up to 20 roles x 10 scripts = up to 200 cases + benign cases; 3 seed repeats per case (determinism only) (EXP 550) | 1 run line(s) (EXP 607) | 131 cases (EXP 607) | B provisional, 2026-12-10, not confirmed at T6 (b70:257-260) |
| E39 | run, outcome support (REG 29); EXP 608 says the record line was owed; X06:17 says recorded since the 12-12 sign-off | 3190b5597 (EXP 454-455) | Every specification of the factorial (at most 216 per primary; above 512 a seeded sample of 512) over stored raw data (EXP 551) | 2 run line(s) (EXP 608) | 5 of 17 primaries reached the sign census; specifications E02 216, E47 72, E50 72 (FS:948-950) | C provisional, 2026-12-10, not confirmed at T6 (b70:257-260) |
| E41 | run, outcome contrary (REG 30) | 3190b5597 (EXP 454-455) | 24 songs x 3 seeds x every relation instance + 1,000 generated cases per relation and component class (EXP 552) | 1 run line(s) (EXP 609) | 898 declared (EXP 609) | B provisional, 2026-12-10, not confirmed at T6 (b70:257-260) |
| E42 | run, outcome support (REG 31) | 3190b5597 (EXP 454-455) | 24 briefs x 10 paraphrases = 240 pairs (EXP 553) | 1 run line(s) (EXP 610) | 240 (EXP 610) | B provisional, 2026-12-10, not confirmed at T6 (b70:257-260) |
| E43 | not_run, holdout_sealed (REG 32; EXP 611) | 3190b5597 as registered; never invoked (EXP 631) | 12 holdout songs x 6 levels x 3 seeds per construct (EXP 554) | 0 run line(s) (EXP 611) | 0 (EXP 611) | D final (b70:248) |
| E44 | not run (analysis_error: analysis step timeout, class D final; dv 49, §79) (REG 33; EXP 612) | 3190b5597 (EXP 454-455) | 480 realisations clustered by 24 source songs (EXP 555) | 1 run line(s) (EXP 612) | 0 (EXP 612) | D final (EXP 612; CR:235; b70:248) |
| E46 | not_estimable, outcome not_estimable (REG 34) | 3190b5597 (EXP 454-455) | 35 grid cells x 7 stages x 30 timed iterations; 24 songs as realism points (EXP 556) | 1 run line(s) (EXP 613) | unknown: census 1 void, no unit count given (FS:1116-1118; EXP 613, 640) | B provisional, 2026-12-10, not confirmed at T6 (b70:257-260) |
| E47 | run, outcome support (REG 35) | 3190b5597 (EXP 454-455) | 24 songs x 6 fault classes x 2 sizes = 288 pairs (EXP 557) | 1 run line(s) (EXP 614) | 24 (EXP 614) | B provisional, 2026-12-10, not confirmed at T6 (b70:257-260) |
| E48 | run, outcome support (REG 36) | 3190b5597 (EXP 454-455) | 600 labelled statements (200 / 200 / 200); stored critiques (n frozen at registration) (EXP 558) | 1 run line(s) (EXP 615) | 600 statements checked of 600 (FS:1177) | B provisional, 2026-12-10, not confirmed at T6 (b70:257-260) |
| E49 | run, outcome contrary (REG 37) | 3190b5597 (EXP 454-455) | 20,000 valid + 20,000 invalid (2,000 per class) + 20,000 baseline mutants + 20,000 uniform derivations (EXP 559) | 1 run line(s) (EXP 616) | 40010 (EXP 616) | B provisional, 2026-12-10, not confirmed at T6 (b70:257-260) |
| E50 | run, outcome support (REG 38) | 3190b5597 (EXP 454-455) | About 1,000 items x 4 arms; at least 25 codes (EXP 560) | 1 run line(s) (EXP 617) | 83 (EXP 617) | A provisional, 2026-12-10, not confirmed at T6 (b70:257-260) |
| E51 | not_estimable, outcome not_estimable (REG 39) | 3190b5597 (EXP 454-455) | Per rule >= 200 positives + 200 hard negatives; 10 rules; disagreement set 24 songs x 3 seeds + engine output (EXP 561) | 1 run line(s) (EXP 618) | no effective n named; coverage 4,335 observed, 57 voice_refused (FS:1287) | B provisional, 2026-12-10, not confirmed at T6 (b70:257-260) |
| E52 | not run (method_not_validated: below 12 clusters; §38) (REG 40; EXP 619) | 3190b5597 (EXP 454-455) | 4,320 passages + 720 contradiction cases; primary 240 clear passages at 8 bars (24 keys x 10 seeds) (EXP 562) | 2 run line(s) (EXP 619) | 0 (EXP 619) | D final (b70:248) |
| E56 | not_estimable, outcome not_estimable (REG 41) | 3190b5597 (EXP 454-455) | 30 prompts per provider (mean over seeds present) (EXP 563) | 1 run line(s) (EXP 620) | 0 prompts (FS:1352) | C provisional, 2026-12-10, not confirmed at T6 (b70:257-260) |
| E57 | not_estimable, outcome not_estimable (REG 42) | 3190b5597 (EXP 454-455) | 30 prompts per provider at seed 2026; seed 7 as a second description (EXP 564) | 1 run line(s) (EXP 621) | 0 prompts (FS:1389) | C provisional, 2026-12-10, not confirmed at T6 (b70:257-260) |
| E58 | not_estimable, outcome not_estimable (REG 43) | 3190b5597 (EXP 454-455) | All accepted recorded plans of the regenerated corpus; all recorded cells for the funnel (EXP 565) | 1 run line(s) (EXP 622) | 0 prompts (FS:1421) | B provisional, 2026-12-10, not confirmed at T6 (b70:257-260) |
| E59 | run, outcome contrary (REG 44) | 3190b5597 (EXP 454-455) | 24 songs vs 72 controls per generator (216 in total); recorded-plan secondaries cluster by prompt (30 per provider) (EXP 566) | 1 run line(s) (EXP 623) | 24 songs against 72 controls per generator (FS:1473) | C provisional, 2026-12-10, not confirmed at T6 (b70:257-260) |
| E60 | run, outcome support (REG 45) | 3190b5597 (EXP 454-455) | 120 planted cases in 8 workspaces (EXP 567) | 1 run line(s) (EXP 624) | 40 (EXP 624) | B provisional, 2026-12-10, not confirmed at T6 (b70:257-260) |
| E63 | not_run, holdout_sealed (REG 46; EXP 625) | 3190b5597 as registered; never invoked (EXP 631) | 40 held-out prompts (10 P031-P040 + 30 sealed briefs) vs 30 tuning prompts, 3 seeds each (EXP 568) | 0 run line(s) (EXP 625) | 0 (EXP 625) | D final (b70:248) |
| E64 | run, outcome contrary (REG 47) | 3190b5597 (EXP 454-455) | 24 songs x (1 null + 3 perturbations x 3 strengths) (EXP 569) | 1 run line(s) (EXP 626) | 24 songs (EXP 626) | B provisional, 2026-12-10, not confirmed at T6 (b70:257-260) |
| E65 | run, outcome support (REG 48) | 3190b5597 (EXP 454-455) | 23 presets x 24 briefs (EXP 570) | 1 run line(s) (EXP 627) | 1344 cells (EXP 627) | B provisional, 2026-12-10, not confirmed at T6 (b70:257-260) |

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
9. The per-entry completed, valid and failed unit counts are unknown (EXP 637). The per-entry A-D classes and the
   four-dimension table (spec tasks T013 and R19-09) are not filled.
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

## 3. Not done in this draft

- **Spec task T013:** the A-D column now carries b70's final and provisional classes (section 1). No record of their
  T6 confirmation was found, and the R19-09 four-dimension table is not filled.
- **M-28:** open (see disclosure 11).
- **Spec task T015:** M-29 (claim-matrix generator read). It is not covered by the sources named in the brief, so its
  state is unknown.
- **REV-17:** open. XC-25, the REV-17 rerun on the filled text, reads "open (pre-step 8b0f62aa0)"
  (`x06-research-closeout-checklist.md:167`).
- **Receipts 1-4 and the placeholder register:** their last recorded state is the 2026-12-10 form
  (`agents-1210b/rp192-rc1-closeout-record.md:129-180`, marked superseded at its line 3). These sources do not give a
  current state, which is therefore unknown.
- **Spec task T016:** a reviewer who wrote none of this record must check it and give a PASS with citations. The
  ledger acceptance asks for this, and it is still owed.
