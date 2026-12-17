# R6 case B: final analysis plan for the blind pairs (RP-377)

Research, 2026-12-16 19:56 EST. Written and hashed **before the owner hands in any answer**. It fixes how the 16 final
pairs are analysed and what may be said about each outcome. It replaces section 4 of r6-protocol.md for case B where the
two differ, and keeps every rule of section 5 there.

Inputs read (text only): r6-protocol.md (sections 0-7), draw-report.md, key-r6/pairs-used.tsv (pair, group, score and
term columns), key-r6/excluded.tsv, builder/score_listening.py, builder/build_listening.py (key-row code and header) and
builder/test/run_test.py, and reframe-mgchart-study2.md sections 32-37 (research-paper worktree). **Not opened:** the
answer key folder (key-r6/key/), the listener's folder (funk/listen-r6/), any WAV. The synthetic check (section 8) used
its own seed (777), not the draw seed, so it does not rebuild the real order or sides.

What this study is: one listener's blind preferences on 16 pairs of 20-30 s excerpts, in one kit and one setup. It is
a check of the metric against that listener only. **It decides, ranks and credits nothing**: no title gains or loses
credit, strict status or a place on any list, and the 0.90 gate is untouched, whatever the answers are.

## 1. The final pairs (fixed)

| Stratum | Pairs | What is compared | Candidate is |
|---|---|---|---|
| S1 qualifiers | P01 001, P02 002, P03 031, P04 060, P05 073, P06 146 (6) | installed V3 against its V2 parent | V3 |
| S2 single-term | P07 091 (motif_recurrence), P10 186 (velocity_range), P13 012, P14 014 (both harmony.chromaticism) (4) | ledger step against O (P07, P10); previous V2 pass against delivered V2 (P13, P14) | the step / delivered V2 |
| S3 controls, type (a) only | P15 008, P16 018, P17 134, P18 174, P19 194, P20 199 (6) | the same MIDI rendered in two REAPER launches | none (no candidate) |
| Dropped before the folder was built | P08 054, P09 004 omitted: silent key; P11 103, P12 063 excluded: setup_match false (excluded.tsv) | | |

Checked from pairs-used.tsv: in all 10 S1 and S2 pairs the candidate has both the higher CHART score and the higher MIDI
score (CHART gains 0.42 to 11.23 points, MIDI gains 0.37 to 9.73). So "candidate preferred" and "higher-scored version
preferred" are the same event here, and `--score chart` and `--score midi` must give identical tables (section 9 confirms
this on synthetic sheets). No type (b) control exists (draw deviation V2), so the plan cannot ask whether a preference
appears where the score sees no difference.

## 2. Order of work after the answers lock

1. The owner hands in sheet.csv. Its sha256 is recorded in research's note **before** the key is opened.
2. The answer key's sha256 is computed and compared with the value research recorded at the build (prefix
   d0a6f7d173afdb38, reframe section 32). A mismatch stops the analysis; it is reported, not worked around.
3. Run, with python -I: `score_listening.py --sheet <sheet> --key <answer_key.tsv> --sheet-sha256 <locked hash>`, once
   with the default CHART score and once with `--score midi`. The two outputs must agree line for line after the first
   line; if not, stop and report.
4. Add by hand, from the key and excluded.tsv, the tables the scorer does not print (section 9 lists them): per-pair
   rows, the omitted/excluded rows, the control position-lean rule C1, the confidence table, the per-term table.
5. Write the report with only the sentences of section 6, filled in. No other inferential statement is added.

Nothing in this plan is changed after the sheet is handed in. A change found necessary later is written as a dated
deviation below the frozen text, with its reason, and both the planned and the changed result are shown.

## 3. Table 0: data check (all 16 pairs)

Counts of A, B, `none` and missing (blank) over the 16 pairs, plus the 4 dropped pairs listed with their reasons. A row
for a pair number not in the key (above 16), or a duplicated pair number, is reported as a sheet error.

Side check: A chosen in a of (a + b) side choices. The scorer prints a sign-test p beside it; it is shown as
description only. If a or b is 3 or fewer of 10 or more side choices, the report says "the owner chose side A (or B)
much more often than the other; position may have shaped some answers".

## 4. Table 1: controls first

Per control: listening pair number, pair id, the letter chosen (A, B, `none`, missing), which of the two renders that
letter was (render 1 = the pairs-used A render, render 2 = B, from the key's A_is), confidence.
Summary: `none` k, A a, B b, missing m.

Two rules, applied before any stratum is shown:

- **C2 (choosing between identical MIDI):** if a + b >= 3 of the 6 controls, the report opens the strata with: "In
  a + b of 6 controls the owner preferred one of two renders of the same MIDI. Preferences in S1 and S2 of this size
  cannot be told apart from render noise (up to 0.4 LU and 0.66 dB peak between control renders before matching; D4),
  window choice or guessing." This is the same threshold as the scorer's WARNING (max(2, ceil(6/2)) = 3).
- **C1 (side by position):** if 5 or 6 of the 6 controls carry the same letter (5 or 6 A, or 5 or 6 B), the report adds:
  "The controls lean to position (side X in N of 6); the S1 and S2 results may reflect which side played first."
  For scale: if every control answer were a coin toss between A and B, 5 or 6 of 6 the same would happen 21.9% of the
  time, so C1 is a warning sign, not a proof of position bias. The scorer does not apply C1 (gap G2).
- If fewer than 3 controls are answered at all, the report says "the controls were mostly not answered; the noise level
  of this listening is unknown", and every stratum sentence carries that phrase.
- Rendering order: a lean toward render 2 (the second REAPER launch) in 5 or 6 of 6 is reported the same way as C1.

The consistent answer for a type (a) control is `none`. A control answered with a side is never counted as a "wrong"
answer and never used to discard a stratum answer.

## 5. Table 2: per stratum (S1 and S2 apart; never pooled)

| Stratum | pairs | candidate preferred | parent preferred | none | missing | dropped (not in the folder) |
|---|---|---|---|---|---|---|
| S1 | 6 | c | p | z | m | 0 |
| S2 | 4 | c | p | z | m | 4 (P08, P09 silent key; P11, P12 setup_match false) |

Coding: +1 candidate, -1 parent, 0 `none`; missing is not coded. `none` and missing never enter a share and are never
split as half preferences.

Tail probability: exact two-sided sign test (binomial, p = 0.5) of c against n = c + p. All values are fixed now:

| n (pairs with a preference) | c = n | c = n - 1 | c = n - 2 | c = n - 3 |
|---|---|---|---|---|
| 6 | 0.031 | 0.219 | 0.688 | 1.000 |
| 5 | 0.0625 (the scorer prints 0.062) | 0.375 | 1.000 | 1.000 |
| 4 | 0.125 | 0.625 | 1.000 | 0.625 |
| 3 | 0.250 | 1.000 | 1.000 | 0.250 |
| 2 | 0.500 | 1.000 | 0.500 | - |
| 1 | 1.000 | 1.000 | - | - |

(The table is symmetric: c = 0 gives the same value as c = n.) The one-sided upper tails, for reference only:
6 of 6 0.016, 5 of 6 0.109, 4 of 4 0.0625, 3 of 4 0.3125.

**Honest statement, printed under the table in every case:** "With one listener, 6 and 4 pairs that were chosen by the
score, one excerpt per pair and no correction for the two strata, these probabilities describe how unusual the split
would be under coin tossing, nothing more. They are not a test of the metric. S2 cannot reach 0.05 even if every answer
favours the candidate (4 of 4: 0.125). S1 reaches 0.031 only at 6 of 6, and even that is an anecdote about this listener
and these excerpts, not evidence that CHART measures what is heard."

No confidence interval, effect size, model, pooled S1 + S2 test or pooling with any other listening is reported.

## 6. Allowed wording, written now

Always in the report, once: "These results do not decide, rank or credit any title, do not change strict status and do
not touch the 0.90 gate. They are one listener's blind preferences on 20-30 s loudness-matched excerpts, in one kit and
one setup."

Words never used about this listening: significant, confirms, validates, proves, shows that the metric works, tracks
sound, sounds better (without "to this listener, in these excerpts"), quality, effect.

Controls (S3):
- All or nearly all `none` (C2 not triggered): "In k of 6 controls (the same MIDI rendered twice) the owner chose no
  preference, and in a + b he chose a side; the listening shows little preference where the MIDI did not change."
- C2 triggered: the sentence of section 4, placed before the strata.
- C1 triggered: the sentence of section 4, placed before the strata.

S1 and S2, filled per stratum (S = stratum name, M = answered pairs with a preference or `none`):
- **All with a preference choose the candidate (c = n, p = 0):** "In c of c pairs with a preference in S, the owner,
  listening blind, preferred the higher-scored version (z no preference, m missing). The exact sign test gives
  two-sided p = [value from section 5], reported for completeness; with this few pairs from one listener it is an
  anecdote and does not show that the score tracks what he hears."
- **Majority candidate, not all (c > p, p >= 1):** "In c of c + p pairs with a preference in S, the owner preferred the
  higher-scored version and in p the lower-scored one (z no preference, m missing). A split like this is what coin
  tossing gives often (two-sided p = [value]); it neither supports nor counts against the score."
- **Even split (c = p):** "In S the owner preferred the higher-scored version in c pairs and the lower-scored one in p
  (z no preference, m missing). There is no lean either way in these pairs."
- **Majority parent (p > c):** "In p of c + p pairs with a preference in S, the owner preferred the lower-scored
  version (z no preference, m missing; two-sided p = [value]). To this listener, in these excerpts, the score's gain did
  not come with a preferred sound. This is a reason to listen to these edits again, not proof that the edits harm the
  music."
- **Mostly `none` (z >= half of the stratum):** "In z of M answered pairs in S the owner chose no preference. The
  excerpts are loudness-matched, so this is consistent with the edits being hard to hear in these windows; the windows
  were not placed at the edit (draw deviation V1), so it does not show that the edits are inaudible."
- **No answers (all missing):** "S was not answered; nothing is reported for it."
- If C1 or C2 fired, every S1 and S2 sentence ends with: "The controls showed [a preference between identical renders /
  a lean to one side], so this result may reflect render noise or position."

Pair notes, added after the stratum sentence when that pair was answered:
- P03 (031): "Both renders had isolated full-scale samples before the excerpt was gained down to -1 dBFS (D3); the answer
  is read with that note."
- P07 (091) and P10 (186): "One window drawn at random between 10% and 90% of the song; the edited notes may not fall in
  it (V1). A `none` or a parent choice here cannot be read as 'the term does not matter'."
- P10 (186): "The gain is 0.42 CHART points, about 7 steps of velocity span on the trumpet lane (one velocity unit =
  0.0606 points, reframe section 36). The just-noticeable velocity difference measured on one piano is 2.7-4.5 steps
  (Slade et al., reframe section 37); whether this span change is audible on this trumpet patch was not measured."
- P13 (012) and P14 (014): "The parent is a previous pass, not a credited parent, and most of the gain is
  harmony.chromaticism (share 0.68-0.69), so this pair is about a whole revision, not a single term."
- S1 as a whole: "S1 compares V3 against V2, a gain of 7.0-8.8 CHART points, not the last steps across 90. By the values
  in pairs-used.tsv every S1 install clears 90 by less than one velocity unit (0.001 to 0.028 points), which reframe
  section 36's rule labels 'at threshold'; the listening says nothing about whether those last steps are audible."

Per-term statements: only in the form "in N of M answered pairs, the owner preferred the version where term T rose",
and only for a term section 7 lists as separable. For every other term the report prints "not separable here".

## 7. Table 3: per term (precomputed from pairs-used.tsv, unchanged threshold |chart_pts| < 0.1)

| Term | S1 sign in P01..P06 | S2 sign in P07, P10, P13, P14 | Separable from the total? |
|---|---|---|---|
| arrangement.role_separation | + + + + + + | . . + + | no: rises with the total in every pair where it moves |
| expression.velocity_range | + + + + + + | . + + + | no (P10 is velocity alone, so there velocity is the total) |
| melody.motif_recurrence | + + + + + + | + . . 0 | no |
| melody.stepwise_ratio | + + + + + + | - . . 0 | only in P07, where it fell while the total rose (one pair: anecdote) |
| harmony.scale_alignment | 0 + + + + 0 | . . 0 0 | no |
| harmony.chromaticism | . . . . . . | . . + + | no |
| rhythm.syncopation | + + + + + + | . . 0 0 | no |
| rhythm.meter_coherence | - - - - - 0 | . . 0 0 | no: falls in every S1 pair where it moves, so it is the mirror of the total |
| CHART total, MIDI score | + in all 6 | + in all 4 | they are the outcome itself |

(+ rose by at least 0.1 points, - fell by at least 0.1, 0 unchanged, . term not in the pair.)
Consequence, fixed now: the per-term agreement table of protocol 4.5 would repeat the stratum counts of Table 2 for every
term. The report prints Table 3 and the sentence "No term can be separated from the total score in these pairs, except
stepwise_ratio in P07 alone." P07's answer may be reported as "in P07 the owner preferred the version where
motif_recurrence rose and stepwise_ratio fell" (or the reverse), as a single anecdote.

## 8. Table 4: confidence, reported separately

The sheet's confidence column (1 low, 2, 3 high, or blank) is an addition to the protocol (draw deviation V6). It is
reported only in its own table: for each stratum and outcome (candidate, parent, none, missing; for controls A, B, none,
missing), the count of answers at confidence 1, 2, 3 and blank. It never weights, filters or re-scores Table 2, no test
is run on it, and no sentence of section 6 depends on it. The scorer's line "confidence 3 only: higher x of y" is shown
only inside Table 4, without any p-value.

## 9. Synthetic check of score_listening.py against this plan

Scratch folder: C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/r377
(synth.py; outputs in work/). The synthetic key has the builder's key columns (pair, pair_id, group, title_id, A_is,
B_is, candidate_side, A/B_chart, A/B_midi_score, same_midi), the 16 pairs and their scores from pairs-used.tsv, and an
order and sides drawn with seed 777. A separate reference written from this plan computed the expected tables.

- Sheet "mixed" (controls 5 A + 1 none; S1 4 candidate, 1 parent, 1 none; S2 2 candidate, 1 parent, 1 missing; a stray
  row for pair 17): the scorer's data line, control summary, C2 warning, S1 and S2 counts and sign tests (S1 4 of 5,
  p = 0.375; S2 2 of 3, p = 1.000) all equal the plan's tables. `--score midi` gives the same output.
- Sheet "clean" (controls all none; S1 6 of 6; S2 4 of 4): equal; S1 p = 0.031, S2 p = 0.125, no warning.
- Refusals work: a preference outside A/B/none/blank, a confidence outside 1-3, and a sheet whose sha256 differs from
  `--sheet-sha256`.

Gaps between the scorer and this plan (the plan's tables are added by hand from the key; the scorer is not changed):
- G1. The scorer does not list the 4 dropped pairs (P08, P09, P11, P12); Table 0 and Table 2 add them from excluded.tsv.
- G2. The scorer does not apply C1 (position lean in the controls) or print which render a control's chosen letter was.
- G3. The scorer prints no per-pair rows for S1 and S2, so the pair notes of section 6 need the key.
- G4. The scorer prints confidence only as "confidence 3 only" for S1/S2 and per control; Table 4 is built by hand.
- G5. The scorer has no per-term table (protocol 4.4-4.6); Table 3 is precomputed above.
- G6. The scorer silently ignores sheet rows for pair numbers not in the key (the stray pair 17 was dropped without a
  message) and, by its code, keeps the last of duplicated rows. Table 0 reports both as sheet errors.
- G7. The scorer checks the sheet's sha256 but not the key's; step 2 of section 2 checks the key by hand.
- G8. The scorer labels outcomes "higher-scored / lower-scored", not "candidate / parent". They are the same event in
  all 10 pairs (section 1), so its counts are used as they are.
- G9. The scorer prints a sign-test p for the overall side check and for each stratum; section 5's honest statement is
  printed beside them, and none is called a finding.
- G10. The listener sheet has no date column (protocol section 3 asked for one). Not a scorer issue; recorded.

## 10. Open, not checked here

- Whether the four drops were made before the folder was built is stated in reframe section 32 but not re-checked here.
- The S1 margins above (0.001-0.028 points, all under one velocity unit) come from pairs-used.tsv and differ from the
  f19 crossing rows in reframe section 36 (0.23 to 3.46 units); they are different rows and are not reconciled here.
- The answer key's full sha256 was not re-read from Music's record; only the prefix in reframe section 32 is cited.
