# RP-192: non-writer review of the closeout draft

Research, 2026-12-14 (EST). The reviewer wrote no part of the draft. Reviewed: `docs/lab/research-review-audit/rp-192-closeout-draft.md` at
49d1200f2, against the RP-192 acceptance in `docs/lab/paper/ledger.json` and `specs/rp-192-rc1-internal-closeout/spec.md` and
`tasks.md`. The draft's sources (EXP, MS, REG, CR, DV, DL, X06) do not differ between c18a8bcfd and 49d1200f2. Nothing was run.
No run output, request log, checkpoint, rulings file, steer file or holdout path was opened.

## Verdict: FAIL

No invented value was found: every non-"unknown" cell that was checked is supported by the line it cites. E44-r2 has its own
row (check 4) and every listed disclosure sentence is present (check 5). The draft fails check 3: some cells read "unknown"
although a committed record gives the value (F1, F2), and REV-17 is called unknown although its state is on record (F4).
8 findings: 2 major, 6 minor.

## Findings

**F1 (major). A-D cells read "unknown" although b70 gives classes.**
- Draft: line 28 ("Only E44 and E44-r2-analysis have a class on record") and line 173 ("No committed record gives them").
  This affects the A-D cells at lines 58, 59, 66, 74, 80, 91, 115, 118, 126 and 130.
- Source: `agents-1210b/b70/part-2-reuse.md:251` lists 11 final classes: E31 D, E32 (frozen line) D, E43 D, E44 D, E52 D,
  E63 D, T1 A, T2 C, E32 line 2 (E32-r3-analysis) C, M0-M4 B and M5a D. Lines 256-261 of the same file give provisional
  classes for the other rows. The spec's Context table names b70 as the source of the provisional classes.
- What is wrong: these cells must cite b70, or say why its classes are not used. The 12-10 date and the T6 confirmation
  can be stated with them.

**F2 (major). Evaluable cells read "unknown" although rev11-fill-sheets gives an effective n.**
- Draft: the evaluable cells at lines 52 (E13), 53 (E14), 58 (E31), 70 (E48), 75 (E56), 76 (E57), 77 (E58) and 78 (E59).
- Source: EXP 638 names `rev11-fill-sheets.md` as the record of "what each result file gives on its units". That file
  gives:
  - E13: 0 recorded calls (:594).
  - E14: 0 of 21 cells observed (:622).
  - E31: 24 album briefs, 216 cells ok (:806).
  - E48: 600 statements checked of 600 (:1177).
  - E56, E57 and E58: 0 prompts each (:1352, :1389, :1421).
  - E59: 24 songs against 72 controls per generator (:1473).

  E39's section, from :930, gives specification counts for each primary.
- What is wrong: EXP's "n/r" means only that the primary block gives no count (EXP 640). The draft's parenthetical is
  accurate, but the cell is not "unknown" while a record gives the value. Cite the fill-sheet value, or state the rule
  that excludes it.

**F3 (minor). The T2 status gives one reason where the record gives two.**
- Draft: line 118 ("blocks 7-24 not run: owner end").
- Source: MS 1467 says "Two reasons are on record": research closed the study at 6 blocks (rulings §56), and the owner
  ended the experiments early. b70:280 also rests T2's class on §56.
- What is wrong: the row should carry both reasons. Disclosure 5 (line 148) correctly follows MS 1393.

**F4 (minor). REV-17's state is called unknown.**
- Draft: lines 176-178.
- Source: `x06-research-closeout-checklist.md:167` records XC-25 (the REV-17 rerun on the filled text) as "open (pre-step
  8b0f62aa0)". The spec's Context table names this checklist.
- What is wrong: the cell should read open, with that source.

**F5 (minor). X06:18 does not support the paid-line totals it is cited for.**
- Draft: line 109 ("1,065 cells planned, 328 accepted, 736 failed and 1 excluded (MS 1031; X06:18)").
- Source: X06:18 gives "1,064 counted cells; 736 gave no accepted plan or song". It counts them over a different set of
  lines that includes RR-1..RR-5, P3 and RR-6B. MS 1031 alone supports the draft's numbers.
- What is wrong: drop X06:18 from this cite. The mismatch between X06:18's line list and its count should go to the X06
  writer.

**F6 (minor). T1's build sha is not given by its cite.**
- Draft: line 115 ("3190b5597 (MS 1885-1887)").
- Source: MS 1885-1887 gives 3190b5597 for RC1 runs only, and names other builds for later lines without naming T1.
  MS 1420 says only "frozen bench". CR:74 (T1, section 1b) names no build, and CR:38 heads section 1a only.
- What is wrong: cite a line that names T1's sha, or keep "frozen bench (MS 1420)" alone.

**F7 (minor). M-28 is treated as closed without its close condition.**
- Draft: lines 158-159 ("This is M-28's sentence ... states the actual form"). Section 3 does not list M-28 as open.
- Source: `agents-1210b/b100-minors-log.md:83-84`, and the close condition in
  `agents-1210b/rp192-rc1-closeout-record.md:151`: "the receipt 2 reviewer is named and the review form known".
- What is wrong: no cited record names the receipt 2 reviewer. List M-28 as open, or cite the record that closes it.

**F8 (minor). The stage 2 intended units leave out arm R.**
- Draft: line 101 ("arms A, B, C, D, C2 and var-A").
- Source: EXP 1023 gives arm R as 30, context, 0 USD. The draft lists arm R for stage 1 at line 100.
- What is wrong: the two rows are inconsistent. Add arm R as context-only, or drop it from both rows.

## Items open, not failures of the draft

The draft marks these as unmet:
- T013: the per-entry A-D classes and the R19-09 four-dimension table (see F1 for the classes already on record).
- T015: M-29.
- The current state of receipts 1-4 and of the placeholder register.
- REV-17 (see F4).
- T016: a non-writer PASS. This review does not give one.

## Cells checked

- **Entries, 42 rows: all checked.** For each row, the status, build, attempted and evaluable cells were checked against:
  - REG 7-48;
  - EXP 454-455 (build);
  - EXP 529-570 (intended);
  - EXP 586-627 (attempts and effective n);
  - EXP 631-637 (totals; the attempts sum to 50, which matches EXP 634).

  All of these cells match.
- **Side lines, 3 rows.** E44-r2-analysis was checked against MS 1103-1104, MS 1376, MS 1398, DV:276, DV:356 and CR:235.
  E32-r3-analysis against MS 1190-1196, MS 1887 and DV:269. E39-r2 against MS 1105-1106 and DV:283. All match.
- **Paid lines and blocks, 8 rows**, against EXP 1002, 1015-1033, 1060 and 1073-1096, and MS 1013 and 1017-1031. All
  match, apart from F5 and F8.
- **Later lanes, 20 rows**, against MS 1418-1477, MS 1885-1887, EXP 1160-1174, EXP 1044-1046, EXP 1193, CR:38-107 and
  X06:20. All match, apart from F3 and F6.
- **Non-"unknown" A-D cells.** E44 "D final" (EXP 612; CR:235) and E44-r2-analysis "D final" (CR:235) are both supported.
- **Disclosures 1-11** (lines 139-159) were checked against X06:7-8, 16, 25, 41-42, 56-58 and 77; MS 1393, 1484-1485 and
  1726; CR:20, 31, 100-107, 184, 250-251 and 283; and DL:5-7. All are supported, apart from F7.
- **Presence lists.**
  - The 42 entries at EXP 669-710 are each in place. A script compared each sentence with
    `rc1-disclosure-register.md` §2: all 42 are word-for-word the same.
  - Table 11 items 22, 23 and 25-54 are at MS 1350-1381, in order.
- **Path note** (lines 17-19). The three paths the brief named are absent at HEAD and on main, as the draft says.
- **Spot-checks of "unknown" cells.**
  - Values given by a record: E13, E14, E31, E48 and E59 evaluable (F2); A-D for E31, E43, T1, T2 and M5a (F1); REV-17
    (F4).
  - Unknown is correct: E32-r3-analysis attempted (CR:143 lists the folder, with no count); X38 counts (EXP 1046; CR:42);
    MIDI production intended (EXP 1166-1170); the sizes of the RR add-on lines (MS 1469); the CLI lanes' build (CR:98).
