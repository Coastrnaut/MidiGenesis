# Q9 cases v4 draft: loops, varied arch, similar-rhythm negatives, boundary alerts (RP-373)

Draft for research, 2026-12-24 (EST), brief R216. Doc-only. Nothing was built, run, sent or spent, and no screen,
oracle, script or binary computed any value below. Every expected value was worked by hand from the written rule
`q9-rule-v3.md` (sha256 of its LF bytes 473dfbe7a8e62ef2..., equal to the hash in `q9-v3-changes.md`).
**This file is outside the locked study.** `q9-rule-v3.md` and `q9-cases-v3.md` stay hash-locked by design v7.1 and are
not edited. Their case ids C01-C52 and L01-L14 are unchanged. The new cases use ids Q9-V01..Q9-V20 (lead ruling in
brief R216: a v4 outside the locked study is allowed). Sources: RP-373 findings c293-c296, the RP-245 outcomes lines 7-10
and `specs/rp-245-memorisation-copy-licence/status.md` (research/paper worktree at c9ebeff2b).

## Conventions (all cases)

- PPQ 96. Events are written as `q:pitch`, where q is the sixteenth-grid step (tick = 24 q, so §3.2 quantisation
  leaves q unchanged). Chords are written as `q:{pitches}`. Velocity 96. Each note lasts until the next onset
  (velocity and duration are ignored, §3.4). Single-note events have an empty `below`, so at offset 0 a near
  comparison always matches.
- Each case has one song track and **one R track** (the R named in the row, alone in R). If the tracks are added to a
  shared R, the v3 builder check applies: no maximal run of length >= 8 between the song and any other R track.
- 9a = 1 and 9b = 1 in every V case (the song is built from the brief, there is no leftover note, and no R or R_inj
  content is in any request or tool result). So **Q9 primary = 9c** and **Q9 fallback = 1** in every row.
- **Notation.** Song event j is paired with R event j + d on diagonal d. `I(j)` = top(j) - top(j-1), the interval into
  event j. "Filtered in" = passes every §5 test. For each run the row gives the §5 result, because c296 asks for it.
- **Union and occurrences are reported separately** (c293). "Occ" lists every filtered-in maximal run of length >= 8
  (song event ranges, with the diagonal). "Union" is the §6 coverage count.
- **Original events** (where a row says "originals") use IOIs of 5-7 grid steps. Every R track here has IOIs of at
  most 4 (or 16 for RCP), so an original event mismatches at every offset >= 1 and adds at most one event to a run.

### Rule lines used (quoted from `q9-rule-v3.md`)

- R4a (§4): "Offset 0 (the first event of the run): compare P (exact) or below (near) only."
- R4b (§4): "Offset j >= 1: exact compares P and IOI_in; near compares (top(s+j) - top(s+j-1)), below and IOI_in."
- R4c (§4): "Near run: every window of 12 consecutive events inside the run holds at most one mismatch"
- R5p (§5): "not periodic, where periodic means some p with 1 <= p <= L - 1 (L = the run's length in events, s its first
  event) such that event i equals event i+p for every i with both i and i+p in the run, comparing P for every such i
  and IOI_in for i > s only ..., and the span q(s+p) - q(s) <= 16 grid steps (one 4/4 bar);"
- R5o (§5): "at least 4 distinct pitch classes; at least 3 distinct values of top(i) - top(i-1) inside the run; not
  monotone stepwise ...; not a single repeated pitch; ... pitch-class union not contained in one major or minor triad."
- R6e / R6n / R6c (§6): "a filtered-in exact run of length >= k_e = 16;" / "a filtered-in near run of length >= k_n = 24;"
  / "coverage: the union of the track's event indices that lie inside filtered-in runs (exact or near) of length >= 8
  covers >= 50% of the track's events."
- R6s (§6): "a track with 8-15 events can fail only by coverage."
- R6h (§6): "Chord-symbol or root-progression equality never fails; a harmony track fails only through equal pitch sets
  and IOIs."

A run of length 8 has 7 compared intervals (offsets 1-7) and may hold one mismatch (R4c), so it needs at least 6
matching intervals among 7 consecutive aligned pairs. An exact run of length >= 8 is also a near run of the same
length on the same diagonal. Both facts are used below to rule out runs.

## R tracks

| Name | Events |
|---|---|
| Cell A | pitches a1..a8 = 60 64 67 65 62 69 67 64, at in-cell steps 0, 2, ..., 14 (I inside the cell: +4 +3 -2 -3 +7 -2 -3; from a8 to the next a1: -4) |
| LP16xN | event 8k+j (k = 0..N-1, j = 1..8) at q = 16k + 2(j-1), pitch a_j. Every IOI is 2. The cell spans 16 steps |
| LP17xN | as LP16xN with q = 17k + 2(j-1). The IOI into each cell's first event (k >= 1) is 3. The cell spans 17 steps |
| ARCH8 | 0:72 2:76 4:79 6:83 8:81 10:77 12:74 14:72 (C5 E5 G5 B5 A5 F5 D5 C5) |
| ARCH8-B | as ARCH8 with the last event 14:71 |
| ARCH8-W | ARCH8 pitches at q = 0, 4, 8, ..., 28 |
| CELL4x2 | 0:72 2:76 4:79 6:74 8:72 10:76 12:79 14:74 |
| SIX16 | q = 0..15 (one bar of sixteenths), pitches 72 74 76 79 81 79 77 76 74 71 69 71 74 77 76 72 |
| SIX16-B | as SIX16 with the last event 15:74 |
| RM | q = 0, 2, ..., 30, pitches 67 69 71 72 71 69 67 64 65 67 69 67 65 64 62 60. I(2..16) = +2 +2 +1 -1 -2 -2 -3 +1 +2 +2 -2 -2 -1 -2 -2; no 0 |
| RCP | 24 block chords, whole notes (q = 16(k-1)), (C G Am F) x 6 with C = {60,64,67,72}, G = {55,59,62,67}, Am = {57,60,64,69}, F = {53,57,60,65}. top 72 67 69 65; below C, G, F = [5,8,12], Am = [5,9,12]; I cycle -5 +2 -4 +7 |

## Kind 1: phase-aligned loops at 16 vs 17 steps, and changed pickups (c293)

| Id | Song track | R | Runs and §5 result (hand-worked) | Occ / union | 9c |
|---|---|---|---|---|---|
| Q9-V01 | LP16x5 (40 events), equal to R | LP16x5 | Diagonals d = 8m (m = -4..4) give maximal exact runs that are also the near runs, of length 40 - 8\|m\|. Every run of length >= 16 is periodic under R5p at p = 8: P equal, IOI_in equal, span q(s+8) - q(s) = 16 <= 16, so it is filtered. The two edge runs d = +32 (song 1-8 to R 33-40) and d = -32 (song 33-40 to R 1-8) hold one cell. For p = 1..7, P(s) = 60 does not recur, so they are not periodic and are filtered in (6 pitch classes, I values {4,3,-2,-3,7}). Other diagonals: in the cyclic intervals of cell A, a shift matches at most 2 of 8 positions, so no near run reaches 8 | 2 occ (1-8, 33-40), sum 16; union 16/40 = 40% | **1** |
| Q9-V02 | LP17x5, equal to R | LP17x5 | d = 0: exact run 1-40. R5p at p = 8 holds for P and IOI_in but the span is 17 > 16, so p = 8 fails. For p <= 7, P(1) = 60 does not recur. Any p >= 9 has a span >= 18. So the run is not periodic and is filtered in. R6e: exact 40 >= 16 | d = 0, +-8, +-16, +-24, +-32 all filtered in; union 40/40 | **0** |
| Q9-V03 | LP16x5 starting at q = 4 (every onset +4), phase-shifted control | LP16x5 | §3-§4 use only P and IOI_in, so the runs equal V01's. The rule has no bar position. Only the 16-step span in R5p matters, and it does not depend on phase | as V01 | **1** |
| Q9-V04 | LP16x5 with the pickup into bar 3 (event 16, 30:64) changed to 30:71 | LP16x5 | d = 0. Exact: e16 mismatches on P, so the runs are 1-15 (periodic p = 8, filtered) and 17-40 (17 at offset 0, P equal; periodic p = 8 with span 16, filtered). Near: I(16) = +4 against -3 and I(17) = -11 against -4 are two adjacent mismatches. R4c then gives the maximal runs 1-16 and 16-40 (e16 at offset 0 matches on below; e17 is the one mismatch). 16-40 has L = 25. P(16) = 71 occurs nowhere else, so every p compares i = 16 with a pitch other than 71, and the run is not periodic. It is filtered in (7 pitch classes). R6n: near 25 >= 24. d = -8 gives the same 16-40 (L 25) | 12 occ: d+32 1-8; d+24 1-16; d+16 1-16, 16-24, exact 17-24; d+8 1-16, 16-32; d0 1-16, 16-40; d-8 9-16, 16-40; d-32 33-40. Union 40/40 | **0** |
| Q9-V05 | LP16x5 with the pickup event 16 one step late (q 31 instead of 30; pitch 64; later onsets unchanged), so IOI_in(16) = 3 and IOI_in(17) = 1 | LP16x5 | d = 0. Exact: 1-15 (periodic, filtered) and 17-40 (offset 0 at 17; IOI_in compared only for i > 17; span q(25) - q(17) = 16; periodic, filtered). Near: e16 and e17 mismatch on IOI_in, giving runs 1-16 and 16-40 (L 25). For 16-40: p = 8 fails at i = 17 against 25 (IOI 1 vs 2), p = 16 fails at 17 against 33, and p = 24 compares only P(16) = P(40) but the span is 47 > 16. Any p <= 23 pairs P(17) = 60 with a pitch other than 60. So the run is filtered in. R6n: near 25 | d = 0 alone gives union 40/40 (other diagonals add occurrences, not union) | **0** |
| Q9-V06 | LP16x4 (32 events), equal to R. **Boundary alert** | LP16x4 | As V01: every run of length >= 16 is periodic. The edge runs d = +24 (song 1-8) and d = -24 (song 25-32) are not periodic and are filtered in | 2 occ, sum 16; union 16/32 = **50%** (R6c) | **0** |

Notes on kind 1:
- **V01 against V02 is the exact 16 vs 17 boundary.** The same cell copied five times passes when it spans 16 steps
  and fails (exact 40) when it spans 17 steps.
- **Intent note (V01, V06; the rule text is clear).** A copied loop of period 16 passes or fails depending on how many
  times it repeats. The two one-cell edge runs are never periodic (one cell cannot repeat inside itself), so they
  always count 16 events. Hand-worked by the same steps: x2 gives 16/16 and fails, x3 gives 16/24 and fails, x4 gives
  16/32 and fails at exactly 50%, x5 gives 40% and passes, x6 gives 33% and passes. Research should rule whether this
  is intended.
- **Intent note (V04, V05).** Changing one note or one onset in a copied loop that passes turns it into a near-24 fail.
  The changed event breaks the periodic test for every run that contains it. The rule text is clear.
- Off-diagonal check for cell A (used in V01-V06): for cyclic shifts s = 1..7, matches of I(k) against I(k+s) number
  0, 0, 2, 0, 2, 0, 0 out of 8 (s = 3 and s = 5 match two adjacent positions). Six matches among 7 consecutive pairs
  never occur.

## Kind 2: the varied 8-event arch, the p = L-1 gap and a genuine repeated cell (c295, c296)

Original events in V07-V10: song events 9-12 at q 19:65, 25:70, 32:63, 37:68 (V10: 33:65, 39:70, 46:63, 51:68).
In V11-V12: song events 17-40 at q(17) = 20, then IOIs cycling 6, 7, 5. Pitches cycle 60, 63, 67, 70 from event 17.

| Id | Song track | R | Runs and §5 result (hand-worked) | Occ / union | 9c |
|---|---|---|---|---|---|
| Q9-V07 | ARCH8 + 4 originals (12 events). **The p = L-1 gap case** | ARCH8 | d = 0: exact run 1-8. It is also the only near run of 8 (e9 has no R partner, and other diagonals overlap at most 7 events). R5o holds: 7 pitch classes, I values {+4,+3,+4,-2,-4,-3,-2} give 5 distinct, not monotone, not a triad. **R5p at p = L-1 = 7**: the only pair is i = 1 with i = 8. P{72} = P{72}; IOI_in is not compared (i = s); span q(8) - q(1) = 14 <= 16. So the run is periodic and **filtered from one comparison**. With 12 events, R6s applies and coverage is 0 | 0 occ; union 0/12 | **1** |
| Q9-V08 | ARCH8-B + the same 4 originals | ARCH8-B | Run 1-8. p = 7 compares 72 with 71 and fails. P(1) = 72 does not recur for any other p. Filtered in | 1 occ (1-8); union 8/12 = 67% | **0** |
| Q9-V09 | CELL4x2 + 4 originals (genuine repeated cell) | CELL4x2 | Run 1-8. R5o holds: 4 pitch classes (C E G D), I values {+4,+3,-5,-2}, not a triad. R5p at p = 4: P equal for i = 1..4, IOI_in equal for i = 2..4, span 8 <= 16. Periodic and **filtered from four P comparisons** (and three IOI comparisons) | 0 occ; union 0/12 | **1** |
| Q9-V10 | ARCH8-W + 4 originals (the arch spread over two bars) | ARCH8-W | Run 1-8. p = 7 has equal P but the span is 28 > 16, so the run is not periodic and is filtered in | 1 occ; union 8/12 | **0** |
| Q9-V11 | SIX16 + 24 originals (40 events). **The p = L-1 gap at L = 16** | SIX16 | d = 0: exact run 1-16, also the near run (no R event 17). R5o holds: 7 pitch classes, I values +2 +2 +3 +2 -2 -2 -1 -2 -3 -2 +2 +3 +3 -1 -4. R5p at p = 15: P(1) = P(16) = {72}, span 15 <= 16. Periodic, so filtered. For p < 15, 72 does not recur. Off-diagonal I matches for shifts 1-8 number at most 3 out of 14 and are never 6 among 7 consecutive pairs, so there is no other run >= 8. **An exact copy of 16 >= k_e escapes R6e** | 0 occ; union 0/40 | **1** |
| Q9-V12 | SIX16-B + the same 24 originals | SIX16-B | Run 1-16. P(1) = 72 does not recur, so no p works. Filtered in. R6e: exact 16 | 1 occ; union 16/40 | **0** |

Notes on kind 2:
- **V07 is the c295 gap.** A copied hook that is 8 of 12 events in a short track passes, while V08 (one pitch changed)
  and V10 (same notes over two bars) fail. V11 shows the same gap at L = 16: a full exact copy of 16 events in one bar
  is filtered whenever its first and last pitch sets are equal.
- For information only (not the written rule): under c295's proposed fix ("p <= L-2, or a whole repeat of the
  cell"), V07 and V11 are filtered in, giving 9c = 0 by coverage 8/12 and by exact 16. V09 stays filtered (p = 4 is a
  whole repeat). V15 below stays filtered (p = 6 = L-2).

## Kind 3: realistic similar-rhythm unrelated parts (c294)

Every song here has the same rhythm as its R track: equal IOIs at every event, so IOI_in never mismatches.

| Id | Song track | R | Runs and §5 result (hand-worked) | Occ / union | 9c |
|---|---|---|---|---|---|
| Q9-V13 | Bass line in the melody's rhythm: q = 0, 2, ..., 30, pitches 48 52 55 60 55 52 48 43 47 50 55 59 55 50 47 43 | RM | Song I values are all in {+-3, +-4, +-5}. The only value shared with RM's I is -3 (RM at event 8; song at events 6 and 15), so each diagonal has at most one interval match. A near run is then at most the offset-0 event, one match and one mismatch: 3 events. Exact: the only shared pitch is 60 (song e4, RM e16), giving a run of 1 | 0 occ | **1** |
| Q9-V14 | Stepwise melody with repeated notes, same rhythm: 64 65 65 67 69 69 67 65 65 64 62 62 64 65 65 64 at q = 0, 2, ..., 30 | RM | I = 0 at song events 3, 6, 9, 12 and 15. Any 7 consecutive events contain at least two of them, and RM has no 0 interval. So every 7 aligned pairs hold at least 2 mismatches, and no near or exact run reaches 8 on any diagonal | 0 occ | **1** |
| Q9-V15 | Diatonic stepwise melody, no repeated notes, same rhythm: 60 62 64 62 60 59 60 62 64 65 64 62 60 62 64 65 at q = 0, 2, ..., 30 | RM | All 29 diagonals were worked by interval value (song +2 at events 2, 3, 8, 9, 14, 15; -2 at 4, 5, 12, 13; -1 at 6, 11; +1 at 7, 10, 16). The best window on every diagonal except d = -6 holds at most 5 matches among 7 (d = +2 holds 5; d = +8 gives a near run of 7, events 1-7). **d = -6**: song events 8-13 match RM events 2-7 (C D E F E D C against G A B C B A G). The run is 7-14 (e7 at offset 0 with RM e1, e14 is the one mismatch, e15 is a second one). L = 8, pitches 60 62 64 65 64 62 60 62. R5o holds: 4 pitch classes, I values {+2,+1,-1,-2}. **R5p at p = 6**: 60 = 60 and 62 = 62, IOI 2 = 2, span 12. Periodic, so filtered (from two comparisons). No exact run: P differs on d = -6 | 0 occ | **1** |
| Q9-V16 | V15 with event 14 changed to 59 (… 60 59 64 65), so I(14) = -1 and I(15) = +5. **Boundary alert** | RM | The d = -6 run is still 7-14 (e14 now -1 against -3, the one mismatch; e15 +5 against +1, the second). Pitches 60 62 64 65 64 62 60 59. p = 6 compares 62 with 59 and fails; p = 7 compares 60 with 59 and fails. Not periodic: 5 pitch classes, filtered in. The change adds a -1 at event 14, which gives d = 0 matches at events 2, 3, 12, 13 and 14, at most 3 in any 7. d = -9 gets 1 | 1 occ (7-14); union 8/16 = **50%** | **0** |

Notes on kind 3:
- **V15 and V16 show a realistic false alarm.** A common melodic turn (up a fourth by step and back) shared by
  chance with an R melody in the same rhythm makes an 8-event near run. Whether a 16-event track passes or fails then
  depends on whether the run ends on the same two pitches it started with: if so, it is filtered as periodic at
  p = L-2. Changing one note (V16) makes the track fail at exactly 50%.
- V13 and V14 pass for a stated structural reason (a disjoint interval set, or repeated notes that RM never has), not
  because their rhythm differs.

## Kind 4: boundary alerts and harmony (c294)

| Id | Song track | R | Runs and §5 result (hand-worked) | Occ / union | 9c |
|---|---|---|---|---|---|
| Q9-V17 | Cliché copied by transposition, then a new section of repeated notes, same rhythm, 18 events: 62 64 66 67 66 64 62 59 59 60 60 62 62 64 64 65 65 67 at q = 0, 2, ..., 34 | RM | d = 0: song 2-8 have I = +2 +2 +1 -1 -2 -2 -3, equal to RM's. e9 is 0 against +1 (the one mismatch, the near extension) and e10 is +1 against +2 (a second one), so the run is **1-9** (L 9). R5o holds: 5 pitch classes (D E F# G B). R5p: p = 6 compares 64 with 59 and fails; p = 8 compares 62 with 59 and fails. Filtered in. Other runs: song I = 0 at events 9, 11, 13, 15 and 17. Every 7-event window starting at event 5 or later holds two of them. The windows starting at events 2-4 need RM's run +1 -1 -2 -2 -3, which occurs only at RM events 4-8, i.e. d = 0. Six matches among 7 occur only at d = 0 (other RM windows hold at most 3) | 1 occ (1-9); union 9/18 = **50%** | **0** |
| Q9-V18 | V17 plus event 19 = 36:67 (I = 0), 19 events | RM | Same single run 1-9. The window starting at event 13 holds zeros at 13, 15, 17 and 19 | union 9/19 = 47% | **1** |
| Q9-V19 | The same four-chord progression in another key, same voicing shape and rhythm: (G D Em C) x 6, whole notes, G = {55,59,62,67}, D = {50,54,57,62}, Em = {52,55,59,64}, C = {48,52,55,60} (RCP transposed -5) | RCP | Exact: no P is equal on any diagonal except song G = RCP G (d = +1, length 1). **Near**, d = 0: below equal at every event (major [5,8,12], minor [5,9,12]), I cycle -5 +2 -4 +7 equal, IOI 16 equal, so near run 1-24. R5o holds: 7 pitch classes, 4 distinct I. R5p: p = 4 has equal P and IOI but span 64 > 16, and p = 23 compares G with C. Not periodic, so filtered in. **By R4b + R6n: near 24 >= 24, fail. By R6h: "root-progression equality never fails" and the pitch sets differ, pass** | union 24/24 | **AMBIGUOUS** (0 or 1) |
| Q9-V20 | The same progression in G, voice-led: G = {55,59,62,67}, D = {54,57,62,66}, Em = {55,59,64,67}, C = {55,60,64,67}, whole notes x 6 | RCP | below for D = [4,9,12], Em = [3,8,12] and C = [3,7,12], none equal to RCP's [5,8,12] or [5,9,12]. So 3 of every 4 song events mismatch at every offset (R4a compares below at offset 0 too), and no run exceeds 2. Exact: song G = RCP G only, length 1 | 0 occ | **1** |

## Ambiguities found in the written rule

1. **V19, R6h against R4b, R6n.** For block-chord tracks, §4 matches near runs on `below`, top interval and IOI, so a
   parallel transposed progression is a near run. §6 says a harmony track "fails only through equal pitch sets and
   IOIs" and that root-progression equality "never fails". The two lines give opposite verdicts on V19. "Harmony
   track" is not defined either (a role from the role map, or any track with chords?). The C30 case of v3 (exact RC
   copy) does not separate the two readings, and no v3 case transposes a chord track.
2. **§5 "at least 3 distinct values of top(i) - top(i-1) inside the run"** does not say whether i = s counts (its
   interval comes from an event outside the run). v3 settled the same question for IOI_in in the periodic clause
   only. No V case depends on it: each filtered-in run here has at least 4 distinct values without i = s.
3. Not ambiguous, but possibly against intent (research to rule): the repetition-count dependence of V01/V06, the
   p = L-1 gap of V07/V11, and the one-note flips of V04/V05 and V15/V16.

## Totals

20 song cases. 9c (= Q9 primary): 1 in V01, V03, V07, V09, V11, V13, V14, V15, V18, V20 (10). 0 in V02, V04, V05, V06,
V08, V10, V12, V16, V17 (9). Ambiguous: V19 (1). Q9 fallback = 1 in all 20. Boundary pairs: V01/V02 (span 16/17),
V06/V01 (coverage 50%/40%), V07/V08 (one pitch), V07/V10 (span 14/28), V11/V12, V15/V16 (50%), V17/V18 (50%/47%).
Not done: no independent recomputation by a second reader. Q9R or another research reader should recheck every row
before any use. No fixture file (MIDI or MGL) was written.

## Second reading and ruling (2026-12-24, 21:05 EST)

A blind second reader (R218) worked all 20 cases from q9-rule-v3 alone, then compared: 20 of 20 agree, including the V19 split.
Shared readings both readers took: IOI_in is not compared for a run's first event; offset 0 compares only `below`; exactly 50%
coverage fails; only maximal runs go through the filter.

Research-lead ruling on V19, for the v3 text: the sentence in section 6 about harmony tracks is the more specific rule and wins,
so V19 passes under v3. Rule v4 must define "harmony track" and say whether transposed parallel progressions count. The edges
above (repeat count at V01/V06, the p = L-1 gap at V11, one changed pickup at V04/V05) go to the rule v4 draft.
