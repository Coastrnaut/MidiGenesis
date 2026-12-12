# XC-25: REV-17 rerun on the filled papers

2026-12-12 (EST). Texts read: `docs/lab/paper/manuscript.md` (MS) and `docs/lab/paper/technical-report.md` (TR) at
02cb160f8. Line numbers are from that commit. The papers were not edited. Wording fixes are in
[xc25-patches.tsv](xc25-patches.tsv): 29 patches, each old text found exactly once. In that file `\n` stands for a line
break. Slots G, I, K and L and the U and L counts are blank on purpose and were skipped.

**Counts: 0 blockers, 3 majors, 15 minors.**

## 1. Findings

### Major

| # | Place | Problem | Proposed fix |
|---|---|---|---|
| A1 | MS 591-594, 1274, 2057-2059; TR 2224, 2250 | The papers give the reproduction order as Windows, Linux, macOS, "in the same order". On 2026-12-12 at about 14:25 EST the owner put Linux first (deviation item 70 on main; rulings §185). TR also calls the Linux command file "draft rev 2, not frozen"; §191 froze revision 3 at c55498165. | Patches for all six places. The sentence "None has run" must be checked on the day the patches go in. Also outside this brief: `paper/experiments.md` 299 and 703-704 give the old order. When the Linux results are reported, also give §188's limits: E01's primary cannot be reproduced on Linux, and A-L3 covers 35 entries. |
| A2 | MS 581, 625-628, 1303, 1801-1806; TR 698-701 | The deviation record stops early. Main's `deviations.md` has 72 items. MS stops at 69 and says 67-69 are "not yet on the main branch", which is no longer true. TR says the file has 54. Missing: 70 (order), 71 (E44: 481 calls, not 491), 72 (Benjamini-Hochberg, not Holm, for secondary results). Table 11 is meant to hold one row per item. | Patches add three rows and update the ranges. |
| A3 | TR 1568, 1700-1727 | The grade record is incomplete. Frozen rules W-2 and L-2 set the conceded flag on **every** reason that a contrary entry lists. TR applies this only to the families of the 17 contrasts. By the worksheet merged into TR, six more reasons would go from A to B: C01-R2 (E49), C02-R4 and C13-R2 (E59), C13-R4 (E64), C15-R4 and C20-R2 (E41). C03-R1, C03-R4 and C20-R3 are listed too, but are already B. By the same worksheet no claim grade moves because of these six. MS 1080-1083 narrows the wording of C01-R2 and C20-R2 only. | **Needs a ruling** (grades). Either add the six rows, or say in TR 7.2 that reasons outside the 17 families are not graded there. |

### Minor

| # | Place | Problem | Proposed fix |
|---|---|---|---|
| B1 | MS 1000; TR 1564 | The rulings file is cited at c91524be5, which holds §1-§190. Text citing §192 needs a later commit. | Patch: 02cb160f8, §1-§193. Between the two commits text was only added. |
| B2 | MS 1601; TR 2131-2137 | "10 links without any review" is now 7, and RoCo and AGDebugger do have a verdict ("partial", rulings §192). | Patches. `validation-report.md` itself still says 10 until it is regenerated. |
| B3 | TR 199-200, 620; MS 1572-1573 | "We have no false-refusal measure" contradicts RC1 entry E06 (0 of 300; MS 1118, 1447). | Patches limit the sentence to X4 and name E06's narrow case. |
| B4 | MS 1384 | "Overlaps MIDI cannot hold" is the wording REV-17 rejected (rows 84 and 105). | Patch. |
| B5 | MS 487 | "The other offline entries ran beside paid lines" is too broad. `xc23-24-checks.md` finds no paid lane beside E13-r2, E34-r2, E39-r3 and E57-r2. MS 1811 says 38 of 50 run lines. | Patch: "Most of the other". |
| B6 | MS 1829-1830 | About 6.40 USD is "still unexplained" and 1.97 USD is "not explained in this text". A reader cannot tell whether an explanation exists. | Patch says both are unexplained. No number changes. If an explanation of the 1.97 exists, name it instead. |
| B7 | TR 1470-1471 | "Every number in Section 7.1 comes from the entry's result.json" is not true for recomputed values, such as E50's 0.036 [0.0, 0.084] and the resampled E04 intervals. | Patch. |
| B8 | TR 19 | "Tables T1-T15", but Table T16 and Tables 7.2a and 7.2b exist. | Patch. |
| B9 | TR glossary, REV-N | The review is dated 2026-12-07, not 2026-12-09. | Patch. |
| B10 | TR 1568-1570 | "The manuscript's main text carries neither" outcome categories nor grades. But the MS abstract says "18 are recorded as support" (the wording fixed in §189). | Patch. |
| B11 | MS 1106; TR 1635 | The claim and family tables' "permanent path will follow". The reader gets a hash but no file. | Fill in the path once the files are stored. |
| B12 | MS 1612-1614 | The owner's listening session "has not run (as of 2026-12-10 evening)", two days before the experiments ended. | Confirm the state and update the date. Not patched, because I could not confirm it. |
| B13 | TR glossary | "R6-242 is the claim-table item, built as MG-821". The claim table came out of the MG-820 step (rulings §188, §193); MG-821 made the rendered tables. | Open: the mapping is defined in an engineering file I did not open. The lead should confirm it. |
| B14 | MS 1126; TR 1518 | E47: "213 of 283 pairs" beside "24 songs x 12 pairs" (288). Neither paper says what happened to the other 5. | Add the reason from E47's result file. |
| B15 | MS 487-626, 985-1046, 1801-1850 | Hard to follow for an outside reader: key numbers, lane names and driver details ("row 74", "send floor", "lane-process check") appear in the main text. | Move the item-by-item summary of later lines to TR and keep a short paragraph. This is an editorial choice, so it is not patched. |

No place was found that breaks rulings §181, §184, §186, §188 or §189. Exceptions: §190 in B7, §191 in A1 and §192 in B2. §193's three extra rows belong in the claim-table notes, which are not in the two folders I searched, so
they are not checked.

## 2. REV-17 findings, one by one

Rows are the line numbers of `rev17-findings.csv` (2-151, 150 findings).

| Rows | Subject | State | Evidence |
|---|---|---|---|
| 2-13 (12) | Counted-link facts and locators | resolved | All edits are in the claim files. Row 8 was replaced later by "2018-2023 studies". |
| 14-47 (34) | Contrary-entry facts and locators | resolved | All edits are in place, checked field by field. Rows 30, 31 and 47 were replaced by the later source checks (SCoRe, Tan, Angermeir). |
| 48 | Okuda and Jo Zenodo id | resolved | MS 2193 gives concept DOI 10.5281/zenodo.8329764 and the version read, 8329765, with both authors. Local sources settle it: `SOURCES.md` 975, `rev17-doi-check.md` and `rev17-leftovers.md` (c). No web used. |
| 49-68 (20) | Test and reporting requests, C01-C20 | no longer applies to RC1 | Moved to the new study (`rev18-reconciliation.md` section 6). The requests stay unanswered there. |
| 69-83, 85-96 (27) | Claim-level dispositions and wording | resolved | Wording is recorded per claim in `rev18-reconciliation.md` section 6. The RC1 parts are now in MS 6.2 and TR 7: C04 (E47), C06 (E29), C13 (E59), C16 (E03), C18 (E31). C10's part (E15) is not run and is reported so. |
| 84, 105 | "MIDI cannot represent" | **open in one place** | Fixed at MS 723 and TR 992. MS 1384 has a new variant (B4, patched). |
| 97-104, 106-110 (13) | Title, narrative, matrix, figures, X2-X7 | resolved | Title and abstract reframed. Table 1 and Figures 1-2 exist. X2, X3, X6 and X7 limits are in MS 5 and 8. Row 99's request for a pre-LLM search has no separate record that I found, so that part is **open**. |
| 111-116 (6) | Freeze gate questions | resolved | `rev18-reconciliation.md` section 8.1. |
| 117-134 (18) | Threats per entry | resolved | Each entry now has an outcome, n and limit in MS Slots D-H and TR Table T16. E15, E26, E32, E43, E44, E52 and E63 are reported as not run. |
| 135 | Limits of the frozen v2 rules | **open in part** | TR 7.2 states them, but see A3. |
| 136-146 (11) | Missing REV records | resolved, except REV-13 | `b76/r19-36-rev-closeout.md` gives each REV item a disposition. REV-13's reproduction has not run and is still owed. |
| 147 | Tally of 106 objections (85, 17, 4) | **open** | No list per objection was found. Say that only counts per claim exist. |
| 148 | 113 or 114 narrowings | resolved | `rev17-narrowing-count.md`: 113. |
| 149 | Two REV-05 edits overwritten | **open** (record only) | No note of the replacement was found. No effect on the papers. |
| 150, 151 | Two different Yang et al. 2026 | resolved | Now 2026a and 2026b (TR 168, 605, 2317; MS 2231-2232). |

- **Later checks.** The 11 fixes of `rev17-delta-check.md` are in place; number 8 was replaced by Slot A.
- **REV18 item 2.1-e** (the final audit's older counts). **Open.** They were not regenerated. MS 1558 says so. Those
  counts (for example 88 entries and 366 of 460 links) sit in `paper/reviews.md`, not in either paper. See section 5.

## 3. Numbers against the MG-821 files

All five files in `run-20261212T143352/mg821-output` were compared with both papers. All 42 outcomes agree. So do
E64's list of 39 metrics and every estimate, interval, MDE and p value that the files and the papers both give, after
rounding, with these exceptions:

| Entry | Files | Papers | Assessment |
|---|---|---|---|
| E50 | 0.036 [0.000, 0.107] | 0.036 [0.0, 0.084], with the recorded interval beside it | **The one mismatch.** Intended: rulings §190. The recorded interval belongs to the mean over items. |
| E04 | 1.000 [1.000, 1.000], MDE 0.000, p < 0.001 | 670 of 670; 0.997 [0.990, 1.0] with refusals as misses; "no useful MDE"; p as a limit value | Different quantity, stated as such. The recorded interval is not printed. |
| E39 | one value, 1.000 | 1.0, 1.0 and 0.667 per contrast | The papers give more detail. The file's single value hides E50's 0.667. |
| E29 | 0.000 [0.000, 0.000], MDE 0.547 | "not estimable", no estimate | The papers are right to leave it out: 0 of 24 briefs differed. |
| E17 | MDE 0.550 | "no useful MDE (registered d 0.55 ...)" | Agrees, with a caveat. |
| E49 | estimate 1.000 | not printed; counts given instead | No conflict. |

**Paper numbers of this kind that the files do not cover.** They need another source, which the papers name by result
file or ruling:

- intervals: E09 (0.989 to 0.999), E42 (0.929 to 1.0), E59 random notes (0.869 [0.740, 0.975]);
- E02's mean 0.417; E03's values for density, energy, velocity and swing; E04's false positives and ROC AUC;
- exact p values behind "< 0.001" (E02-E06, E08, E47), E08's 595-history subset, and E50's exact sign tests and second line;
- Holm values across all 17 tests, which come from MG-820's files and the recompute;
- counts inside entries: E01's 66 of 150, E05's 471 texts, E41's 8 and 73, E42's 67 of 240, E47's 213 and 163 of 283,
  E48's 377 of 709, E49's 4 sentences, E64's 29, E65's 87 of 1,368;
- E32's re-analysis (item 46), and all paid-line counts and spend totals.

## 4. Filled slots: denominator and source

| Slot | Denominator | Source | Gap |
|---|---|---|---|
| A | yes: 42, 39, 35, 25, 18 and 1,064 | points to Slots C-H | The abstract names no file; acceptable, since Slot C-H rows do. |
| B | yes | operator logs (MS 497-499) | none |
| C | yes, per line | cell files, song index, `experiments.md` (MS 1044-1045) | none |
| D | yes, per row | result hash per row | none |
| E | yes, per row | result hash per row | E47: 283 against 288 (B14). E43 and E63 have no hash, because they were not run. |
| F | yes: 14 missing files per entry | three result hashes | none |
| H | yes: 17 of 42 | item, ruling or hash per row | E15 and E26 have no result file; the text says so. |
| J | yes, where a count is given | mostly by pointing to rulings, items and other slots | No result lacks a source, but a reader has to follow a second link. |

## 5. For your ruling

1. **A3:** do the six further reasons go from A to B in the grade record, or is the record limited to the 17 contrasts?
2. **2.1-e:** is the sentence at MS 1558 enough to close it, or must the final audit's counts be regenerated?
3. **B2:** the patches print 7 from §192 while the generated report still says 10. Is it fine to print both?
4. **B6:** is there an explanation for the 1.97 USD?

## 6. What was not checked

- Two early searches in this task ran without the path exclusions (one over `docs/lab`, one over this folder), before
  the rule was read. They printed file names and matching lines only, and I did not go back to check them.
- No cited work was opened again, and no web or index query was made. The REV-17 source facts rest on the earlier checks.
- No result file, wire log or song was opened. Numbers were compared between the papers, the MG-821 files and the
  audit notes; nothing was recomputed beyond sums and ratios. Table T16's result hashes match `experiments.md`.
- TR's merged appendices (from line 2333: the MG-621 note, the baseline inventory and the regrade worksheet) were only
  sampled, plus a search of the worksheet for A3. They are older texts copied in unchanged.
- Code locations cited in the papers were not opened.
- Slots G, I, K and L, the U and L counts, and any reproduction outcome.
