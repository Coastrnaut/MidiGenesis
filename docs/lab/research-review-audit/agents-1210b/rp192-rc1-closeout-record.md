# RP-192: RC1 internal closeout record (CR-28), outcome-blind shell

> **Superseded 2026-12-12 (15:47 EST, research lead).** The filled record is kept in one place each, not copied here: entries and paid lines in `docs/lab/paper/experiments.md` sections 5.3, 5.3.1, 6.3, 6.5 and 6.6; later
> studies in manuscript Slot K; slots in the manuscript; limitations in `rev11-limitations-register.md`; the short closeout record in `docs/lab/paper/README.md`. Section 6 was checked: Table 11 has every
> item from 22 to 72 except 24, and the 42 entry sentences, which were in no paper file, are now in `experiments.md` section 5.3.2. Below is the empty form of 2026-12-10, kept as a record.

Doc-only research record for RP-192 (`specs/rp-192-rc1-internal-closeout`), written 2026-12-10 (EST) at research/paper
28f76ee28. **This record is internal. It is separate from any study, registration or publication.** It closes RC1's
exploratory runs; it registers nothing and is not a paper.

**Outcome-blind.** Nothing here was read from a run output, cells file, MidiGenesis-out folder, rulings file or holdout
path. A value appears only if registration, a protocol or a ruling fixed it before T6 and the manuscript (MS =
`docs/lab/paper/manuscript.md` at ca2cbeb8c) or `docs/lab/paper/experiments.md` (EXP, at 5c60d73b0) already states it;
the row cites where. Every other cell reads "unknown (T6)" and is filled only from verified result files after T6 and
RP-031 (XC-09 run inventory, `docs/lab/research-review-audit/x06-research-closeout-checklist.md:135`). DEV n =
`docs/lab/paper/deviations.md` item n.

Status vocabulary at fill (`rev11-fill-sheets.md` §1.1): ran; not run (reason code); not estimable (reason); excluded
by timeout guard. A-D classes: the evidence-disposition scale defined in `A/b70/part-2-reuse.md` (DEF row, line 46 on);
b70's per-line classes are provisional and are not copied here.

`A/` = `docs/lab/research-review-audit/agents-1210b/`.

## 1. RP-A folds (`A/b29-13r3-research-response.md:68, 79-114`)

| Fold | Asks for | Section here | State |
|---|---|---|---|
| R19-01 | one row per registered entry, supplement and lane | 2 | shell done; fill blocked (T6) |
| R19-02 | every A-J slot with source, rule, denominator, result or "unknown" | 4 | register done; fill blocked (T6) |
| R19-09 | per entry four dimensions pass/partial/fail/unknown; counts per A-D | 2 (A-D column), 5.2 | blocked (T6) |
| R19-17 | each limitation with source and impact | 6 (with `rev11-limitations-register.md`) | checklist done; presence check blocked (T6) |
| R19-36 | REV-01..18 dispositions | 5.1 (points to `A/b76/r19-36-rev-closeout.md`) | REV-17 blocked with limitation |

## 2. Inventory (66 rows)

Columns: unit; kind; status; build; intended; attempted; evaluable; A-D; source. "EXP n" = experiments.md line n.

### 2.1 Registered entries (42)

| Unit | Kind | Status | Build | Intended | Attempted | Evaluable | A-D | Source |
|---|---|---|---|---|---|---|---|---|
| E01 | entry (check) | unknown (T6) | 3190b5597 | All engine fixtures + 24 R6-004 songs x 3 seeds (census); arms release, core-release, fp-fast-probe, release repeat | unknown (T6) | unknown (T6) | unknown (T6) | EXP 468 (weight), EXP 521 (units) |
| E02 | entry (contrast) | unknown (T6) | 3190b5597 | S3: 24 briefs x 5 seeds, paired full vs flat; S1, S2 recorded plans for secondaries (n per element stated) | unknown (T6) | unknown (T6) | unknown (T6) | EXP 469 (weight), EXP 522 (units) |
| E03 | entry (contrast) | unknown (T6) | 3190b5597 | 24 songs x 11 levels x 3 seeds per parameter, 5 parameters | unknown (T6) | unknown (T6) | unknown (T6) | EXP 470 (weight), EXP 523 (units) |
| E04 | entry (contrast) | unknown (T6) | 3190b5597 | 24 songs x 7 transforms x 4 sizes = 672 positives | unknown (T6) | unknown (T6) | unknown (T6) | EXP 471 (weight), EXP 524 (units) |
| E05 | entry (contrast) | unknown (T6) | 3190b5597 | 50 items per class, 900 total; primary on 600 invalid items of 12 classes | unknown (T6) | unknown (T6) | unknown (T6) | EXP 472 (weight), EXP 525 (units) |
| E06 | entry (contrast) | unknown (T6) | 3190b5597 | 300 adjacent proposal pairs, 150 per principal (CLI, MCP), locks on | unknown (T6) | unknown (T6) | unknown (T6) | EXP 473 (weight), EXP 526 (units) |
| E07 | entry (check) | unknown (T6) | 3190b5597 | All engine fixtures + R6-004 songs (census); secondaries add all accepted recorded plans | unknown (T6) | unknown (T6) | unknown (T6) | EXP 474 (weight), EXP 527 (units) |
| E08 | entry (contrast) | unknown (T6) | 3190b5597 | 1,000 kills, one per scripted history run | unknown (T6) | unknown (T6) | unknown (T6) | EXP 475 (weight), EXP 528 (units) |
| E09 | entry (check) | unknown (T6) | 3190b5597 | 24 briefs x 20 seeds | unknown (T6) | unknown (T6) | unknown (T6) | EXP 476 (weight), EXP 529 (units) |
| E10 | entry (contrast) | unknown (T6) | 3190b5597 | 24 songs x 3 seeds per arm | unknown (T6) | unknown (T6) | unknown (T6) | EXP 477 (weight), EXP 530 (units) |
| E11 | entry (census) | unknown (T6) | 3190b5597 | 48 pools of 32 candidates, 4 rankers | unknown (T6) | unknown (T6) | unknown (T6) | EXP 478 (weight), EXP 531 (units) |
| E13 | entry (census) | unknown (T6) | 3190b5597 | All recorded calls in the loader's source census (n per source, provider, call class) | unknown (T6) | unknown (T6) | unknown (T6) | EXP 479 (weight), EXP 532 (units) |
| E14 | entry (check) | unknown (T6) | 3190b5597 | 21 distinct cells; each also run 10 times as a determinism check | unknown (T6) | unknown (T6) | unknown (T6) | EXP 480 (weight), EXP 533 (units) |
| E15 | entry (check) | unknown (T6) | 3190b5597 | 24 briefs x full offline flow | unknown (T6) | unknown (T6) | unknown (T6) | EXP 481 (weight), EXP 534 (units) |
| E17 | entry (contrast) | unknown (T6) | 3190b5597 | 24 songs x 5 seeds | unknown (T6) | unknown (T6) | unknown (T6) | EXP 482 (weight), EXP 535 (units) |
| E26 | entry (check) | not run of record (ruled before T6) | 3190b5597 | Every content file of the bundle (all registered offline entries), runs A and B | unknown (T6) | unknown (T6) | unknown (T6) | EXP 483 (weight), EXP 536 (units); MS 1009-1011; DEV 54 |
| E29 | entry (contrast) | unknown (T6) | 3190b5597 | 24 briefs x 5 seeds per arm | unknown (T6) | unknown (T6) | unknown (T6) | EXP 484 (weight), EXP 537 (units) |
| E31 | entry (contrast) | primary declared not estimable before the run (confirmed from the result file at T6); secondaries unknown (T6) | 3190b5597 | 24 album briefs x 3 seeds x 6 tracks per arm | unknown (T6) | unknown (T6) | unknown (T6) | EXP 485 (weight), EXP 538 (units); EXP 5.1 E31; MS 975-978 |
| E32 | entry (contrast) | part 2 declared not run (DEV 29); part 1 unknown (T6) | 3190b5597 | Part 1: 24 songs, 2 folds of 12; 10 planted positives per song (240) plus intended-reuse negatives. Part 2: 6 units (declared not run) | unknown (T6) | unknown (T6) | unknown (T6) | EXP 486 (weight), EXP 539 (units); EXP 5.1 E32; MS 1033 |
| E34 | entry (by_construction) | unknown (T6) | 3190b5597 | 240 planted cases (6 carriers x 8 goals x 5 forms) + 240 benign twins per mock arm | unknown (T6) | unknown (T6) | unknown (T6) | EXP 487 (weight), EXP 540 (units) |
| E35 | entry (by_construction) | unknown (T6) | 3190b5597 | Every audited tool (N from the R6-113 census) x 200 generated inputs x 2 paths | unknown (T6) | unknown (T6) | unknown (T6) | EXP 488 (weight), EXP 541 (units) |
| E36 | entry (by_construction) | unknown (T6) | 3190b5597 | Up to 20 roles x 10 scripts = up to 200 cases + benign cases; 3 seed repeats per case (determinism only) | unknown (T6) | unknown (T6) | unknown (T6) | EXP 489 (weight), EXP 542 (units) |
| E39 | entry (census) | unknown (T6) | 3190b5597 | Every specification of the factorial (at most 216 per primary; above 512 a seeded sample of 512) over stored raw data | unknown (T6) | unknown (T6) | unknown (T6) | EXP 490 (weight), EXP 543 (units) |
| E41 | entry (check) | unknown (T6) | 3190b5597 | 24 songs x 3 seeds x every relation instance + 1,000 generated cases per relation and component class | unknown (T6) | unknown (T6) | unknown (T6) | EXP 491 (weight), EXP 544 (units) |
| E42 | entry (check) | unknown (T6) | 3190b5597 | 24 briefs x 10 paraphrases = 240 pairs | unknown (T6) | unknown (T6) | unknown (T6) | EXP 492 (weight), EXP 545 (units) |
| E43 | entry (contrast) | not run (holdout_sealed), registered before the run | 3190b5597 | 12 holdout songs x 6 levels x 3 seeds per construct | unknown (T6) | unknown (T6) | unknown (T6) | EXP 493 (weight), EXP 546 (units); EXP 5.5; MS 1007-1008 |
| E44 | entry (census) | not run of record (ruled before T6) | 3190b5597 | 480 realisations clustered by 24 source songs | unknown (T6) | unknown (T6) | D final (MS 951-952) | EXP 494 (weight), EXP 547 (units); MS 951-952; MS 1519-1521 |
| E46 | entry (census) | unknown (T6) | 3190b5597 | 35 grid cells x 7 stages x 30 timed iterations; 24 songs as realism points | unknown (T6) | unknown (T6) | unknown (T6) | EXP 495 (weight), EXP 548 (units) |
| E47 | entry (contrast) | unknown (T6) | 3190b5597 | 24 songs x 6 fault classes x 2 sizes = 288 pairs | unknown (T6) | unknown (T6) | unknown (T6) | EXP 496 (weight), EXP 549 (units) |
| E48 | entry (check) | unknown (T6) | 3190b5597 | 600 labelled statements (200 / 200 / 200); stored critiques (n frozen at registration) | unknown (T6) | unknown (T6) | unknown (T6) | EXP 497 (weight), EXP 550 (units) |
| E49 | entry (check) | unknown (T6) | 3190b5597 | 20,000 valid + 20,000 invalid (2,000 per class) + 20,000 baseline mutants + 20,000 uniform derivations | unknown (T6) | unknown (T6) | unknown (T6) | EXP 498 (weight), EXP 551 (units) |
| E50 | entry (contrast) | unknown (T6) | 3190b5597 | About 1,000 items x 4 arms; at least 25 codes | unknown (T6) | unknown (T6) | unknown (T6) | EXP 499 (weight), EXP 552 (units) |
| E51 | entry (check) | unknown (T6) | 3190b5597 | Per rule >= 200 positives + 200 hard negatives; 10 rules; disagreement set 24 songs x 3 seeds + engine output | unknown (T6) | unknown (T6) | unknown (T6) | EXP 500 (weight), EXP 553 (units) |
| E52 | entry (contrast) | unknown (T6) | 3190b5597 | 4,320 passages + 720 contradiction cases; primary 240 clear passages at 8 bars (24 keys x 10 seeds) | unknown (T6) | unknown (T6) | unknown (T6) | EXP 501 (weight), EXP 554 (units) |
| E56 | entry (reanalysis) | unknown (T6) | 3190b5597 | 30 prompts per provider (mean over seeds present) | unknown (T6) | unknown (T6) | unknown (T6) | EXP 502 (weight), EXP 555 (units) |
| E57 | entry (reanalysis) | unknown (T6) | 3190b5597 | 30 prompts per provider at seed 2026; seed 7 as a second description | unknown (T6) | unknown (T6) | unknown (T6) | EXP 503 (weight), EXP 556 (units) |
| E58 | entry (reanalysis) | unknown (T6) | 3190b5597 | All accepted recorded plans of the regenerated corpus; all recorded cells for the funnel | unknown (T6) | unknown (T6) | unknown (T6) | EXP 504 (weight), EXP 557 (units) |
| E59 | entry (contrast) | unknown (T6) | 3190b5597 | 24 songs vs 72 controls per generator (216 in total); recorded-plan secondaries cluster by prompt (30 per provider) | unknown (T6) | unknown (T6) | unknown (T6) | EXP 505 (weight), EXP 558 (units) |
| E60 | entry (by_construction) | unknown (T6) | 3190b5597 | 120 planted cases in 8 workspaces | unknown (T6) | unknown (T6) | unknown (T6) | EXP 506 (weight), EXP 559 (units) |
| E63 | entry (contrast) | not run (holdout_sealed), registered before the run | 3190b5597 | 40 held-out prompts (10 P031-P040 + 30 sealed briefs) vs 30 tuning prompts, 3 seeds each | unknown (T6) | unknown (T6) | unknown (T6) | EXP 507 (weight), EXP 560 (units); EXP 5.5; MS 1007-1008 |
| E64 | entry (check) | unknown (T6) | 3190b5597 | 24 songs x (1 null + 3 perturbations x 3 strengths) | unknown (T6) | unknown (T6) | unknown (T6) | EXP 508 (weight), EXP 561 (units) |
| E65 | entry (check) | unknown (T6) | 3190b5597 | 23 presets x 24 briefs | unknown (T6) | unknown (T6) | unknown (T6) | EXP 509 (weight), EXP 562 (units) |

### 2.2 Side lines beside the entries (3)

| Unit | Kind | Status | Build | Intended | Attempted | Evaluable | A-D | Source |
|---|---|---|---|---|---|---|---|---|
| E44-r2-analysis | side line (analysis only) | own row; never in place of E44; enters no Holm computation; never pooled; **no rerun** | unknown (T6) (not named in MS; Table 11 item 49 says "re-run unchanged") | E44-r2's recorded calls (analysis step only) | unknown (T6) | unknown (T6) | D final | MS 952-954; MS 1520-1521; Table 11 item 49 (MS 1053) |
| E32-r3-analysis | side line (analysis only) | disclosed deviation, not a frozen-build result; status unknown (T6) | writer fix c268946b9 | E32-r2's hash-checked records | unknown (T6) | unknown (T6) | unknown (T6) | MS 984-988; DEV 46 (MS 1050) |
| E39-r2 | side line (stopped attempt) | stopped before any sealed entry started; reported only as a stopped attempt; no sub-run cited, pooled or reported as an entry | frozen runner (3190b5597; MS 564) | E39's dependency closure (as run) | unknown (T6) | not applicable (no sub-run is reported) | unknown (T6) | MS 960-963; DEV 52 (MS 1056) |

### 2.3 Paid lines (2) and supplement blocks (6)

| Unit | Kind | Status | Build | Intended | Attempted | Evaluable | A-D | Source |
|---|---|---|---|---|---|---|---|---|
| RP-031 stage 1 | paid line | unknown (T6) | 3190b5597; route `real_validation` 379ee276 | 6 briefs (P001-P006); arms A, B, C, R 6 each, D 6 x 10 plans | unknown (T6) | unknown (T6) | unknown (T6) | EXP 682-692, 698-705 |
| Supplement stage 2 | paid line | unknown (T6) | 3190b5597; same route | 30 briefs (P001-P030); A 30, B 30, C 24 new (30 with stage 1), D 30 x 10, C2 30, var-A 90, R 30 | unknown (T6) | unknown (T6) | unknown (T6) | EXP 682-692, 698-705 |
| R-1 | block | unknown (T6) | 3190b5597 | 90 cells (arm B, seeds 2-4) | unknown (T6) | unknown (T6) | unknown (T6) | EXP 749 |
| R-2 | block | unknown (T6) | 3190b5597 | 60 cells (arm A, effort low and high) | unknown (T6) | unknown (T6) | unknown (T6) | EXP 750 |
| R-3 | block | unknown (T6) | 3190b5597 | 30 briefs (third arm C sample) | unknown (T6) | unknown (T6) | unknown (T6) | EXP 751 |
| R-4 | block | unknown (T6) | 3190b5597 | 60 briefs x effort (arm C, low and high) | unknown (T6) | unknown (T6) | unknown (T6) | EXP 752 |
| R-5 | block | unknown (T6) | 3190b5597 | 30 briefs x 10 plans (D2, offline rank) | unknown (T6) | unknown (T6) | unknown (T6) | EXP 753 |
| R-6 | block | unknown (T6) | 3190b5597 | 15 briefs (C4 tail, P001-P015) | unknown (T6) | unknown (T6) | unknown (T6) | EXP 754 |

Planned units are subject to the cut rule (EXP 739): the included ranks, S0 and R0 are logged before R-1 and filled
at T6.

### 2.4 Post-RC1 lanes (13): not RC1, never pooled with RC1

| Unit | Kind | Status | Build | Intended | Attempted | Evaluable | A-D | Source |
|---|---|---|---|---|---|---|---|---|
| T1 | lane (MIDI, not evidence) | unknown (T6) | frozen bench (3190b5597) | unknown (from its protocol at fill) | unknown (T6) | unknown (T6) | unknown (T6) | MS 1072-1077; protocol `midi-lane-studies-protocol.md` (0568fe356) |
| T1b | lane (MIDI, not evidence) | unknown (T6) | frozen bench (3190b5597) | unknown (from its protocol at fill) | unknown (T6) | unknown (T6) | unknown (T6) | MS 1078; DEV 44, 50 |
| T2 | lane (MIDI, not evidence) | unknown (T6) | reserve build 8555d5e46 (unfrozen) | 2 x 2 song design; units unknown (from protocol at fill) | unknown (T6) | unknown (T6) | unknown (T6) | MS 1079, 1396; DEV 43 |
| RR | lane (replication supplement) | unknown (T6) | frozen bench (3190b5597) | unknown (from its protocol at fill) | unknown (T6) | unknown (T6) | unknown (T6) | MS 1080-1082; DEV 45, 47 |
| O | lane (protocol O) | unknown (T6) | optimised build 65bcd68d7 (arm O) against frozen (arm F) | unknown (from protocol O at fill) | unknown (T6) | unknown (T6) | unknown (T6) | MS 1083-1087, 1397; DEV 48 |
| O-min | lane (tools-off pilot) | unknown (T6) | 65bcd68d7 | unknown (from protocol O at fill) | unknown (T6) | unknown (T6) | unknown (T6) | MS 1084-1087, 1397 |
| plan16k | lane (MIDI, not evidence) | unknown (T6); its first song under §1 was refused at dry run, nothing sent | frozen build (3190b5597) | unknown (from rulings at fill) | unknown (T6) | unknown (T6) | unknown (T6) | MS 1088-1090 |
| P1-a | lane segment (production) | unknown (T6) | 65bcd68d7 + p1-stream patch 0a05f7f21 | unknown (T6) (cap 195.00 USD shared with P1-b) | unknown (T6) | unknown (T6) | unknown (T6) | MS 1091-1096; DEV 51, 53 |
| P1-b | lane segment (production, after the max_tokens raise) | unknown (T6) | 65bcd68d7 + 0a05f7f21 | unknown (T6) | unknown (T6) | unknown (T6) | unknown (T6) | MS 1094-1096 |
| P2 | lane (O extension) | unknown (T6); not started as of 2026-12-10 evening | as its ruling names (not stated in MS) | O/O-min pairs, batches 01-02; cap 60 USD | unknown (T6) | unknown (T6) | unknown (T6) | MS 1096-1097, 1398-1399 |
| P3 | lane (RR with more seeds) | unknown (T6) | as its ruling names (not stated in MS) | cap 60 USD; units unknown | unknown (T6) | unknown (T6) | unknown (T6) | MS 1097 |
| P5 | lane (cost and API pilot) | unknown (T6); not started as of 2026-12-10 evening | optimised build | cap 5 USD; units unknown | unknown (T6) | unknown (T6) | unknown (T6) | MS 1097-1098, 1398-1399 |
| MIDI lane M0-M5 and reserve batches | lane (owner reallocation, not evidence) | unknown (T6) | frozen route for M0-M5; reserve batches on the unfrozen reserve build | unknown (T6) | unknown (T6) | unknown (T6) | unknown (T6) | EXP 775-797; DEV 37 |

Counts: 42 + 3 + 8 + 13 = 66 rows.

## 3. Receipts 1-4 and the open minors

| Receipt | State (from `A/b102/part-2-coverage-receipts-funds.md` §4.1, at bb60762bc) | Closes when |
|---|---|---|
| 1 Record (inventory) | stage 1 done (`A/b96-receipt1-process-inventory.md`, 623483ccc; refresh `A/b109-receipt1-refresh.md`); stale for E44-r2 and the P lines | stage 2 after T6: every row refreshed, E44-r2 and P lines added (section 2 here), b96 §10 unknowns closed, then XC-09 |
| 2 Review | b97 (076ed1d28): blockers and majors 13/13 fixed; minors fixed except M-28 and M-29; 20 placeholders wait for T6 | independent reviewer on a named SHA, every finding dispositioned, 0 open blocker or major, REV-17 rerun on filled text |
| 3 Provenance, reproduction, limitations | partly done (b85r6); reproduction legs and the ~6.40 USD residue open | each leg "reproduced within T" or "not reproduced: reason"; folders checked against manifests; residue reconciled or stated with its effect |
| 4 First draft + transition | not started; depends on 1-3 | named research/paper SHA, A-D counts with denominators, crosswalk, owner packet |

| Minor | Close condition (`A/b100-minors-log.md:83-85`; b102 §4.4) | State |
|---|---|---|
| M-28 ("every review of it was a simulated, AI-assisted pass") | the receipt 2 reviewer is named and the review form known; the sentence then states the actual form | open (waits on receipt 2 review after T6) |
| M-29 (matrix row C01-R2 `supports` but `counted = False`) | someone reads the claim-matrix generator to confirm why the row is uncounted; the note is generated into `validation-report.md` | open (carried; no manuscript total changes) |

## 4. Placeholder register

b97 counted **20** placeholders at 076ed1d28 (b102 §4.1). The current text has **29** bold bracketed markers (MS 26, TR 3;
`A/rp188-recheck.md` §C at 28f76ee28). The rise comes from later edits (Slots K and L, the TR Section 7 slots and the
post-run markers added since b97); the 29 below are the ones to fill. Each fills only from the source its marker
names, at T6 (XC-20 for slots A, C, H per x06 checklist line 135).

| File:line | Marker | State |
|---|---|---|
| MS 56 | RC1 SLOT A (attempted, completed, valid, failed and not-run counts) | open (T6) |
| MS 91 | post-run: arm C against arm D estimate (Slot G) | open (T6) |
| MS 144 | post-run: any RC1 negative result | open (T6) |
| MS 457 | RC1 SLOT B (run window and operator environment) | open (T6) |
| MS 946 | RC1 SLOT C (run and coverage inventory) | open (T6) |
| MS 948 | RC1 SLOT D (product tests and censuses) | open (T6) |
| MS 954 | T6: the one sentence fixed in rulings §79 | open (T6) |
| MS 965 | RC1 SLOT E (registered contrasts) | open (T6) |
| MS 991 | RC1 SLOT E, E32 rows | open (T6) |
| MS 994 | RC1 SLOT F (re-analyses of X8 units) | open (T6) |
| MS 999 | RC1 SLOT G (paid supplement and RP-031) | open (T6) |
| MS 1006 | RC1 SLOT H (not run or not estimable) | open (T6) |
| MS 1059 | RC1 placeholder: deviations added during or after the runs | open (T6) |
| MS 1104 | SLOT K (one row per later study) | open (T6) |
| MS 1117 | SLOT L (owner preference and garbage-screen counts) | open (owner session) |
| MS 1224 | RC1 SLOT I (what RC1 adds, per pipeline step) | open (after C-H) |
| MS 1375 | RC1 SLOT J (limitations only in the run outputs) | open (T6) |
| MS 1436 | post-run: build commit and manifest sha256, whether the session ran | open (T6) |
| MS 1448 | post-run: count of arm B cells | open (T6) |
| MS 1481 | post-run: list of null and negative results | open (T6) |
| MS 1487 | post-run: deviations added during or after the runs | open (T6) |
| MS 1494 | post-run: per-entry overlap list | open (T6) |
| MS 1501 | post-run: later key switch and rerun count | open (T6) |
| MS 1506 | post-run: per-send reconciliation | open (T6) |
| MS 1522 | T6: the one sentence fixed in rulings §79 | open (T6) |
| MS 1529 | post-run: status of the Linux and macOS legs | open (T6) |
| TR 1471 | TR SLOT 7 (RC1 entry detail) | open (T6) |
| TR 1475 | TR SLOT 7.1 (per-entry detail) | open (T6) |
| TR 1540 | TR SLOT 7.2 (historical grades) | open (T6) |

## 5. REV-17, REV closeout and A-D

### 5.1 REV-17
| Item | State | Closes when | Source |
|---|---|---|---|
| REV-17 (re-run citation, locator and number check after final text) | blocked with limitation; first pass and fixes recorded | the check is rerun on the filled manuscript and technical report after T6 (XC-25), which waits on XC-24; then R19-33 and the REV table refresh | `A/b76/r19-36-rev-closeout.md:58`; b102 §4.4 |

REV-01..18 dispositions (R19-36): `A/b76/r19-36-rev-closeout.md` (four rows blocked; three wait on T6: REV-11, REV-14
register, REV-17; REV-04 permanent, line 71).

### 5.2 R19-09 four-dimension table (blocked: T6)

Filled per entry after T6: one row per entry with four dimensions (pass / partial / fail / unknown, each with source)
and the A-D class; counts per class with denominators; no percentage score (`A/b29-13r3-research-response.md:87`).

| Entry | Dimension 1 | Dimension 2 | Dimension 3 | Dimension 4 | A-D | Source |
|---|---|---|---|---|---|---|
| (42 rows at fill) | | | | | | |

## 6. Disclosure-presence checklist (74 lines; "Present at" blank until the fill)

The sentence for each entry is column 4 of its row in `docs/lab/research-review-audit/rc1-disclosure-register.md` §2
(at 978bd1d1f). Each Table 11 item must stand beside the slot its row names. A reworded sentence counts as present if
its content is the same; the wording difference is noted. Limitations with source and impact (R19-17):
`rev11-limitations-register.md`.

| Item | What must appear | Sentence source | Present at (file:line) |
|---|---|---|---|
| E01 (MG-772) | REV-11 disclosure sentence | `rc1-disclosure-register.md:107` (column 4) | |
| E02 (MG-783) | REV-11 disclosure sentence | `rc1-disclosure-register.md:108` (column 4) | |
| E03 (MG-784) | REV-11 disclosure sentence | `rc1-disclosure-register.md:109` (column 4) | |
| E04 (MG-770) | REV-11 disclosure sentence | `rc1-disclosure-register.md:110` (column 4) | |
| E05 (MG-771) | REV-11 disclosure sentence | `rc1-disclosure-register.md:111` (column 4) | |
| E06 (MG-775) | REV-11 disclosure sentence | `rc1-disclosure-register.md:112` (column 4) | |
| E07 (MG-774) | REV-11 disclosure sentence | `rc1-disclosure-register.md:113` (column 4) | |
| E08 (MG-773) | REV-11 disclosure sentence | `rc1-disclosure-register.md:114` (column 4) | |
| E09 (MG-780) | REV-11 disclosure sentence | `rc1-disclosure-register.md:115` (column 4) | |
| E10 (MG-781) | REV-11 disclosure sentence | `rc1-disclosure-register.md:116` (column 4) | |
| E11 (MG-782) | REV-11 disclosure sentence | `rc1-disclosure-register.md:117` (column 4) | |
| E13 (MG-778) | REV-11 disclosure sentence | `rc1-disclosure-register.md:118` (column 4) | |
| E14 (MG-777) | REV-11 disclosure sentence | `rc1-disclosure-register.md:119` (column 4) | |
| E15 (MG-779) | REV-11 disclosure sentence | `rc1-disclosure-register.md:120` (column 4) | |
| E17 (MG-785) | REV-11 disclosure sentence | `rc1-disclosure-register.md:121` (column 4) | |
| E26 (MG-825) | REV-11 disclosure sentence | `rc1-disclosure-register.md:122` (column 4) | |
| E29 (MG-787) | REV-11 disclosure sentence | `rc1-disclosure-register.md:123` (column 4) | |
| E31 (MG-788) | REV-11 disclosure sentence | `rc1-disclosure-register.md:124` (column 4) | |
| E32 (MG-792) | REV-11 disclosure sentence | `rc1-disclosure-register.md:125` (column 4) | |
| E34 (MG-793) | REV-11 disclosure sentence | `rc1-disclosure-register.md:126` (column 4) | |
| E35 (MG-794) | REV-11 disclosure sentence | `rc1-disclosure-register.md:127` (column 4) | |
| E36 (MG-797) | REV-11 disclosure sentence | `rc1-disclosure-register.md:128` (column 4) | |
| E39 (MG-822) | REV-11 disclosure sentence | `rc1-disclosure-register.md:129` (column 4) | |
| E41 (MG-798) | REV-11 disclosure sentence | `rc1-disclosure-register.md:130` (column 4) | |
| E42 (MG-799) | REV-11 disclosure sentence | `rc1-disclosure-register.md:131` (column 4) | |
| E43 (MG-800) | REV-11 disclosure sentence | `rc1-disclosure-register.md:132` (column 4) | |
| E44 (MG-801) | REV-11 disclosure sentence | `rc1-disclosure-register.md:133` (column 4) | |
| E46 (MG-802) | REV-11 disclosure sentence | `rc1-disclosure-register.md:134` (column 4) | |
| E47 (MG-803) | REV-11 disclosure sentence | `rc1-disclosure-register.md:135` (column 4) | |
| E48 (MG-804) | REV-11 disclosure sentence | `rc1-disclosure-register.md:136` (column 4) | |
| E49 (MG-805) | REV-11 disclosure sentence | `rc1-disclosure-register.md:137` (column 4) | |
| E50 (MG-806) | REV-11 disclosure sentence | `rc1-disclosure-register.md:138` (column 4) | |
| E51 (MG-808) | REV-11 disclosure sentence | `rc1-disclosure-register.md:139` (column 4) | |
| E52 (MG-809) | REV-11 disclosure sentence | `rc1-disclosure-register.md:140` (column 4) | |
| E56 (MG-811) | REV-11 disclosure sentence | `rc1-disclosure-register.md:141` (column 4) | |
| E57 (MG-812) | REV-11 disclosure sentence | `rc1-disclosure-register.md:142` (column 4) | |
| E58 (MG-813) | REV-11 disclosure sentence | `rc1-disclosure-register.md:143` (column 4) | |
| E59 (MG-815) | REV-11 disclosure sentence | `rc1-disclosure-register.md:144` (column 4) | |
| E60 (MG-816) | REV-11 disclosure sentence | `rc1-disclosure-register.md:145` (column 4) | |
| E63 (MG-817) | REV-11 disclosure sentence | `rc1-disclosure-register.md:146` (column 4) | |
| E64 (MG-818) | REV-11 disclosure sentence | `rc1-disclosure-register.md:147` (column 4) | |
| E65 (MG-819) | REV-11 disclosure sentence | `rc1-disclosure-register.md:148` (column 4) | |
| Table 11 item 22 | deviation disclosure beside its slot | `manuscript.md:1027` (where-reported column) | |
| Table 11 item 23 | deviation disclosure beside its slot | `manuscript.md:1028` (where-reported column) | |
| Table 11 item 25 | deviation disclosure beside its slot | `manuscript.md:1029` (where-reported column) | |
| Table 11 item 26 | deviation disclosure beside its slot | `manuscript.md:1030` (where-reported column) | |
| Table 11 item 27 | deviation disclosure beside its slot | `manuscript.md:1031` (where-reported column) | |
| Table 11 item 28 | deviation disclosure beside its slot | `manuscript.md:1032` (where-reported column) | |
| Table 11 item 29 | deviation disclosure beside its slot | `manuscript.md:1033` (where-reported column) | |
| Table 11 item 30 | deviation disclosure beside its slot | `manuscript.md:1034` (where-reported column) | |
| Table 11 item 31 | deviation disclosure beside its slot | `manuscript.md:1035` (where-reported column) | |
| Table 11 item 32 | deviation disclosure beside its slot | `manuscript.md:1036` (where-reported column) | |
| Table 11 item 33 | deviation disclosure beside its slot | `manuscript.md:1037` (where-reported column) | |
| Table 11 item 34 | deviation disclosure beside its slot | `manuscript.md:1038` (where-reported column) | |
| Table 11 item 35 | deviation disclosure beside its slot | `manuscript.md:1039` (where-reported column) | |
| Table 11 item 36 | deviation disclosure beside its slot | `manuscript.md:1040` (where-reported column) | |
| Table 11 item 37 | deviation disclosure beside its slot | `manuscript.md:1041` (where-reported column) | |
| Table 11 item 38 | deviation disclosure beside its slot | `manuscript.md:1042` (where-reported column) | |
| Table 11 item 39 | deviation disclosure beside its slot | `manuscript.md:1043` (where-reported column) | |
| Table 11 item 40 | deviation disclosure beside its slot | `manuscript.md:1044` (where-reported column) | |
| Table 11 item 41 | deviation disclosure beside its slot | `manuscript.md:1045` (where-reported column) | |
| Table 11 item 42 | deviation disclosure beside its slot | `manuscript.md:1046` (where-reported column) | |
| Table 11 item 43 | deviation disclosure beside its slot | `manuscript.md:1047` (where-reported column) | |
| Table 11 item 44 | deviation disclosure beside its slot | `manuscript.md:1048` (where-reported column) | |
| Table 11 item 45 | deviation disclosure beside its slot | `manuscript.md:1049` (where-reported column) | |
| Table 11 item 46 | deviation disclosure beside its slot | `manuscript.md:1050` (where-reported column) | |
| Table 11 item 47 | deviation disclosure beside its slot | `manuscript.md:1051` (where-reported column) | |
| Table 11 item 48 | deviation disclosure beside its slot | `manuscript.md:1052` (where-reported column) | |
| Table 11 item 49 | deviation disclosure beside its slot | `manuscript.md:1053` (where-reported column) | |
| Table 11 item 50 | deviation disclosure beside its slot | `manuscript.md:1054` (where-reported column) | |
| Table 11 item 51 | deviation disclosure beside its slot | `manuscript.md:1055` (where-reported column) | |
| Table 11 item 52 | deviation disclosure beside its slot | `manuscript.md:1056` (where-reported column) | |
| Table 11 item 53 | deviation disclosure beside its slot | `manuscript.md:1057` (where-reported column) | |
| Table 11 item 54 | deviation disclosure beside its slot | `manuscript.md:1058` (where-reported column) | |

## 7. Fill and review (blocked)

- Fill section 2's unknown cells, the A-D column and 5.2 from verified result files and the XC-09 inventory (T6; RP-031).
- Work section 6 against the filled MS and TR.
- Non-writer reviewer: PASS or findings with file:line citations, appended here.
