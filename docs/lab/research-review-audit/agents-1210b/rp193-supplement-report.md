# RP-193: RC1 supplement R-1..R-6, descriptive report (outcome-blind shell)

Doc-only research record for RP-193 (`specs/rp-193-rc1-supplement-r-1`), written 2026-12-10 (EST) at research/paper
68ad87f43. Closeout row XC-13 (`docs/lab/research-review-audit/x06-research-closeout-checklist.md:139`): the
supplement blocks are reported apart from RC1, descriptive only.

**Status.** Outcome-blind shell. No run output, cells file, MidiGenesis-out folder, rulings file, holdout path or the
"Record" section of `rc1-supplement-block-checks.md` (line 434 on) was read. Every verdict, count and USD figure reads
"[T6]" and is filled after T6 and RP-031 from the lead's evidence, each with a citation.

**Labels.** R-1..R-6 are the six supplement blocks (ranks of protocol ยง3). They are not the closeout receipts
("Receipt 1..4") or the register rows R-01..R-29.

## 1. Descriptive-only rule

The supplement is exploratory (deviation item 36; `docs/lab/paper/experiments.md` lines 726-729). This report gives,
per block: statuses, unit counts, check verdicts and spend. It never contains:

- a p value, a statistical test, or an interval used as a test;
- an effect, difference, direction, ranking or "better/worse" statement about arms, efforts, blocks or briefs;
- a figure pooled across blocks, with RP-031 stage 1 or paid supplement stage 2, with RC1's registered cells, with the
  registered Holm family (C vs A, C vs B, C vs D; m = 3) or the 17-primary family, or with any later lane (RR, T1, T1b,
  T2, O, P1-P5, MIDI lane);
- any musical reading (adherence, metric, score, rank output); research hashes and lists those files only
  (block-checks lines 17-19).

Drift is confounded with effort in R-2 and R-4 (low and high ran after medium; experiments.md ยง6.5): stated beside those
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

Result: **unchanged** (3 of 3 protocol values equal; 0 later commits; stage 2 text equal).

## 3. Blocks as planned (protocol ยง3; experiments.md lines 749-754)

| Block | Content | Arm | Planned units | Unit | Planned USD (2x) | Status |
|---|---|---|---|---|---|---|
| R-1 | B2-B4, extra arm B samples (seeds 2, 3, 4) | B | 90 cells | brief x sample | 21.55 | [T6] |
| R-2 | effort low and high on arm A | A | 60 cells | brief x effort | 29.66 (A-low 9.89, A-high 19.77) | [T6] |
| R-3 | C3, third arm C sample | C | 30 briefs | brief | 46.17 | [T6] |
| R-4 | effort low and high on arm C, order alternating by brief | C | 60 briefs | brief x effort | 138.51 (C-low 46.17, C-high 92.34) | [T6] |
| R-5 | D2, second k = 10 draw (seeds 11-20), then offline rank | D | 30 briefs x 10 plans | brief (one selected plan) | 49.23 | [T6] |
| R-6 | C4 tail, fourth arm C sample on P001-P015 | C | 15 briefs | brief | 23.09 | [T6] |
| Reserve | overrun on started cells only | - | - | - | 50.00 | [T6] |

Planned units are before the fit rule (protocol ยง4 items 2 and 4): a block may be cut or re-sized, and its status gives
the logged n.

## 4. Fit log, once before R-1 (block-checks lines 30-35)

| Id | Fact | Value | Source at fill |
|---|---|---|---|
| F1 | S0 (research spent + reserved after stage 2) | [T6] | run notes; `RV spend-total` |
| F2 | R0 = min(370.00, 499.00 - S0); CAPS = S0 + R0 | [T6] | run notes |
| F3 | included ranks (and any cut n) | [T6] | run notes |
| F4 | allocations per included block | [T6] | run notes |
| F5 | protocol hash cited in the run notes | [T6] (protocol itself unchanged, section 2) | run notes |
| F6 | lines checked flag by flag | [T6] | research message to lead and PM |

## 5. Checks per block (105 rows: 15 + 17 + 18 + 21 + 16 + 18)

Definitions are in `docs/lab/research-review-audit/rc1-supplement-block-checks.md` (pre-run text, line 3); the column
"Definition" gives the line of each check's pass condition, and "Evidence needed" the line of block-checks ยง4 that names
the lead's evidence. Verdict at fill: pass / fail / not verifiable (missing item) / not applicable (block not run).
K14 was replaced on 2026-12-10 by a row in the Record section (line 91 points to it); both are cited at fill.

### 5.1 R-1 (15 checks)

| Check | Name | Definition (block-checks line) | Evidence needed (block-checks ง4 line) | Verdict | Evidence cited |
|---|---|---|---|---|---|
| R-1 K01 | Command line | 78 | 134 | [T6] | [T6] |
| R-1 K02 | rc | 79 | 134, 137 | [T6] | [T6] |
| R-1 K03 | Model pin | 80 | 137 | [T6] | [T6] |
| R-1 K04 | Replay and uncertain | 81 | 137 | [T6] | [T6] |
| R-1 K05 | Cell count | 82 | 139 | [T6] | [T6] |
| R-1 K06 | Spend | 83 | 135, 136 | [T6] | [T6] |
| R-1 K07 | Ring reserved | 84 | 135 | [T6] | [T6] |
| R-1 K08 | Lock free and order | 85 | 142 | [T6] | [T6] |
| R-1 K09 | Binary | 86 | 140 | [T6] | [T6] |
| R-1 K10 | Songs index | 87 | 141; research re-hash (ง5) | [T6] | [T6] |
| R-1 K11 | Run records | 88 | 141 | [T6] | [T6] |
| R-1 K12 | Fresh, no resend | 89 | 134 | [T6] | [T6] |
| R-1 K13 | Time stops | 90 | 134 | [T6] | [T6] |
| R-1 K14 | Quiet windows | 91 | 145 | [T6] | [T6] |
| R-1 K15 | Research stayed blind | 92 | research command log (ง5) | [T6] | [T6] |

### 5.2 R-2 (17 checks)

| Check | Name | Definition (block-checks line) | Evidence needed (block-checks ง4 line) | Verdict | Evidence cited |
|---|---|---|---|---|---|
| R-2 K01 | Command line | 78 | 134 | [T6] | [T6] |
| R-2 K02 | rc | 79 | 134, 137 | [T6] | [T6] |
| R-2 K03 | Model pin | 80 | 137 | [T6] | [T6] |
| R-2 K04 | Replay and uncertain | 81 | 137 | [T6] | [T6] |
| R-2 K05 | Cell count | 82 | 139 | [T6] | [T6] |
| R-2 K06 | Spend | 83 | 135, 136 | [T6] | [T6] |
| R-2 K07 | Ring reserved | 84 | 135 | [T6] | [T6] |
| R-2 K08 | Lock free and order | 85 | 142 | [T6] | [T6] |
| R-2 K09 | Binary | 86 | 140 | [T6] | [T6] |
| R-2 K10 | Songs index | 87 | 141; research re-hash (ง5) | [T6] | [T6] |
| R-2 K11 | Run records | 88 | 141 | [T6] | [T6] |
| R-2 K12 | Fresh, no resend | 89 | 134 | [T6] | [T6] |
| R-2 K13 | Time stops | 90 | 134 | [T6] | [T6] |
| R-2 K14 | Quiet windows | 91 | 145 | [T6] | [T6] |
| R-2 K15 | Research stayed blind | 92 | research command log (ง5) | [T6] | [T6] |
| R-2 E1 | Effort dry run | 113 | 143 | [T6] | [T6] |
| R-2 E2 | 6-brief re-size | 114 | 143 | [T6] | [T6] |

### 5.3 R-3 (18 checks)

| Check | Name | Definition (block-checks line) | Evidence needed (block-checks ง4 line) | Verdict | Evidence cited |
|---|---|---|---|---|---|
| R-3 K01 | Command line | 78 | 134 | [T6] | [T6] |
| R-3 K02 | rc | 79 | 134, 137 | [T6] | [T6] |
| R-3 K03 | Model pin | 80 | 137 | [T6] | [T6] |
| R-3 K04 | Replay and uncertain | 81 | 137 | [T6] | [T6] |
| R-3 K05 | Cell count | 82 | 139 | [T6] | [T6] |
| R-3 K06 | Spend | 83 | 135, 136 | [T6] | [T6] |
| R-3 K07 | Ring reserved | 84 | 135 | [T6] | [T6] |
| R-3 K08 | Lock free and order | 85 | 142 | [T6] | [T6] |
| R-3 K09 | Binary | 86 | 140 | [T6] | [T6] |
| R-3 K10 | Songs index | 87 | 141; research re-hash (ง5) | [T6] | [T6] |
| R-3 K11 | Run records | 88 | 141 | [T6] | [T6] |
| R-3 K12 | Fresh, no resend | 89 | 134 | [T6] | [T6] |
| R-3 K13 | Time stops | 90 | 134 | [T6] | [T6] |
| R-3 K14 | Quiet windows | 91 | 145 | [T6] | [T6] |
| R-3 K15 | Research stayed blind | 92 | research command log (ง5) | [T6] | [T6] |
| R-3 S1 | Per-brief room | 115 | 143 | [T6] | [T6] |
| R-3 S2 | Truncated answers | 116 | 143 | [T6] | [T6] |
| R-3 S3 | One process per brief | 117 | 134 | [T6] | [T6] |

### 5.4 R-4 (21 checks)

| Check | Name | Definition (block-checks line) | Evidence needed (block-checks ง4 line) | Verdict | Evidence cited |
|---|---|---|---|---|---|
| R-4 K01 | Command line | 78 | 134 | [T6] | [T6] |
| R-4 K02 | rc | 79 | 134, 137 | [T6] | [T6] |
| R-4 K03 | Model pin | 80 | 137 | [T6] | [T6] |
| R-4 K04 | Replay and uncertain | 81 | 137 | [T6] | [T6] |
| R-4 K05 | Cell count | 82 | 139 | [T6] | [T6] |
| R-4 K06 | Spend | 83 | 135, 136 | [T6] | [T6] |
| R-4 K07 | Ring reserved | 84 | 135 | [T6] | [T6] |
| R-4 K08 | Lock free and order | 85 | 142 | [T6] | [T6] |
| R-4 K09 | Binary | 86 | 140 | [T6] | [T6] |
| R-4 K10 | Songs index | 87 | 141; research re-hash (ง5) | [T6] | [T6] |
| R-4 K11 | Run records | 88 | 141 | [T6] | [T6] |
| R-4 K12 | Fresh, no resend | 89 | 134 | [T6] | [T6] |
| R-4 K13 | Time stops | 90 | 134 | [T6] | [T6] |
| R-4 K14 | Quiet windows | 91 | 145 | [T6] | [T6] |
| R-4 K15 | Research stayed blind | 92 | research command log (ง5) | [T6] | [T6] |
| R-4 E1 | Effort dry run | 113 | 143 | [T6] | [T6] |
| R-4 E2 | 6-brief re-size | 114 | 143 | [T6] | [T6] |
| R-4 S1 | Per-brief room | 115 | 143 | [T6] | [T6] |
| R-4 S2 | Truncated answers | 116 | 143 | [T6] | [T6] |
| R-4 S3 | One process per brief | 117 | 134 | [T6] | [T6] |
| R-4 S4 | Effort order | 118 | 143 | [T6] | [T6] |

### 5.5 R-5 (16 checks)

| Check | Name | Definition (block-checks line) | Evidence needed (block-checks ง4 line) | Verdict | Evidence cited |
|---|---|---|---|---|---|
| R-5 K01 | Command line | 78 | 134 | [T6] | [T6] |
| R-5 K02 | rc | 79 | 134, 137 | [T6] | [T6] |
| R-5 K03 | Model pin | 80 | 137 | [T6] | [T6] |
| R-5 K04 | Replay and uncertain | 81 | 137 | [T6] | [T6] |
| R-5 K05 | Cell count | 82 | 139 | [T6] | [T6] |
| R-5 K06 | Spend | 83 | 135, 136 | [T6] | [T6] |
| R-5 K07 | Ring reserved | 84 | 135 | [T6] | [T6] |
| R-5 K08 | Lock free and order | 85 | 142 | [T6] | [T6] |
| R-5 K09 | Binary | 86 | 140 | [T6] | [T6] |
| R-5 K10 | Songs index | 87 | 141; research re-hash (ง5) | [T6] | [T6] |
| R-5 K11 | Run records | 88 | 141 | [T6] | [T6] |
| R-5 K12 | Fresh, no resend | 89 | 134 | [T6] | [T6] |
| R-5 K13 | Time stops | 90 | 134 | [T6] | [T6] |
| R-5 K14 | Quiet windows | 91 | 145 | [T6] | [T6] |
| R-5 K15 | Research stayed blind | 92 | research command log (ง5) | [T6] | [T6] |
| R-5 D1 | Offline rank | 119 | 143, 135 | [T6] | [T6] |

### 5.6 R-6 (18 checks)

| Check | Name | Definition (block-checks line) | Evidence needed (block-checks ง4 line) | Verdict | Evidence cited |
|---|---|---|---|---|---|
| R-6 K01 | Command line | 78 | 134 | [T6] | [T6] |
| R-6 K02 | rc | 79 | 134, 137 | [T6] | [T6] |
| R-6 K03 | Model pin | 80 | 137 | [T6] | [T6] |
| R-6 K04 | Replay and uncertain | 81 | 137 | [T6] | [T6] |
| R-6 K05 | Cell count | 82 | 139 | [T6] | [T6] |
| R-6 K06 | Spend | 83 | 135, 136 | [T6] | [T6] |
| R-6 K07 | Ring reserved | 84 | 135 | [T6] | [T6] |
| R-6 K08 | Lock free and order | 85 | 142 | [T6] | [T6] |
| R-6 K09 | Binary | 86 | 140 | [T6] | [T6] |
| R-6 K10 | Songs index | 87 | 141; research re-hash (ง5) | [T6] | [T6] |
| R-6 K11 | Run records | 88 | 141 | [T6] | [T6] |
| R-6 K12 | Fresh, no resend | 89 | 134 | [T6] | [T6] |
| R-6 K13 | Time stops | 90 | 134 | [T6] | [T6] |
| R-6 K14 | Quiet windows | 91 | 145 | [T6] | [T6] |
| R-6 K15 | Research stayed blind | 92 | research command log (ง5) | [T6] | [T6] |
| R-6 S1 | Per-brief room | 115 | 143 | [T6] | [T6] |
| R-6 S2 | Truncated answers | 116 | 143 | [T6] | [T6] |
| R-6 S3 | One process per brief | 117 | 134 | [T6] | [T6] |

## 6. Spend per block: billed and booked

Billed = USD from the wire logs; booked = USD from `RV spend-total` (spent + reserved). Both are shown; neither replaces
the other. A gap between them, or between the shares and the key-ring total, is written "unreconciled, under review",
never as zero (manuscript Slot G, MS 1002-1005). No total across blocks is used for any comparison; the sum line is an
accounting check only.

| Block | Planned USD (allocation) | Billed USD | Booked USD | Gap |
|---|---|---|---|---|
| R-1 | 21.55 | [T6] | [T6] | [T6] |
| R-2 | 29.66 | [T6] | [T6] | [T6] |
| R-3 | 46.17 | [T6] | [T6] | [T6] |
| R-4 | 138.51 | [T6] | [T6] | [T6] |
| R-5 | 49.23 (rank step 0 USD) | [T6] | [T6] | [T6] |
| R-6 | 23.09 | [T6] | [T6] | [T6] |
| Reserve used | up to 50.00 | [T6] | [T6] | [T6] |
| Accounting sum (not a result) | 358.20 | [T6] | [T6] | [T6] |

## 7. Wording screen

Method, in plain words: this file was searched for the words p value, "p =", test, significant, interval, effect,
better, worse, improved, "more than", "less than", rank, pooled, overall, combined and average; every hit was read. A
hit counts only if it makes a pooled or inferential statement; text that forbids such statements, check names (for
example "Offline rank", the D1 rank step) and protocol facts do not count.

Result at writing: **0 pooled or inferential statements.** Re-run on the filled text after T6.

## 8. Fill and review (blocked)

- Fill sections 3-6 from the lead's evidence and the block-checks Record section (T6; RP-031; XC-08 for spend).
- Re-run section 7 on the filled text; a non-writer read with file:line citations is appended here.
