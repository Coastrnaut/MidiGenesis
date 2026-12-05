# Pilot P0 report: a 4-track EP made by hand from the strategy (2026-12-02)

The research session acted as the AI planner and ran [production-strategy.md](../production-strategy.md) sections
3-5 literally for a 4-track instrumental EP. It ran offline with the Release CLI: no provider calls, no spend, no
product changes. Nobody has listened yet, so every number below is a guard reading, not a judgement of quality.

- Album bible, track list, arc slots and S0 specs: [BIBLE.md](BIBLE.md).
- Plans: [01_ignition.mgl](01_ignition.mgl), [02_long_watch.mgl](02_long_watch.mgl),
  [03_squall_line.mgl](03_squall_line.mgl), [04_first_light.mgl](04_first_light.mgl).
- Build and guards: [build.py](build.py). Reproduce with
  `python -I docs/lab/ep-pilot/build.py out/ep-pilot-2026-12-02` (add `--no-render` to skip the WAVs).
- Seed-1 MIDI: [midi/](midi/). Seed 1-3 .mid/.mgproj files, seed-1 WAVs and `summary.json` are in
  `out/ep-pilot-2026-12-02/` (gitignored).

## 1. Result

All four tracks pass every guard on all three seeds after at most 3 revision rounds, and the EP passes every album
check.

| track | key, tempo | length | gate | collisions | lead strong-beat chord tones | stepwise (all leads) | interval entropy (all leads) | chorus peak > verse | notes/s |
|---|---|---|---|---|---|---|---|---|---|
| 1 Ignition | D major, 116 | 3:19 | pass | 0.07 | 1.00 | 0.73 | 0.55 | F#5 > E5 | 22.6 |
| 2 Long Watch | B minor, 92 | 2:57 | pass | 0.00 | 1.00 | 0.70 | 0.53 | F#5 > E5 | 12.9 |
| 3 Squall Line | E minor, 124 | 3:06 | pass | 0.06 | 1.00 | 0.69 | 0.57 | A5 > F#5 | 22.4 |
| 4 First Light | G major, 84 | 2:51 | pass | 0.00 | 1.00 | 0.70 | 0.50 | B5 > E5 | 11.2 |

Guards:
- register collisions at most 0.2;
- lead strong-beat chord tones at least 0.9 ([../songs/fit.py](../songs/fit.py));
- stepwise ratio 0.6-0.75;
- interval entropy at least 0.5.

Values are identical across seeds 1-3 to two decimals (see section 5, item 4).

Album checks (build.py):

| check | result |
|---|---|
| opener has the highest plan energy (bar-weighted ENERGY) | yes: 0.82 / 0.47 / 0.78 / 0.52 |
| opener has the highest density (notes per second) | yes, barely: 22.6 vs 22.4 for track 3 (after revision R2) |
| energy and density alternate between neighbours | yes |
| tempo peak in the middle | yes: 116 / 92 / **124** / 84 |
| closer calmer than opener (energy and density) | yes |
| an album motif recurs in every track (interval-sequence search, transposition- and rhythm-invariant) | yes. Track 1: BEACON prime x12, inversion x2, TIDE x13. Track 2: TIDE x7. Track 3: BEACON inversion x8, TIDE x2. Track 4: BEACON x3 (augmented), TIDE x2 |
| neighbours do not share key + tempo + form | yes (all keys differ) |

## 2. Revision log (every change and its reason)

Round 0 is the first set of plans as written from the bible. Every plan validated first time (`mgl validate`: ok,
0 warnings). The static checks in build.py also passed first time for all 4 plans: theme length equals the loop,
sections are multiples of the theme, no notes cross bar lines, and sections are at least 8 bars.

| round | track | guard failure (tool fact) | change | result |
|---|---|---|---|---|
| R1 | 1 | hard gate `gate.range`: BASS D1..E2 is below the BASS role range (E1 = 28); ARP C6..D7 is above the ARPEGGIO role range (C7 = 96) | BASS E1..F#2, ARP C6..C7 | gate pass |
| R1 | 3 | same `gate.range` on ARP C6..D7 | ARP C6..C7 | gate pass, all guards pass |
| R1 | 2 | compile failed: `groove.infeasible`, "register is narrower than 24 semitones" (`gv_ghost_variation` in B2..E4) | KEYS engine changed to `comp_broken` | compiles |
| R1 | 1 | stepwise 0.76 (> 0.75) | none this round | carried to R2 |
| R1 | 2 | collisions 0.29 (all KEYS-PAD); stepwise 0.76; interval entropy 0.49 | none this round | carried to R2 |
| R1 | 4 | collisions 0.31 (all KEYS-STRINGS); interval entropy 0.48 | none this round | carried to R2 |
| R1 | album | opener not the densest: track 3 26.6 vs track 1 22.6 notes/s | none this round | carried to R2 |
| R2 | 1 | stepwise 0.76 | verse cadence B4 A4 G4 -> B4 D5 G4 | 0.73 |
| R2 | 2 | collisions, stepwise, entropy | KEYS muted in B sections and outro (pad takes over); verse cadences A4 B4 C#5 D5 -> A4 D5 C#5 D5 and D5 C#5 B4 A4 -> D5 B4 C#5 A4 | collisions 0.00, stepwise 0.70, entropy 0.53 |
| R2 | 3 | album arc: track 3 denser than the opener | ARP only in builds and choruses | 22.4 notes/s |
| R2 | 4 | collisions 0.31 | KEYS muted in choruses and outro (strings take over) | 0.00 |
| R3 | 4 | interval entropy 0.48 | anthem answer bar 7 C5 D5 F#5 -> C5 A4 F#5 | 0.50 |

In total:
- 3 build rounds, each with 12 compiles plus analyze, fit.py and the album checks;
- 11 plan edits.

The failures fall into four classes:
- 2 deterministic classes a lint could catch before compiling: role gate ranges and engine register minimums;
- 1 arrangement class: two sustained harmony parts in one band;
- 1 melodic class: interval variety.

## 3. Time and steps per stage

The planner's own thinking time was not measured. Tool time was small: a full build (12 compiles, analyses and fit
checks, with 4 processes) takes a few seconds, and the 4 WAV renders take under a minute.

| stage | steps in P0 | effort | notes |
|---|---|---|---|
| read the docs | 1 pass | medium | also needed `mgl coverage` for the TRANSFORM list, plus source reading for the gate's role ranges and the analyzer's melody-line rule (an in-app planner can't do this) |
| bible, track list, S0 specs | 1 pass | high | the motifs had to be written with a harmonic context and checked against all 4 keys first |
| S1 plan + S2 hooks | 1 pass per track, interleaved | highest | loop harmony was chosen to fit the transformed motif |
| S3 compile | 3 rounds | negligible | |
| S4 measure | 3 rounds | low | build.py works around two analyzer limits |
| S5 critique / S6 revise | 2-3 rounds per track | low-medium | every fix was a direct reading of a tool fact; no prose critique was needed |
| S7 select | not done | | seeds can't be told apart by the guards; only the owner's listening can choose |
| S8 export | done | negligible | .mid, .mgl, .mgproj, WAV |

## 4. What worked

1. **Hooks fit the chords.** Hooks written against a declared harmonic context gave 1.00 strong-beat chord tones on
   every track and seed, transformed motifs included. This works when the transform is computed first and the loop
   chords are chosen to fit it.
2. **2-bar album motifs as half of a 4-bar loop were easy to reuse.** A hook was either the motif plus 2 bars of the
   track's own, or the motif augmented x2.
3. **The interval-sequence motif search works.** Searching for prime, inversion and retrograde forms (transposition-
   and rhythm-invariant) found the motifs in every track. It is a usable prototype for the cross-track motif metric.
4. **Static checks before compiling work.** Theme length, bar sums and bar-line crossings were checked from the plan
   text, and they caught everything before the compiler.
5. **Every failure was fixed by reading one tool fact,** always within 3 rounds.

## 5. Where the strategy was unclear or wrong

1. **The analyzer measures only the first LEAD track.** `melodyLine` in `src/analysis/analysis.cpp` takes the first
   lead-role track. MGL has no `IN <SECTION> { THEME ... }`, so verse, chorus and bridge melodies need separate lead
   tracks, and `analyze` sees only the verse. The difference is large:
   - track 3 stepwise: 0.53 from `analyze` (verse only) vs 0.69 over all leads;
   - track 4 interval entropy: 0.33 vs 0.50.

   This pilot's guards merge all lead tracks (`lead_line` in build.py). The melody numbers in songs/TRIAL.md were
   verse-only too.
2. **The strategy and guide don't list the gate's role ranges or the engines' register minimums.**
   - Role ranges: BASS from E1 (28), ARPEGGIO up to C7 (96), LEAD and PAD 36..96. They are set by role, not by
     PROGRAM.
   - Engine minimums: `gv_*` need 24 semitones, accompaniment engines need more than an octave, `bi_*` need 15.

   These caused half of all failures.
3. **"Whole-mix register layout" is underspecified.** The pad and keys shared the mid band and collided at 0.29-0.31.
   With a lead floor of G4 there isn't room for two mid bands wider than an octave each. The fix was one sustained
   harmony part per band per section.
4. **Seeds give no selection signal once the hooks are written.** Guard values were identical across seeds; seeds
   change only accompaniment details.
5. **"Energy" is undefined, and two arc rules conflict.** Plan ENERGY is stored but not realized in the notes.
   "Opener has the most energy" pulls against "tempo peaks mid-album": the 124 BPM track needed thinning, and the
   final margin is only 22.4 vs 22.6 notes/s. "Mid-album" is also ambiguous for 4 tracks.
6. **The "reuse a motif transformed" rule doesn't fit the opener,** which naturally states the motifs as written.
7. **Transforms change how a melody fits the chords:**
   - TRANSPOSE is chromatic, so it must map key to key.
   - INVERT stays in the key only around the scale's symmetry axis (degree 2 of a major key).
   - AUGMENT moves weak-beat notes onto strong beats. By hand count, TIDE augmented over its original chords would
     put 2 of 6 strong-beat onsets on non-chord tones; the outro was re-harmonized with Bm7 and F#7sus4 instead.
   - No transform turns a 4/4 motif into 3/4, so the planned 3/4 closer was dropped.
8. **S1 and S2 can't run one after the other.** The signature and the motifs' chord contexts fix the chorus loops,
   so harmony and hook are written together.
9. **Repetition is structural.** A THEME loops verbatim, so motif recurrence is 1.00 everywhere and choruses repeat
   a 4-bar hook 4 times. Only the owner's listening can say whether this sounds catchy or monotonous.
10. **The stepwise band is tight.** Three of four first drafts landed at 0.73-0.76, and single-note edits move it by
    about 0.03. The 0.75 ceiling should be a soft alarm.

## 6. Claude vs Qwen in P1, and estimated calls

| stage | who | calls (EP) |
|---|---|---|
| bible, track list, S0 | Claude | 1-2 |
| S1+S2 together (plan with hook) | Claude | 4-8 |
| alternative hooks (2 per track) | Qwen | 4-8 |
| accompaniment engine picks | Qwen | 4 |
| lint (ranges, bands, theme length, bar sums) | offline | 0 |
| S5 first critique | Qwen | 4-8 |
| S5 final critique as an MGL diff | Claude | 4 |
| S7 judge (both orders) | Qwen | 8 |
| album checks and re-sequencing | Claude | 1 |

Estimate: **Claude 14-19 calls, Qwen 24-36 calls**. At the MG-607 average of about 0.023 USD per request that is
about 0.35-0.45 USD. Plan-writing calls have larger outputs than MG-607's role calls, so budget **0.5-1.0 USD**.

## 7. Suggested corrections to production-strategy.md

These were applied by the research lead on 2026-12-02 (see strategy section 7).

1. **Merge S1 and S2 into one stage, "plan with hook".** Qwen's alternative hooks come afterwards, against the fixed
   loop.
2. **Add an S1.5 offline lint before any compile.** It would check:
   - role gate ranges and engine register minimums;
   - one sustained harmony part per band per section;
   - theme length equals the loop, bar sums, and no bar-line crossings;
   - THEME strong beats against the plan's chords.
3. **Measure melody guards over all lead tracks merged.** Alternatively, fix the analyzer or add
   `IN <SECTION> { THEME ... }`. Treat the stepwise ceiling as soft.
4. **Spend S3 variants on hook and engine options, not seeds.**
5. **Album bible additions:**
   - each motif's harmonic context;
   - a transform table per key (TRANSPOSE amounts, in-key INVERT axes, re-harmonizing after AUGMENT);
   - one meter per album;
   - role ranges and engine minimums in the register layout.
6. **Define "energy"** as bar-weighted plan ENERGY plus notes per second (and mean velocity), with a margin. Say
   where the tempo peak goes for 4- and 10-track lists, and let the opener state the motifs untransformed.
7. **Use the interval-sequence motif search** as the first version of the cross-track motif metric.
8. **Budget for revisions.** P0 needed about 2 revision rounds per track, half of them deterministic. With the lint,
   expect about 1 LLM-driven round per track.

## 8. Not done

- No listening: the blind A/B (S7) and the "same album or not" test need the owner. The WAVs are ready.
- No Claude or Qwen calls (that is P1).
- No comparison against engine-written leads (that is P2).

> 2026-12-05: `out/ep-pilot-2026-12-02/` was deleted by owner decision (disk cleanup); the committed `midi/` files and
> this report stand, and `build.py` rebuilds the renders.
