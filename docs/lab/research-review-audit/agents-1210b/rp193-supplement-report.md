# RP-193: RC1 supplement R-1..R-6, process report (descriptive)

Doc-only research record for RP-193 (`specs/rp-193-rc1-supplement-r-1`), written 2026-12-10 (EST) at research/paper
68ad87f43. Closeout row XC-13 (`docs/lab/research-review-audit/x06-research-closeout-checklist.md:139`): the
supplement blocks are reported apart from RC1, descriptive only.

**Status.** Filled 2026-12-12 (EST) from the Record section of `rc1-supplement-block-checks.md` (below: BC, with its line),
`experiments.md` section 6.5 (EXP), `rulings-2026-12-10.md` and `xc08-10-checks.md`. The verdicts are the ones research recorded on 2026-12-10;
they were not judged again here. The adherence values are kept apart, in [rp-paid-items.md](../rp-paid-items.md) section 2. The shell was
written on 2026-12-10, before any run output was read.

**Labels.** R-1..R-6 are the six supplement blocks (ranks of protocol §3). They are not the closeout receipts
("Receipt 1..4") or the register rows R-01..R-29.

## 1. Descriptive-only rule

The supplement is exploratory (deviation item 36; `docs/lab/paper/experiments.md` lines 726-729). This report gives,
per block: statuses, unit counts, check verdicts and spend. It never contains:

- a p value, a statistical test, or an interval used as a test;
- an effect, difference, direction, ranking or "better/worse" statement about arms, efforts, blocks or briefs;
- a figure pooled across blocks, with RP-031 stage 1 or paid supplement stage 2, with RC1's registered cells, with the
  registered Holm family (C vs A, C vs B, C vs D; m = 3) or the 17-primary family, or with any later lane (RR, T1, T1b,
  T2, O, P1-P5, MIDI lane);
- any musical reading (adherence, metric, score, rank output). Adherence is in rp-paid-items.md section 2.

Drift is confounded with effort in R-2 and R-4 (low and high ran after medium; experiments.md §6.5): stated beside those
blocks, with no effort comparison drawn.

## 2. Frozen protocol integrity

| Item | Value | How checked |
|---|---|---|
| Protocol file | `docs/lab/research-review-audit/rc1-supplement-spend-plan.md` | - |
| sha256 at HEAD (68ad87f43) | 0802454d5c0908be43799b7a33c52a4121a757398ef99d519c87bdc109174205 | `sha256sum` of the working file |
| sha256 at 943095e2f (freeze commit) | 0802454d5c0908be43799b7a33c52a4121a757398ef99d519c87bdc109174205 | `git show 943095e2f:<path> \| sha256sum` |
| sha256 recorded before any call | 0802454d5c0908be43799b7a33c52a4121a757398ef99d519c87bdc109174205 | `docs/lab/paper/v2/rp031-stage1-commands.md:265`, added in fe52db931 |
| Commits changing the file after 943095e2f | none | `git log --oneline 943095e2f..HEAD -- <path>` prints nothing |
| Stage 2 registered text `docs/lab/paper/v2/paid-supplement-draft.md` | cbab5b650109fbd698444259269b3ab53cec83192a3435de0a36e3321a57138b | `sha256sum` equals the registered value at experiments.md line 684 |
| Protocol sha256 on 2026-12-12 (46e0cbf78) | 0802454d5c0908be43799b7a33c52a4121a757398ef99d519c87bdc109174205 | stored file, LF line ends; still no commit after 943095e2f |

Result: **unchanged** (3 of 3 protocol values equal; 0 later commits; stage 2 text equal).

## 3. Blocks as planned (protocol §3; experiments.md section 6.5, at 68ad87f43 lines 749-754)

| Block | Content | Arm | Planned units | Unit | Planned USD (2x) | Status |
|---|---|---|---|---|---|---|
| R-1 | B2-B4, extra arm B samples (seeds 2, 3, 4) | B | 90 cells | brief x sample | 21.55 | ended clean; 90 of 90 cells run: 0 plans, 89 failures, 1 provider refusal (BC 460, EXP 6.5) |
| R-2 | effort low and high on arm A | A | 60 cells | brief x effort | 29.66 (A-low 9.89, A-high 19.77) | ended clean; 60 of 60: low 6 plans, high 17 (BC 461, EXP 6.5) |
| R-3 | C3, third arm C sample | C | 30 briefs | brief | 46.17 | ended clean; 30 of 30: 29 plans, 1 refused; one of the 29 routes failed later (BC 462) |
| R-4 | effort low and high on arm C, order alternating by brief | C | 60 briefs | brief x effort | 138.51 (C-low 46.17, C-high 92.34) | ended clean; 60 of 60: low 19 plans, high 30 (BC 463) |
| R-5 | D2, second k = 10 draw (seeds 11-20), then offline rank | D | 30 briefs x 10 plans | brief (one selected plan) | 49.23 | ended clean; 30 of 30 briefs, 300 plans written, 43 accepted, 20 briefs with a ranked plan (BC 464, EXP 6.5) |
| R-6 | C4 tail, fourth arm C sample on P001-P015 | C | 15 briefs | brief | 23.09 | ended clean; 15 of 15: 14 plans, 1 refused (BC 465) |
| Reserve | overrun on started cells only | - | - | - | 50.00 | not needed |

Planned units are before the fit rule (protocol §4 items 2 and 4): a block may be cut or re-sized, and its status gives
the logged n.

## 4. Fit log, once before R-1 (block-checks lines 30-35)

| Id | Fact | Value | Source at fill |
|---|---|---|---|
| F1 | S0 (research spent + reserved after stage 2) | 130.396822 | BC 456; rulings §20.3 |
| F2 | R0 = min(370.00, 499.00 - S0); CAPS = S0 + R0 | R0 368.603178; CAPS 499.00 | BC 456 |
| F3 | included ranks (and any cut n) | R-1 to R-6, none cut | BC 456; room.log:1 |
| F4 | allocations per included block | as planned: 21.55, 29.66, 46.17, 138.51, 49.23, 23.09 | BC 456 |
| F5 | protocol hash cited in the run notes | 943095e2f, blob 0802454d...4205 | BC 456 |
| F6 | lines checked flag by flag | pass (T2), sent 22:21 EST 2026-12-09, before the first call | BC 456; room.log:1 |

## 5. Checks per block (105 rows: 15 + 17 + 18 + 21 + 16 + 18)

Definitions are in `docs/lab/research-review-audit/rc1-supplement-block-checks.md` (pre-run text, line 3); the column
"Definition" gives the line of each check's pass condition, and "Evidence needed" the line of block-checks §4 that names
the lead's evidence. Verdict at fill: pass / fail / not verifiable (missing item) / not applicable (block not run).
K14 was replaced on 2026-12-10 by a row in the Record section (line 91 points to it); both are cited at fill.

### 5.1 R-1 (15 checks)

| Check | Name | Definition (block-checks line) | Evidence needed (block-checks §4 line) | Verdict | Evidence cited |
|---|---|---|---|---|---|
| R-1 K01 | Command line | 78 | 134 | pass | BC 460 |
| R-1 K02 | rc | 79 | 134, 137 | pass | BC 460: the first line ended with rc 3 at the provider refusal of P022 sample 2; taken as a listed failure, resumed and ended rc 0 (room.log:2-3, :9) |
| R-1 K03 | Model pin | 80 | 137 | pass | BC 460 |
| R-1 K04 | Replay and uncertain | 81 | 137 | pass | BC 460 |
| R-1 K05 | Cell count | 82 | 139 | pass | BC 460: 89 failures and 1 exclusion in the adherence tables (rulings §20.6, §182) |
| R-1 K06 | Spend | 83 | 135, 136 | pass | BC 460: includes 0.188600 booked, not billed |
| R-1 K07 | Ring reserved | 84 | 135 | pass | BC 460 |
| R-1 K08 | Lock free and order | 85 | 142 | pass | BC 460 |
| R-1 K09 | Binary | 86 | 140 | pass | BC 460 |
| R-1 K10 | Songs index | 87 | 141; research re-hash (§5) | pass | BC 460 |
| R-1 K11 | Run records | 88 | 141 | pass | BC 460 |
| R-1 K12 | Fresh, no resend | 89 | 134 | pass | BC 460 |
| R-1 K13 | Time stops | 90 | 134 | pass | BC 460 |
| R-1 K14 | Quiet windows | 91 | 145 | pass | BC 460, 484 |
| R-1 K15 | Research stayed blind | 92 | research command log (§5) | pass | BC 460: as ruled; an agent tallied status values by accident, not recorded or used (register item 55) |

### 5.2 R-2 (17 checks)

| Check | Name | Definition (block-checks line) | Evidence needed (block-checks §4 line) | Verdict | Evidence cited |
|---|---|---|---|---|---|
| R-2 K01 | Command line | 78 | 134 | pass | BC 461 |
| R-2 K02 | rc | 79 | 134, 137 | pass | BC 461 |
| R-2 K03 | Model pin | 80 | 137 | pass | BC 461 |
| R-2 K04 | Replay and uncertain | 81 | 137 | pass | BC 461 |
| R-2 K05 | Cell count | 82 | 139 | pass | BC 461 |
| R-2 K06 | Spend | 83 | 135, 136 | pass | BC 461 |
| R-2 K07 | Ring reserved | 84 | 135 | pass | BC 461 |
| R-2 K08 | Lock free and order | 85 | 142 | pass | BC 461 |
| R-2 K09 | Binary | 86 | 140 | pass | BC 461 |
| R-2 K10 | Songs index | 87 | 141; research re-hash (§5) | pass | BC 461 |
| R-2 K11 | Run records | 88 | 141 | pass | BC 461 |
| R-2 K12 | Fresh, no resend | 89 | 134 | pass | BC 461 |
| R-2 K13 | Time stops | 90 | 134 | pass | BC 461 |
| R-2 K14 | Quiet windows | 91 | 145 | pass | BC 461, 484 |
| R-2 K15 | Research stayed blind | 92 | research command log (§5) | pass | BC 461: as ruled; an agent tallied status values by accident, not recorded or used (register item 55) |
| R-2 E1 | Effort dry run | 113 | 143 | pass | BC 461 |
| R-2 E2 | 6-brief re-size | 114 | 143 | pass | BC 461 |

### 5.3 R-3 (18 checks)

| Check | Name | Definition (block-checks line) | Evidence needed (block-checks §4 line) | Verdict | Evidence cited |
|---|---|---|---|---|---|
| R-3 K01 | Command line | 78 | 134 | pass | BC 462 |
| R-3 K02 | rc | 79 | 134, 137 | pass | BC 462: P010 ended rc 3 with an accepted plan: a route failure, not a plan refusal (rulings §65) |
| R-3 K03 | Model pin | 80 | 137 | pass | BC 462 |
| R-3 K04 | Replay and uncertain | 81 | 137 | pass | BC 462 |
| R-3 K05 | Cell count | 82 | 139 | pass | BC 462 |
| R-3 K06 | Spend | 83 | 135, 136 | pass | BC 462: includes 0.021040 booked, not billed |
| R-3 K07 | Ring reserved | 84 | 135 | pass | BC 462: under the amended reading (15394c207): +0.016832 held for P010's listed request |
| R-3 K08 | Lock free and order | 85 | 142 | pass | BC 462: one false stop of 39 s; two MIDI songs ran inside the pause (rulings §20.8) |
| R-3 K09 | Binary | 86 | 140 | pass | BC 462 |
| R-3 K10 | Songs index | 87 | 141; research re-hash (§5) | pass | BC 462 |
| R-3 K11 | Run records | 88 | 141 | pass | BC 462 |
| R-3 K12 | Fresh, no resend | 89 | 134 | pass | BC 462 |
| R-3 K13 | Time stops | 90 | 134 | pass | BC 462 |
| R-3 K14 | Quiet windows | 91 | 145 | pass | BC 462, 484 |
| R-3 K15 | Research stayed blind | 92 | research command log (§5) | pass | BC 462 |
| R-3 S1 | Per-brief room | 115 | 143 | pass | BC 462 |
| R-3 S2 | Truncated answers | 116 | 143 | pass | BC 462 |
| R-3 S3 | One process per brief | 117 | 134 | pass | BC 462 |

### 5.4 R-4 (21 checks)

| Check | Name | Definition (block-checks line) | Evidence needed (block-checks §4 line) | Verdict | Evidence cited |
|---|---|---|---|---|---|
| R-4 K01 | Command line | 78 | 134 | pass | BC 463 |
| R-4 K02 | rc | 79 | 134, 137 | pass | BC 463 |
| R-4 K03 | Model pin | 80 | 137 | pass | BC 463 |
| R-4 K04 | Replay and uncertain | 81 | 137 | pass | BC 463 |
| R-4 K05 | Cell count | 82 | 139 | pass | BC 463 |
| R-4 K06 | Spend | 83 | 135, 136 | pass | BC 463 |
| R-4 K07 | Ring reserved | 84 | 135 | pass | BC 463 |
| R-4 K08 | Lock free and order | 85 | 142 | pass | BC 463: in the order as amended by the standing GO (block-checks, amendment item 4), not as line 85 states it: the rest of MIDI batch M1 and the T1 study ran between R-3 and R-4 (room.log:139-141; register item 13) |
| R-4 K09 | Binary | 86 | 140 | pass | BC 463 |
| R-4 K10 | Songs index | 87 | 141; research re-hash (§5) | pass | BC 463 |
| R-4 K11 | Run records | 88 | 141 | pass | BC 463 |
| R-4 K12 | Fresh, no resend | 89 | 134 | pass | BC 463 |
| R-4 K13 | Time stops | 90 | 134 | pass | BC 463 |
| R-4 K14 | Quiet windows | 91 | 145 | pass | BC 463, 484 |
| R-4 K15 | Research stayed blind | 92 | research command log (§5) | pass | BC 463 |
| R-4 E1 | Effort dry run | 113 | 143 | pass | BC 463 |
| R-4 E2 | 6-brief re-size | 114 | 143 | pass | BC 463 |
| R-4 S1 | Per-brief room | 115 | 143 | pass | BC 463 |
| R-4 S2 | Truncated answers | 116 | 143 | pass | BC 463 |
| R-4 S3 | One process per brief | 117 | 134 | pass | BC 463 |
| R-4 S4 | Effort order | 118 | 143 | pass | BC 463 |

### 5.5 R-5 (16 checks)

| Check | Name | Definition (block-checks line) | Evidence needed (block-checks §4 line) | Verdict | Evidence cited |
|---|---|---|---|---|---|
| R-5 K01 | Command line | 78 | 134 | pass | BC 464 |
| R-5 K02 | rc | 79 | 134, 137 | pass | BC 464 |
| R-5 K03 | Model pin | 80 | 137 | pass | BC 464 |
| R-5 K04 | Replay and uncertain | 81 | 137 | pass | BC 464 |
| R-5 K05 | Cell count | 82 | 139 | pass | BC 464 |
| R-5 K06 | Spend | 83 | 135, 136 | pass | BC 464 |
| R-5 K07 | Ring reserved | 84 | 135 | pass | BC 464 |
| R-5 K08 | Lock free and order | 85 | 142 | pass | BC 464 |
| R-5 K09 | Binary | 86 | 140 | pass | BC 464: no end re-hash was found for this block; the next one, 5 s after the lock was freed, is clean (room.log:350) |
| R-5 K10 | Songs index | 87 | 141; research re-hash (§5) | pass | BC 464 |
| R-5 K11 | Run records | 88 | 141 | pass | BC 464 |
| R-5 K12 | Fresh, no resend | 89 | 134 | pass | BC 464 |
| R-5 K13 | Time stops | 90 | 134 | pass | BC 464 |
| R-5 K14 | Quiet windows | 91 | 145 | pass | BC 464, 484 |
| R-5 K15 | Research stayed blind | 92 | research command log (§5) | pass | BC 464: as ruled; an agent tallied status values by accident, not recorded or used (register item 55) |
| R-5 D1 | Offline rank | 119 | 143, 135 | pass | BC 464: four earlier tries failed, sent nothing and were overwritten by the fifth (R5-D2-rank/rank-run.log; rulings §3b); same frozen program, hash equal (rulings §23) |

### 5.6 R-6 (18 checks)

| Check | Name | Definition (block-checks line) | Evidence needed (block-checks §4 line) | Verdict | Evidence cited |
|---|---|---|---|---|---|
| R-6 K01 | Command line | 78 | 134 | pass | BC 465 |
| R-6 K02 | rc | 79 | 134, 137 | pass | BC 465 |
| R-6 K03 | Model pin | 80 | 137 | pass | BC 465 |
| R-6 K04 | Replay and uncertain | 81 | 137 | pass | BC 465 |
| R-6 K05 | Cell count | 82 | 139 | pass | BC 465 |
| R-6 K06 | Spend | 83 | 135, 136 | pass | BC 465 |
| R-6 K07 | Ring reserved | 84 | 135 | pass | BC 465 |
| R-6 K08 | Lock free and order | 85 | 142 | pass | BC 465 |
| R-6 K09 | Binary | 86 | 140 | pass | BC 465 |
| R-6 K10 | Songs index | 87 | 141; research re-hash (§5) | pass | BC 465 |
| R-6 K11 | Run records | 88 | 141 | pass | BC 465 |
| R-6 K12 | Fresh, no resend | 89 | 134 | pass | BC 465 |
| R-6 K13 | Time stops | 90 | 134 | pass | BC 465 |
| R-6 K14 | Quiet windows | 91 | 145 | pass | BC 465, 484 |
| R-6 K15 | Research stayed blind | 92 | research command log (§5) | pass | BC 465 |
| R-6 S1 | Per-brief room | 115 | 143 | pass | BC 465 |
| R-6 S2 | Truncated answers | 116 | 143 | pass | BC 465 |
| R-6 S3 | One process per brief | 117 | 134 | pass | BC 465 |

## 6. Spend per block: billed and booked

Billed = USD from the wire logs; booked = USD from `RV spend-total` (spent + reserved). Both are shown; neither replaces
the other. A gap between them, or between the shares and the key-ring total, is written "unreconciled, under review",
never as zero (manuscript Slot G, MS 1002-1005). No total across blocks is used for any comparison; the sum line is an
accounting check only.

| Block | Planned USD (allocation) | Billed USD | Booked USD | Gap |
|---|---|---|---|---|
| R-1 | 21.55 | 8.395776 | 8.584376 | 0.188600: the refused request of P022 sample 2 |
| R-2 | 29.66 | 6.619792 | 6.619792 | 0 |
| R-3 | 46.17 | 16.846280 | 16.867320 | 0.021040: the lost request of P010 |
| R-4 | 138.51 | 28.353344 | 28.353344 | 0 |
| R-5 | 49.23 (rank step 0 USD) | 20.195320 | 20.195320 | 0 |
| R-6 | 23.09 | 8.354504 | 8.354504 | 0 |
| Reserve used | up to 50.00 | 0 | 0 | 0 |
| Accounting sum (not a result) | 358.20 | 88.765016 | 88.974656 | 0.209640 |

Sources: wire logs, summed again on 2026-12-12 (2,722 results; per block 179, 112, 676, 1,124, 300 and 331) and equal to BC 460-465 and
`xc08-10-checks.md` lines 34-43. Against the key ring, the share's total grew by 1.752356 more over the evidence lines: the two requests above
and 39 cut answers that the ring does not book (rulings §20.5).

## 7. Wording screen

Method, in plain words: this file was searched for the words p value, "p =", test, significant, interval, effect,
better, worse, improved, "more than", "less than", rank, pooled, overall, combined and average; every hit was read. A
hit counts only if it makes a pooled or inferential statement; text that forbids such statements, check names (for
example "Offline rank", the D1 rank step) and protocol facts do not count.

Result at writing: 0 pooled or inferential statements. Repeated on the filled text (2026-12-12): **0**.

## 8. Review

Read on 2026-12-12 by someone who did not fill this report: [slotk-rp193-second-read.md](../slotk-rp193-second-read.md). Not covered by that read: a recount
of the adherence values from the raw score files.

Second read done on 2026-12-23: all adherence values equal (`../p1-items-to-the-end-1223.md`).
