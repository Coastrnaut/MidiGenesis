# XC-13 referee check: the RP-031 result

Research, 2026-12-12 EST. Role: a skeptical outside reader of the result filled at 15:21 EST (rulings §200). The papers were not
edited. Proposed changes are in [xc13-referee-patches.tsv](xc13-referee-patches.tsv) (29 patches, each exact text occurs once).
In that file `\n` is a line break. The papers have CRLF line ends in the checkout, so apply the patches on LF text.

## Verdict

- **The published numbers are right and are the registered ones.** No blocker.
- **The wording needs four major fixes.** The score is in effect one check of the key, arm A is described wrongly, the plan step is not
  cost-matched, and the detectable effect is stated too favourably.
- No conclusion changes: C higher than A because of refused plans, C higher than B because B always failed, no difference shown
  between C and D. No claim grade is involved.

## 1. What was recomputed

A new script read the raw `score-e63` and `rank-d` outputs. It uses none of the code of `xc13_adherence.py` or `xc13_recount.py`.

| Check | Result |
|---|---|
| Cell values A, B, C, C2, D, R against values.csv | 180 compared, 0 differ |
| Arm D: rank 0, ties to the lowest seed | 23 briefs; the top score is unique in each; the value used is that plan's |
| C against A | 18 non-zero, W+ 157, p 0.000317, shift 0.5 |
| C against B | 26 non-zero, W+ 351, p 1.49e-08, shift 1.0 |
| C against D | 10 non-zero, W+ 40.5, p 0.1172, shift 0 |
| Per protocol | C-A 11 pairs, p 1.0; C-D 22 pairs, W+ 1.5, p 0.9375 |
| P015 and P020 set to 0 (the recount's first error) | p 0.0437, as §200 says |
| Holm, m = 3 | 0.0006, < 0.0001, 0.1172, as printed |
| T5 and T6 | 0.000 (-1 to 1), 4 briefs; 1.000, 0.500, 23 briefs |
| Report section 6 against tables.md | all 84 table rows are in the report word for word |
| Hashes | tables.md, values.csv, both hash lists and the report (LF) equal the values in §200 and the report |

Failed cells are 0, zero differences are dropped, the direction is "C greater" and the interval is two-sided, as ruled before scoring.
Every result number in Slot G, Slot I, the abstract, the open question and the owner packet's paid-study bullet agrees with the tables.

## 2. Major findings

**F1. Arm A was not "one call".** Slot G (table and heading), report section 6 (heading) and the owner packet ("one direct call") say so.
Arm A is registered with at most one repair, and T1 gives a median of 2 calls and 1 repair. This is a factual error, and it makes the
comparison look more uneven than it was. Fix: "one plan, at most one repair call".

**F2. The score is in effect one yes-or-no check of the key.** The papers say "one attribute in 7 briefs, two in 21 and three in 2". But
tonic and mode got the same verdict in all 690 scored songs of arms A, C, C2, D and var-A that name both. They come from one key label, and the tonic is marked wrong
whenever the label differs: a D major song fails the tonic of a "D mixolydian" brief.
- So 28 of 30 briefs have one check. 84 of the 90 values from accepted plans (A, C, C2, D) are exactly 0 or 1.
- The estimate returned only major and minor. P021 (mixolydian, with a metre) is therefore capped at 1/3: every plan and arm R got exactly 1/3 there.
- Judging tonic and mode apart, from the same labels, leaves all three tests unchanged.
- The protocol (section 5, item 3) lists tonic and mode as separate verdicts. The frozen scorer is the registered rule, so this is a
  limit to state, not a wrong number. The lead may want a deviation note.

**F3. The plan step, which is what is compared, was not cost-matched.** Arm D was matched to arm C's whole route. Only arm C's plan is scored.
The six C and C2 cells that stopped at the plan step cost 0.131 to 0.192 USD; arm D's median is 0.682. The text says only that the cost
"includes role comments". Two more differences are not stated: arm D had no repair call while A and C could use one, and
its ranking had a choice in only 14 briefs (9 had one accepted plan, 7 none). The cost gap favours D, the missing repair favours C.

**F4. "With 30 briefs the test could detect a standardised shift of about 0.48" is too favourable.** The value is the same in all three
rows, so it depends only on n = 30. It is for 80% power at alpha 0.05 before Holm, and does not include the 20 zero differences, which left 10
briefs in the C-D test. The registration announced this power loss (section 5). Fix: state the conditions and say the real sensitivity was lower.

**F8. Other passages still speak as if no result existed, or as if C against D tested roles.**
- Section 7.2 says the contrast "is held for RC1 (Section 6)"; Section 1 has the label "held for RC1".
- Claims not made, item 5, sets C against D apart as a matched-budget test of roles. It tests only a plan step. Patched in all three places.

## 3. Minor findings

- **F5. Slot I contradicts itself.** It says arm C's plans "followed ... more closely" and then that the difference comes from failed cells.
  Fix: "scored higher". In all 16 briefs where C is higher, A had no accepted plan; this count is worth one sentence.
- **F6. The C-D result rests on few cells, and the papers do not say so.**
  - If one more arm D value (of the 22 above 0) were 0, the raw p would lie between 0.049 and 0.090. With two, 195 of 231 pairs give 0.05 or less.
  - The three briefs where C is lower (P001, P003, P007) are all key readings three semitones above the named tonic, the usual
    relative-major confusion. If such readings counted as met in every arm, the C-D p would be 0.035 (7 up, 1 down).
  - With the second sample C2 in place of C the raw p is 0.055 (8 up, 3 down, 19 equal).
  - These are post hoc. They show that the p is fragile, not that C is better, and must not be used as a result. The patch
    gives only the first and the sign counts.
- **F7. Arm R's median of 1.000 with no model** is in Slot G but not interpreted. A no-model engine reaching the same median means the score
  does not separate well. One sentence is added to Slot I.
- **F9. Slot G says RP-031 "has no significance test by its protocol" and then prints three.** They belong to the paid supplement; say so there.
- **F10. The direction was not in the registration.** The supplement says only "one-sided". "C greater" was ruled at 19:08 EST on 2026-12-09, after stage 1
  had shown which plans were accepted. The papers say "before any adherence value", which is true but incomplete. Two-sided p: 0.0006 and 0.2344; no reading changes.
- **F11. The E57 sentence** omits that arm R falls from 1.000 to 0.500. In the manuscript "this row" and "the recount" point to nothing a reader can see.
- **F12. Report, T4b note:** it says late stops bias the tests against C, but there were no such cells.
- **F13. experiments.md section 6.3** still says arm R "is produced in XC-13".

## 4. Sign counts (post hoc, descriptive, no test)

| Comparison | C higher | C lower | equal | C higher where the other arm had no accepted plan |
|---|---|---|---|---|
| C and A | 16 | 2 | 12 | 16 of 16 |
| C and D | 7 | 3 | 20 | 6 of 7 |
| C and B | 26 | 0 | 4 | 26 of 26 |
| C and D, both with a value (22) | 1 | 3 | 18 | - |

## 5. Already fair, no change

The exploratory label, the order of the arms, arm B's limit, "does not show that the arms are equal", no listening, the key estimate being the
product's own, and the statement that the C-A difference comes from failed cells.

## 6. For the lead

- Rulings §195 and §199 fixed the sentences before scoring. F1, F5 and F4 change fixed wording, so they need a dated ruling. None changes which outcome was chosen.
- Open: whether the relative-major readings are errors of the key estimate or of the plans. The plans were outside this check's reading scope.

## 7. Not checked

- The wire logs, plans, songs and the frozen programs. Costs, call counts, failure codes and truncation counts were compared with tables.md only.
- The bootstrap intervals and the 0.48 were read from the stored frozen output, not recomputed. The 15,982 file hashes were not recomputed.
- Realisation, the ranking scores and the key estimates themselves were taken as stored.
- The rest of the owner packet (spend, entry counts, 736 of 1,064) and the other slots.
- The other files of the paper folder were searched for stale wording, not read in full.
