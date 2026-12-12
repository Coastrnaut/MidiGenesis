# XC-13 fill plan: what fills each blank, and the sentences fixed before any score was seen

Research, 2026-12-12, written from about 15:05 EST. The author has not opened, listed or searched any adherence value, rank,
realised song or other scoring output. The scoring had finished when this was committed, so the order that counts is: this file
and the script are committed first, then the lead opens the scores.

Known when this was written (rulings §182): briefs with a plan are A 13, B 0, C 28 and D 23 of 30, and the costs. So arms A and B
already have an adherence median of 0, and every C - B difference is 0 or more.

Rules for the filler:
1. Pick the sentence by the rule in section 1. Copy it unchanged and fill only the `{}` parts. No adjective is added.
2. Values are rounded as fill-record deviation 001 says: 3 decimals for adherence and shifts, 4 for p ("< 0.0001" below that), 2 for
   the detectable shift. The choice of sentence uses unrounded values.
3. The limits in section 2 are printed for every result, whichever way it goes.
4. The p values and intervals come from the frozen `studio stats` output. `xc13_adherence.py` only checks them.

## 1. Which sentence applies

Use the ITT row of table T4, for each comparison separately, and take the first line that fits.

| Case | Rule |
|---|---|
| not estimable | the frozen output says `estimable: false`, or it is missing for a reason listed in the report |
| C higher | Holm-adjusted p is 0.05 or less (the frozen tool's `rejected: true`) |
| C lower | Holm-adjusted p is above 0.05 and the whole 95% interval of the shift is below 0 |
| no difference shown | everything else |

"C higher" follows the registered test. "C lower" cannot come from that test, because it looks in one direction only, so the rule
uses the registered two-sided interval. That rule is new here and is listed in section 7 for the lead to confirm.

## 2. Limits, printed beside the three comparisons for every result

> These results are exploratory, and the Holm correction does not make them confirmatory. In RP-031 arm C ran after arms A, B and D
> in every block, and the repeat samples C2 and var-A ran last. In R-2 and R-4 the low and high effort cells ran after the medium
> cells. A change at the provider over those hours cannot be told apart from a difference between arms. Arm C's value comes from the
> plan its route kept, so the comparison measures arm C's planning step, not the route with several roles. Each brief has few
> scored attributes: one in 7 briefs, two in 21 and three in 2. A failed cell counts 0, so a difference can come from how many
> plans were accepted as well as from how well the songs follow the brief. Adherence checks the key, mode and metre that the brief names against the song.
> It does not measure musical quality, and nobody listened to the songs for it.

Sentences 2 to 4 are the order text that Slot G already requires (rulings §190).

## 3. The three comparisons: report (after table T4) and manuscript Slot G

`{stats}` is always the same list, in every case:
"Hodges-Lehmann shift {HL}, 95% bootstrap interval {lo} to {hi}; one-sided exact Wilcoxon W+ = {W}, raw p = {p}, Holm-adjusted
p = {p_holm}, m = 3; {n} briefs, of which {zeros} had no difference and were dropped by the test".

### 3.1 C against A (one plan from one call)

- **C higher:** "Counting every brief, adherence was higher for arm C's plans than for arm A's ({stats})."
- **C lower:** "Counting every brief, adherence was lower for arm C's plans than for arm A's: the whole interval is below 0 ({stats}).
  The registered test looks only for higher adherence in arm C, so there is no p value for this direction."
- **No difference shown:** "Counting every brief, the test did not show higher adherence for arm C's plans than for arm A's ({stats}).
  This does not show that the arms are equal. With 30 briefs the test could detect a standardised shift of about {MDE}."
- **Not estimable:** "The comparison of arm C with arm A could not be estimated: {reason}. No estimate is given, and this is not a
  finding of no difference. It stays in the Holm family with p = 1."
- **Always added:** "Arm A had no accepted plan in 17 of 30 briefs and arm C in 2. After the five engine seeds, {fail_A} cells of arm A
  and {fail_C} of arm C count as failed. In the {n_pp} briefs where both arms have a value, the shift was {HL_pp} (95% interval {lo_pp}
  to {hi_pp}; raw p = {p_pp}, a sensitivity row outside the Holm family)."

### 3.2 C against D (the highest ranked of ten plans, designed to match arm C's median cost)

- **C higher:** "Counting every brief, adherence was higher for arm C's plans than for the plan ranked first of ten in arm D ({stats})."
- **C lower:** "Counting every brief, adherence was lower for arm C's plans than for the plan ranked first of ten in arm D: the whole interval is
  below 0 ({stats}). The registered test looks only for higher adherence in arm C, so there is no p value for this direction."
- **No difference shown:** "Counting every brief, the test did not show higher adherence for arm C's plans than for the plan ranked first of
  ten in arm D ({stats}). This does not show that the arms are equal. With 30 briefs the test could detect a standardised shift of about {MDE}."
- **Not estimable:** "The comparison of arm C with arm D could not be estimated: {reason}. No estimate is given, and this is not a
  finding of no difference. It stays in the Holm family with p = 1."
- **Always added:** "The measured median cost per brief was 0.579 USD for arm C and 0.682 USD for arm D, so the match is approximate. Arm C's
  cost includes role comments that are not part of its plan. Arm D had no accepted plan among ten in 7 of 30 briefs and arm C none in 2.
  After the five engine seeds, {fail_D} cells of arm D and {fail_C} of arm C count as failed. In the {n_pp} briefs where both arms
  have a value, the shift was {HL_pp} (95% interval {lo_pp} to {hi_pp}; raw p = {p_pp}, a sensitivity row outside the Holm family)."

### 3.3 C against B (tool loop, at most two tool turns)

- **C higher:** "Counting every brief, adherence was higher for arm C's plans than for arm B ({stats}). Arm B gave no accepted plan in any of
  its 30 cells, because each one stopped at the registered limit of two tool turns. Every arm B value is therefore 0, and the
  result shows only that arm B failed at that limit. It is no evidence against tools in general."
- **C lower:** cannot happen, because every arm B value is 0. If the output shows it, stop: there is an error.
- **No difference shown:** "Counting every brief, the test did not show higher adherence for arm C's plans than for arm B ({stats}), although
  every arm B value is 0: all 30 arm B cells stopped at the registered limit of two tool turns. This means that {k0} of arm C's 30
  values are 0 as well."
- **Not estimable:** "The comparison of arm C with arm B could not be estimated: every value is 0 in both arms. It stays in the Holm family with p = 1."
- **Always added:** "There is no per-protocol row, because arm B has no value (rulings §20.7)."

### 3.4 Added when the test and the interval disagree

- Case "C higher", but the interval includes 0: "The interval includes 0 although the test rejects. The test drops briefs with no
  difference and the interval keeps them. Both are printed as registered."
- Case "C higher", but the per-protocol shift is 0 or below: "Where both arms have a value, arm C's shift was not above 0. The difference
  over all briefs therefore comes from failed cells, not from closer following of the brief."
- Case "no difference shown", but the raw p is 0.05 or less: "The raw p is below 0.05 but the Holm-adjusted p is not. The adjusted value counts."

## 4. Short forms

### 4.1 Manuscript abstract (lines 30-33) and open question (lines 97-100)

They replace "its estimate is not reported in this version" and the block "[post-run, waiting for XC-13 ...]". C against D only.

- **C higher:** "In this exploratory comparison adherence was higher for arm C (shift {HL}, 95% interval {lo} to {hi}, Holm-adjusted p = {p_holm},
  30 briefs). Arm C always ran last, only its planning step is compared, and failed cells count 0."
- **C lower:** "In this exploratory comparison adherence was lower for arm C (shift {HL}, 95% interval {lo} to {hi}; the one-sided test gives no p
  value for this direction; 30 briefs). Arm C always ran last, only its planning step is compared, and failed cells count 0."
- **No difference shown:** "This exploratory comparison did not show higher adherence for arm C (shift {HL}, 95% interval {lo} to {hi}, Holm-adjusted
  p = {p_holm}, 30 briefs), which does not show that the arms are equal. Arm C always ran last, only its planning step is
  compared, and failed cells count 0."
- **Not estimable:** "This exploratory comparison could not be estimated ({reason})."

In the open question add, for every result: "Median cost per brief was 0.579 USD for arm C and 0.682 USD for arm D. This does not answer
the open question."

### 4.2 Owner packet (xc28-owner-disposition-packet.md), one bullet under "Where the experiments ended"

Start, for every result: "First paid study (RP-031, 30 briefs, exploratory). The score is the share of the key, mode and metre named in the
brief that the song has. A failed song counts 0."

| Comparison | C higher | C lower | No difference shown | Not estimable |
|---|---|---|---|---|
| C and A | "The longer route (C) scored higher than one direct call (A)." | "The longer route (C) scored lower than one direct call (A)." | "No higher score could be shown for the longer route (C) than for one direct call (A). They may still differ." | "C and A could not be compared: {reason}." |
| C and D | "C scored higher than picking the best ranked of ten plans (D), at roughly similar cost." | "C scored lower than picking the best ranked of ten plans (D), at roughly similar cost." | "No higher score could be shown for C than for picking the best ranked of ten plans (D), at roughly similar cost. They may still differ." | "C and D could not be compared: {reason}." |
| C and B | "C scored higher than the tool route (B), but only because B failed all 30 times at its limit of two tool turns." | cannot happen | "No higher score could be shown for C than for the tool route (B), although B failed all 30 times at its limit of two tool turns." | "C and B could not be compared: both scored 0 on every brief." |

After each sentence, in brackets: "(shift {HL}, 95% interval {lo} to {hi}, adjusted p {p_holm})".
End, for every result: "C always ran last, so a change at the provider could explain a difference. Only C's plan was compared, not its
role comments. Most briefs name only one or two things that can be scored. This says nothing about how the music sounds, and it changes
no claim grade."

## 5. Where each blank is

Output files are those of `xc13_adherence.py`, in its output folder.

| Place | Blank | Filled from |
|---|---|---|
| rp031-report-v2.md, title and status lines 1-6 | "PARTLY FILLED", "pending" | after all tables are filled: "filled {date} EST", with the output folder's hash-list sha256 |
| T1, row R | 9 cells | `tables.md` T1. Fixed by fill-record deviation 001 R-7, no score needed |
| T2 | parses, compiles, realises, failed | `tables.md` T2 |
| T2b, T4b | none | already filled |
| T3 and its final-song row | 18 + 4 cells | `tables.md` T3 |
| T3, E57 row | no slot yet; a new small table under T3 (rulings §182 item 1) | `tables.md` T3c |
| T3b | all but row B | `tables.md` T3b |
| T4 | 5 rows | `tables.md` T4, from `stats/*.json` (frozen tool); the text of section 3 goes under it |
| T5, T6, T7 | all "pending" cells | `tables.md` T5, T6, T7 |
| T8 | none: the stratum is not part of this release | - |
| manuscript.md lines 30-33 and 97-100 | estimate of C against D | section 4.1 |
| manuscript.md lines 1193-1223, Slot G | the slot | T3, T4 and the cost columns of T1, then sections 3 and 2; the method text stays |
| manuscript.md lines 1472-1477, Slot I | one sentence per step | section 6.6 |
| technical-report.md | it has no Slot G and no blank for this study. Section 9.2a items 14 and 15 stay as they are | add to item 15: "The results are in manuscript Section 6, Slot G, and in `v2/rp031-report-v2.md`." |
| xc28-owner-disposition-packet.md lines 3-5, list "Where the experiments ended", table "Still owed" | the paid study's result; the XC-13 row | section 4.2; the row is removed when the report is filled |

## 6. Minor descriptive rows

Written last; see the dated note at the top of this section when it is filled.

## 7. Needs a ruling

1. **The "C lower" case.** No registered text says when the report may call arm C lower. Section 1 uses the 95% interval of the shift.
   If the lead prefers not to name this case, its results take the "no difference shown" sentence.
