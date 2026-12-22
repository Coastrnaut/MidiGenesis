# MG-2420 AC-3: does a rhythm reading separate each part from the combined pattern? (protocol)

**Status: FROZEN by the research lead, 2026-12-22 (EST).** All seven recommendations in section 11 are accepted. The one
Layer B run still waits for research's check of the build (section 7). AC-1 and AC-2 are not covered.

## 1. What AC-3 asks, and how sure we are
The ledger text is too short to act on alone. In full:

> AC-3: separate track rhythm combined pattern @ rhythm-metric [extension].

It names no metric, input or pass rule. The idea it came from (CX013-0031, written about the `rhythm.diversity` card;
`eng-crosswalk-keyed.tsv:3033` at 201f05e57) says more:

> Contrast several individually steady parts with varied combined pattern; distinguish per-track rhythmic invention vs orchestration.

The same row gives the expected output as "per-track and combined values shown". This protocol therefore reads AC-3 as:
**show one rhythm-variety value per part and one for all parts together, and test that they are two different
readings.** That is research's interpretation, confirmed by the
research lead, not ledger text (choice 1).

**Why it matters.** `rhythm.diversity` measures the gaps inside each track, then puts all tracks' gaps into one pool
(`src/analysis/analysis.cpp:423-428` on main). It never looks at the pattern the parts make together. It also mixes up
two things: a part in eighths, one in quarters and one in half notes are all perfectly steady, yet the pool holds three
gap sizes and the value rises (0.43 in a scratch calculation of the formula).

## 2. Question
Do a per-part reading (T) and a combined reading (C) of rhythm variety each respond to the thing they are named after,
ignore the other thing, and say something the existing metrics do not already say? "Valid" here means only that, never
"better music" (section 9).

## 3. The readings
Both use the existing sixteenth grid, declared swing and rounding of the `rhythm.ext` family, applied **before** gaps
are taken. A **part** is one track as imported (one track and channel); a drum track is one part. Several notes on one
grid position count as one onset.

- **Gap variety V(onsets).** List the gaps between consecutive onsets in sixteenths, capped at 16. Let k be the number
  of different gap sizes and H the entropy of their counts in bits. V = H / log2(k) x min(1, k / 6), and 0 when k = 1.
  This is the shape of `rhythm.diversity`, kept so that only the scope changes.
- **T, per part.** V of each part with at least 8 onsets. Report every part's value; the song value is their plain mean.
  Unknown when fewer than 2 parts qualify.
- **C, combined.** V of the merged onsets of **all** parts. Unknown under the same condition as T.

**Compared with** (existing metrics, read only, unchanged): `rhythm.diversity` because it is the pooled reading AC-3
criticises; `groove.complementary_coverage`, `groove.onset_collision_density` and `rhythm.onset_entropy` because they
already read parts together; and **fill**, the share of grid positions between the first and last onset that hold an
onset, because C may turn out to be only a density reading. No other rhythm metric is tested: AC-3 names one split, and
each extra metric would cost statistical power.

**Wall around CHART.** T and C appear only in this study's report. They are not catalogue metrics, not in any rules
file, composite, critique, ranking, prompt or edit target. The four existing readings keep their ids, code and values;
some are read by CHART lock r2. Any later catalogue metric is a new id under its own MG feature.

## 4. Inputs
**Layer A: plants (synthetic, no song).** Each plant is made for seeds 1 to 20, in 8, 16 and 24 bars of 4/4.

| Plant | Parts | Expected T | Expected C |
|---|---|---|---|
| A1 steady, steady together | two parts in eighths, same positions | 0 | 0 |
| A2 steady, varied together | one part every 3 sixteenths, one every 4 | 0 | at least 0.3 |
| A3 varied, steady together | a run of eighths, each given at random to one of two parts | at least 0.3 | 0 |
| A4 varied, varied together | two parts with random gaps from {1, 2, 3, 4, 6} | at least 0.3 | at least 0.3 |
| A5 steady at different speeds | eighths, quarters and half notes, all from bar 1 | 0 | 0 (`rhythm.diversity` above 0.3) |

Only A3 and A4 depend on the seed. The 0.3 limits were set after a scratch calculation of these plants, whose lowest
values over the 20 seeds and three lengths were A2 C 0.50, A3 T 0.59, A4 T 0.73 and A4 C 0.52.

**Layer A also checks what must not change** (difference at most 1e-9), on A2, A3 and A4:
- T and C: transpose, tempo change, velocity x 0.82, track order, a shift of all parts by whole bars, and random timing
  offsets smaller than half a grid step (none before the start);
- C only: copying a part to a new track; splitting a part's onsets over two tracks.

**Layer B: existing songs.** The 195 built songs of the Factory-200 dev run: 100 funk and 95 industrial metal.
- **List rule:** every row under `new` in `MidiGenesis-tmp/research-r/f200-compare/songs.json` (sha256
  `011db8f14502f212c717338021e68e1b3a52680c0f7a4df283b90fecbf9ef047`)
  whose `mid` is not null. Industrial 041, 042, 043, 053 and 086 were never built and are reported as missing. Songs
  held by the factory's checks stay in. No song is dropped for its values.
- **List hash:** the lines `genre<TAB>id<TAB>file sha256<LF>`, sorted, have sha256
  `11a741271bd6205b614ecf976a21c2d286b76965189713d27c97e77c95b48b17`. All 195 files matched on 2026-12-22.
- **Why these:** first replies, no score was a target when they were made, all failures are known, and each has at least
  10 lanes. Research has seen their CHART and structure numbers, but has not computed T or C on them.
- **Not used:** any holdout or sealed input; the v1 titles and their edits (score-aware editing); the Lakh files (the
  owner's permission covers CHART statistics, and this is another use); new or paid generations.

**Edits used in Layer B.** They act on grid onsets inside the study tool. No song file is written.
- **Hand-off (for T).** Take the two qualifying parts with the most onsets (ties: lower track number). Each onset that
  only one of them plays goes to either part with equal chance. The merged pattern is exactly the same afterwards.
- **Offset (for C).** Move the part with the most onsets 3 sixteenths later. Its own gaps are exactly the same
  afterwards.
- **Seed:** the first 8 bytes of sha256(song sha256 + ":mg2420"), one draw per song.

## 5. Claims, and what counts for and against
Layer A shows only that the program does what section 3 says. Its results are true by construction, so a pass is a
**precondition, not evidence of validity**. The evidence is Layer B, where each claim can fail:

| Claim | Measured per genre | Could fail because |
|---|---|---|
| K1 T responds | share of songs where hand-off raises T by more than 1e-9 | the parts are already as varied as the scale allows |
| K2 C responds | share of songs where offset moves C by at least 0.02, either way | with 10 or more parts, the merged pattern may already be full |
| K3 T and C differ | Spearman rho between T and C | busy songs may raise or lower both |
| K4 T adds to the old value | rho between T and `rhythm.diversity` | the pool may already follow the per-part mean |
| K5 C adds to the old values | rho between C and the four existing readings and fill, one at a time | C may only measure fill |

K2 has no expected direction: moving a part can fill gaps evenly or break them up. The direction is reported.

**For K1 and K2** (unchanged or unknown-after-edit songs count against the claim):
- **For:** share at least 70% and one-sided sign test against one half significant after correction (section 6).
- **Against:** the whole 95% Clopper-Pearson interval lies below 70%.
- **Undetermined:** anything else.

**For K3 to K5** (redundant means |rho| of 0.8 or more, the limit the MG-718 toolkit already uses):
- **For:** the test that |rho| is below 0.8 is significant after correction.
- **Against:** the whole 95% interval of |rho| lies at or above 0.8.
- **Undetermined:** anything else, including a constant reading.

A claim is **for** only when it is for in both genres, and **against** when it is against in either. K5 is for only when
all five comparisons are. Final wording:
- **T supported as a separate reading:** Layer A passes and K1, K3 and K4 are for.
- **C supported as a separate reading:** Layer A passes and K2, K3 and K5 are for.
- **One claim against:** "not supported", naming the claim. **Otherwise:** "undetermined". Neither is softened.

If K4 or K5 fails, the report may still show both values, but must not call that value new information.

## 6. Statistics
- **Unit:** the song. Parts and seeds inside a song are never counted as extra cases.
- **Genres are never pooled.** Each claim's p is the larger of its two genre p values (for K5, the largest of ten). This
  needs no further correction inside a claim, because all of its parts must hold.
- **Holm** correction over the five claims, one-sided, overall level 0.05. A claim that could not run counts as p = 1.
- **rho test:** Fisher z with standard error sqrt((1 + rho^2 / 2) / (n - 3)), on |rho| against 0.8. The 95% interval is
  a song bootstrap (2,000 draws, seed 20261222). If the test says "for" but the interval reaches 0.8, the result is
  undetermined.
- **Unknown values** leave the rho tests and are counted in the report.
- **Reported without a verdict:** the share of songs where `rhythm.diversity` is at least 0.1 above the highest part's V
  (variety that no single part has); rho of T and C with parts, bars and notes per bar; all values without drum tracks;
  and the MG-287 gaming probe for T and C on the same six calibration-split pieces, 40 proposals.

**Is the sample large enough?** The list is fixed, so this is what 95 songs per genre can detect. Calculated for the
strictest Holm step (0.01) and the smaller genre:

| True state | Chance of "for" in one genre | In both genres (if independent) |
|---|---|---|
| share 80% (K1, K2) | 0.99 | 0.98 |
| share 75% | 0.87 | about 0.77 |
| rho 0.50 (K3, K4) | 0.99 | 0.99 |
| rho 0.60 | 0.90 | 0.80 |
| rho 0.70 | 0.37 | 0.14 |

So the study can confirm clear effects only. K5 has less power than shown, because five comparisons must all pass. Songs
may not be added later to reach a verdict.

## 7. Order and freezing
Section 11 is settled and this file is frozen. Engineering's build passes Layer A and the planted failures. Research
checks the binary and song hashes and allows **one** Layer B run, with a repeat that must be byte-identical. Research
writes the result, including failures.

Any later change to a formula, limit, edit or list is a new dated version. If it is made after Layer B values were seen,
its result on these songs is exploratory only.

## 8. Stop conditions
- Any Layer A plant or no-change check fails: stop, no Layer B. Fixing a bug against section 3 is allowed; changing
  section 3 needs a new version.
- A song is missing or its hash differs, or the repeat run differs: stop, no result.
- Any catalogue metric value, lock r2 file or F200 funk CHART score changes by one byte: stop, the change is not merged.
- In a genre, a reading is unknown in more than 25% of songs: that reading's claims are "not run" there.
- In a genre, fill is 0.95 or more in more than 25% of songs: the report says first that C has little room to vary
  there. The claims still run and keep their verdicts.
- The run would need a paid call, a holdout path or a person's rating: stop.

## 9. What this study cannot show
- **Nothing about listeners.** There is no participant study. The owner's informal listening is never evidence. No value
  here is a quality, groove or creativity score.
- **Not the whole idea.** "Invention" and "orchestration" are musical judgements. T and C read onset timing only: no
  pitch, accent, note length, instrument or intent. A varied part can be random, as A3 shows on purpose.
- **C is 0 when the merged pattern fills every position**, even if accents or colours change all the time.
- **Two genres from one factory.** Songs from one generator are alike, so the real certainty is lower than the intervals
  suggest. Nothing is shown for human music, other genres or irregular metres.
- **No verdict on the old metrics.** A finding about `rhythm.diversity` is a limit to note, not a reason to change lock
  r2.

## 10. What engineering must supply
1. T, C, per-part V and fill as study-only code in Qt-free C++, exactly as in section 3, not in the catalogue.
2. The five plants, the no-change checks and the two edits, with the seeds given.
3. A command that reads the list, checks every hash before scoring, refuses any other path, and writes one JSON report.
   It uses no network and writes no song.
4. **Per song in the report:** genre, id, sha256, each part's name, role, onset count and V, then T, C, fill and the
   four existing readings before editing; T and C after each edit; unknown reasons; parts, bars and notes per bar.
5. **Per claim:** n, unknown count, share or rho, interval, raw p, Holm p and verdict per genre. Statistics reuse the
   existing paired-statistics and validity code; Clopper-Pearson, the rho test and any other missing piece get
   hand-computed test cases.
6. A **new report file**. The passed MG-287 report and `validity_tool check` stay byte-identical.
7. Test `backlog.r8_147.ac03` on plants only, with these planted failures caught: the pooled value returned for both
   readings; gaps taken before rounding to the grid; C leaving out one part; the C edit changing the part's own gaps.
8. Proof that the F200 funk songs re-score byte-identically with the lock r2 rules, and the build's commit and sha256.
9. The report header: "diagnostic, not quality; no human rating exists; not used by CHART".

Until research allows the run, nobody computes T or C on any of the 195 songs, not even in a test or demo.

## 11. Choices, all settled as recommended (2026-12-22)
1. **Is section 1's reading of AC-3 right?** Recommend yes; it is the only source text. The research lead confirms.
2. **Drum track: one part, or one per drum key?** Recommend one, as stored, with the no-drums values beside it.
3. **Song value of T: mean, median or highest part?** Recommend the mean; the highest grows with the number of parts.
4. **Layer B songs: F200, the 36 built-in pieces, or both?** Recommend F200 only. The built-in pieces are a few
   templates with 3 or 4 parts, too alike to count as separate cases, and some carry a held-out label.
5. **70% share and 0.02 change?** Recommend both. They come from MG-287 (its pass rule and its smallest counted change),
   so they were not chosen for this data.
6. **Catalogue metrics now or later?** Recommend later, and only for a reading that is supported.
7. **Start.** The ledger marks MG-2420 "owner-start". Recommend that the lead records the start first.
