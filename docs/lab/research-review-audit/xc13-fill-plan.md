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

## 7. Needs a ruling

1. **The "C lower" case** (section 1): accepted by the lead, rulings §195.
2. **SD in T6.** No text says whether the per-brief SD divides by n - 1 (3) or by n (4). The script prints both.
3. **T3b, what is counted.** A cell holds five songs. "Cells with no notes or flat pitch classes" can mean at one seed or more, or at
   every seed. The script prints both numbers.
4. **T3b, which verdicts change.** The ruling says "the key verdict", but the E63 rule scores tonic and mode apart. The script sets both
   to not met, because both are read from the same key. Only briefs that name C as their tonic can change.
5. **T2, "compiles".** Step 8 compiles and realises with one command, so there is no separate count. The script counts a plan as
   compiling when at least one seed gives a song.
6. **T6, failed samples.** Not stated for this table. The script counts them 0, as T7 does for the same samples.
7. **Step 10's bootstrap interval of the medians.** The request for this step asks for its parameter files. Fill rule R-5 says the interval
   is not reported. The script writes the files, does not run them and prints nothing from them.

Not a ruling, but needed from the lead: if a plan gave no song at some seed, the script stops and names it. The lead checks the
compile log and lists the song in the `--not-realised` file.

## 8. Self-test, worked by hand

`python -I xc13_adherence.py --selftest` uses the real cell map and made-up scores: arms A, C, C2 and the variance block 1 at every seed; arm D
1 at seeds 1-3 and 0 at seeds 4-5, so 3/5. Arm C's plan for P002 gives a song at 3 of 5 seeds, so that cell fails. Arm B fails in all
30 cells.

| Comparison | Differences | Rank sum | One-sided p |
|---|---|---|---|
| C - A | 17 of +1, 3 of -1, 10 zeros | 20 tied values, rank 10.5 each: W+ = 178.5 | 17 or more of 20 positive: (1 + 20 + 190 + 1140) / 2^20 = 0.001288 |
| C - B | 27 of +1, 3 zeros | W+ = 378 of 378 | 1 / 2^27 = 7.45e-09 |
| C - D | 21 of +0.4 (rank 11), 2 of -0.6 (rank 22.5), 6 of +1 (rank 26.5), 1 zero | W+ = 435 - 45 = 390 | patterns with a negative sum of 45 or less: 7547 + 464 + 1 + 132 = 8144; 8144 / 2^29 = 1.517e-05 |
| C - D per protocol | 21 of +0.4 | W+ = 231 of 231 | 1 / 2^21 = 4.77e-07 |
| C - A per protocol | 10 zeros | none | not estimable |

- **Patterns for C - D**, with a, b, c the number of negatives of rank 11, 22.5 and 26.5. b = c = 0: a up to 4 gives 1 + 21 + 210 + 1330 + 5985 =
  7547. b = 1, c = 0: 2 x (1 + 21 + 210) = 464. b = 2: 1. c = 1, b = 0: 6 x (1 + 21) = 132.
- **Holm (m = 3):** 3 x 7.45e-09 = 2.24e-08; 2 x 1.517e-05 = 3.03e-05; 1 x 0.001288.
- **Shift C - A:** of the 465 pair means, 153 are 1 and the next 170 are 0.5, so the middle one (233rd) is 0.5.
- **Small sample:** 0, 1/3, 1/3, -1/3, 2/3, 1. The zero is dropped, ranks are 2, 2, 2, 4, 5 and W+ = 13. Four of 32 patterns reach 13: p = 0.125.
- **Refusals:** two songs missing without confirmation, a changed file, a missing file, and a missing file also taken off the hash
  list. Each time the script stopped, printed no score and wrote nothing.

Result on 2026-12-12 at 15:13 EST, with the frozen `midigenesis_ws.exe` (sha256 5d935f57...): pass. The program, the hand values and the script's own
values agree.
