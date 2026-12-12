# XC-20 and XC-22: what is still open, and where sources disagree

Date: 2026-12-12 (EST). Covers `docs/lab/paper/manuscript.md` and `technical-report.md` Sections 7 and 7.1 on branch
`research/xc-ms`, updated on `research/xc-ms2` for rulings §180-§184. Rulings = `rulings-2026-12-10.md` in this folder. Closing records =
`docs/lab/paper/v2/closing-records-2026-12-12.md` at 2932ea03a (branch `closeout/records`, not on main yet).

## 1. Waiting

| Place | Waits for |
|---|---|
| Slot E, Holm column | XC-12 (frozen claim table). Research's recompute exists: `xc15-holm-recompute.md` at 85a6ad01b |
| Count of newly backed reasons (six) | XC-12 must match rulings §178 (E03) and §184 (E04); a table that counts E03 is a mismatch |
| Slot G, Slot I, Slot K, the arm C against arm D sentence in Section 1 | XC-13 |
| U and L (truncated role answers per paid line) | XC-13; not computed in any source read |
| Slot L, Section 8.3 item 9 | the owner's listening session and its packet build |
| Section 8.3 item 21, which paid lines ran beside each entry | nobody has written it. The list of inputs seen before is written (`experiments.md` Section 5.6) |
| All reproduction text | XC-19 (Windows), XC-17 (Linux), XC-32 (macOS). None has run; the papers say so |

## 2. Disagreements, all settled on 2026-12-12

No. 1 and 2 by rulings §183: the two cost gaps measure different things, and `experiments.md` Section 6.3 is corrected.
No. 3: the commit of record is 2dcf0545b on the repository's main branch. The table keeps the state before that.

| No. | Value | Source A | Source B | In the manuscript |
|---|---|---|---|---|
| 1 | Cost gap between ledgers | Rulings §62: the shares exceed the key ring by about 12.57 USD (4.20 + 6.40 + 1.97) | Closing records, per-key table, and rulings §175(5): key ledgers are below the wire total by 11.906370, 1.793488, 1.843424 and 4.608128 USD | Both stated, marked open (Section 8.3 item 23; Section 8.2 item 20(j)) |
| 2 | RP-031 brief and cell totals | `paper/experiments.md` Section 6.3 totals line: "36 of 36 briefs" and separate cell counts for stage 1 (28 ok, 50 failed) and stage 2 (170 ok, 340 failed) | `rp031/stage2/b5-ab/cells.jsonl` and `b5-d/cells.jsonl` hold P001-P030, so stage 2 already contains the six stage-1 briefs: 30 briefs, 510 cells. The song index agrees (170 unique files over both stages) | Counted once (30 briefs, 510 cells). Request and cost totals do add up and are unchanged. `experiments.md` needs the correction; not my file |
| 3 | Private results repository | Closing records cite its working tree at a25c2e1b9 | No branch there contains a25c2e1b9; its main is at 25b6248625 | Stated as a limit (Section 8.2 item 20(k)); the custody commit is open |

## 3. Differences settled by a later ruling or item (the later source is used)

| Value | Earlier | Later, used |
|---|---|---|
| Why T2 blocks 7-24 did not run | Manuscript Section 8.3 item 26, earlier text: adding them would follow the result | Owner end (item 66; rulings §175(1)). The earlier reason is named in the text |
| Total spend | Item 66 and the closing-records table: 933.622328 billed, 938.731478 wire | 934.212748 and 939.321898 (rulings §177) |
| P2 scope and cap | Rulings §99: batches 01-02, 60 USD | Item 58: batches 01-03, 75 pairs, 90.00 USD |
| P1 cap | Items 51 and 53: 195.00 USD | Item 64, addendum 6: 200.00 USD |
| Arm R | Item 68: "Arm R never ran", with a not-run reason for research to confirm | Context only, counted nowhere (rulings §177) |
| E15 reason | Operator log lines 19 and 133: "runner timeout" | Bundle could not be written (items 65 and 69) |
| E39 record line | `experiments.md` Section 5.3: "record line owed by the lead" | Recorded in the operator log on 2026-12-12 at 13:29:06 EST |
| What depends on E04 | Rulings §176, last sentence | Rulings §184 (replaces §176 and the E04 part of §178): E04 carries evidence; the count is six |

## 4. Registered against reached (disclosed in the manuscript)

- E49: 80,000 cases registered over four arms; the result file counts 40,010 in three.
- E65: the registration says 23 presets; the result file holds 56.
- E39: 8 contrasts expected; 5 of 17 reached.
- E50: the interval starts at 0.0 although the raw p is 0.0416. The registered falsifier also names "CI includes 0",
  together with a second condition (fix arm not better than hint arm). Both are met; rulings §181 governs the wording.

## 5. C13-R1 narrowing (rulings §178 follow-up, question of grade C or D)

The registered consequence of E59 is: "it is removed from quality wording in the paper" (`experiments-r6.md`, E59, "if
contrary"). Before this work the manuscript did not state it. It is now stated in Section 6.2 under Slot E ("Narrowing
after E59"), in Section 7.2 ("RC1 narrowing") and in Section 9 item 7. The grade is C (rulings §183) and is set in technical
report Section 7.2.

## 6. Other

Items 67 to 69 are on `closeout/records` only, so Table 11 cites them from there until they reach main.
E59's guard check was not computed, so the narrowing is the application of a registered rule, not a direction reading.
E64's 39 metrics and E41's eight relations are named in the papers; their metric cards have not been marked.
