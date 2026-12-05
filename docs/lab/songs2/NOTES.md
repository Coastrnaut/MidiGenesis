# Lab songs, round 2 (2026-12-02): four new briefs, H vs E

Research only: offline, Release CLI, no provider calls, no product changes. Plans: `*_H.mgl` (AI-written THEME
melodies) and `*_E.mgl` (same plan, melody given to the cookbook lead engine). Reproduce with
`python -I build.py C:/GIT/MidiGenesis/out/songs2-2026-12-02` (seeds 1-3; MIDI, .mgproj and summary.json land there,
gitignored). Helpers: `../songs/fit.py` (melody-chord fit), `melody.py` (melody metrics over all melody tracks
merged), `collide.py` (which track pairs collide). **Metrics are symbolic descriptors, not quality judgements; nobody
has listened to these yet.**

| brief | song | E lead engine |
|---|---|---|
| boom-bap beat, jazzy sample-like keys loop | `boombap_corner_light` (D minor, 90 BPM) | `contour_flat` |
| cinematic heroic theme, strings + brass, climax | `cinematic_first_light` (D major, 96 BPM) | `motif_interpolation` |
| neo-soul / R&B ballad, 9ths and 11ths | `neosoul_slow_hours` (Eb major, 68 BPM) | `antecedent_consequent` |
| deep house groove, vocal-like hook | `deephouse_after_hours` (A minor, 122 BPM) | `motif_interval_contraction` |

## Results (final revision, mean of seeds 1-3)

`stepwise`/`int.entropy` are the product metrics (first Lead track only); `merged` is the same calculation over all
melody tracks (see finding 1). Strong-beat CT = share of melody notes starting on beats 1/3 that are chord tones
(fit.py). Gate = `hardGatePassed` for all three seeds.

| song | ver | stepwise | int. entropy | merged stepwise / entropy / range | strong-beat CT | reg. collisions | section contrast | composite | gate |
|---|---|---|---|---|---|---|---|---|---|
| boombap_corner_light | H | 0.60 | 0.55 | 0.59 / 0.64 / 0.62 | 1.00 | 0.03 | 0.25 | 0.698 | pass |
| boombap_corner_light | E | 0.66 | 0.46 | 0.66 / 0.46 / 0.29 | 1.00 | 0.01 | 0.24 | 0.688 | pass |
| cinematic_first_light | H | 0.63 | 0.45 | 0.64 / 0.53 / 1.29* | 1.00 | 0.03 | 0.44 | 0.795 | pass |
| cinematic_first_light | E | 0.74 | 0.55 | 0.74 / 0.55 / 0.58 | 0.64 | 0.01 | 0.40 | 0.783 | pass |
| neosoul_slow_hours | H | 0.68 | 0.56 | 0.64 / 0.57 / 0.58 | 1.00 | 0.04 | 0.30 | 0.742 | pass |
| neosoul_slow_hours | E | 0.47 | 0.72 | 0.47 / 0.72 / 0.53 | 0.89 | 0.14 | 0.30 | 0.720 | pass |
| deephouse_after_hours | H | 0.62 | 0.64 | 0.61 / 0.67 / 0.58 | 1.00 | 0.02 | 0.41 | 0.744 | pass |
| deephouse_after_hours | E | 0.62 | 0.64 | 0.62 / 0.65 / 0.46 | 0.78 | 0.05 | 0.39 | 0.739 | pass |

\* cinematic H: the climax doubles the theme in horns and violins an octave apart, so the merged top line spans 31
semitones; the product metric there reads VIOLINS_HI because the song has no Lead-role track.

H beats E on strong-beat chord tones in 3 of 4 songs (tie in boom-bap) and on composite in all four (+0.005 to
+0.022, small). E leads sit in a narrower range (0.29-0.58). `antecedent_consequent` (neo-soul E) is the leapiest
(stepwise 0.47) and collides most (0.14: its C4..C6 register runs into the Rhodes).

## Revisions and why

**Rev 0 to rev 1 (make it compile and pass the gate).** 6 of the 8 song versions failed to compile on every seed (see errors below),
and the cinematic song compiled but failed the hard gate. Widened `gv_ghost_variation` / `at_ostinato_development`
registers to 24 semitones, raised every bass register floor to E1.

Rev 1 numbers (H): boom-bap stepwise 0.80 / entropy 0.47 / contrast 0.19; cinematic collisions 0.19, stepwise 0.55;
neo-soul collisions **0.39**; house collisions 0.17, range 0.33.

**Rev 1 to rev 2 (numbers-driven).**
- Boom-bap SAMPLE was almost all steps (0.80, entropy 0.47): rewrote it with chord-tone skips (D5 C5 A4 F4 ...,
  G4 Bb4 D5) and a closing G4 A4 Bb4 C#5 E5 run. Stepwise 0.80 to 0.60, entropy 0.47 to 0.55. Hook now climbs to
  G5 in bar 4 (range 69-79). Contrast: hooks switch drums to `pc_breakbeat_variation` and the keys run at
  `DENSITY 0.6` in verses and 1 in hooks. Section contrast 0.19 to 0.25.
- Cinematic: two leaps in HERO became steps (A4 to B4 before D5; F#5 to E5 before A5). Stepwise 0.55 to 0.63, but
  interval entropy fell 0.54 to 0.45: the two pull against each other. Pad moved to G2..D4 and ostinato to A2..A4
  (collisions 0.19 to 0.10).
- Neo-soul: moved the string pad **above** the vocal (G5..G6) instead of between Rhodes and vocal; Rhodes G2..G4,
  bass E1..G2. Collisions 0.39 to 0.03.
- House: hook bar 3 jumps up to A5 (range 0.33 to 0.50); stabs F2..F4, bass E1..C3.

**Rev 2 to rev 3.** `collide.py` showed the remaining house collisions were PAD vs STABS (same F2..F4 band) and
the cinematic ones OSTINATO vs STRINGS_PAD. House pad moved to A5..A6 (an airy layer above the hook), cinematic pad
muted in BUILD and CLIMAX. Collisions went to 0.02 and 0.03. Neo-soul chorus bar 3 now reaches G5. A rewritten house
ADLIB **did not move the metrics at all**, which led to finding 1.

**Rev 3 to final.** House hook stepwise was 0.78 (chant too stepwise); bar 4 now ends E5 G5 E5 B4. Stepwise
0.78 to 0.62, entropy 0.57 to 0.64. The composite dropped 0.752 to 0.744 anyway, so the composite is not a target.

## Compiler and gate errors hit

1. `error mgl.compile.engine_failed: engine gv_ghost_variation failed for track KEYS in section INTRO:
   [groove.infeasible] the register is narrower than 24 semitones`. I had given it C3..G4 (19). Fix: F2..F4.
   The same happened for RHODES in neo-soul.
2. `error mgl.compile.engine_failed: engine at_ostinato_development failed for track STABS in section GROOVE:
   [accompaniment.infeasible] accompaniment textures need a register of at least 24 semitones`. Fix: C3..C5, later
   F2..F4.
3. Not a compiler error but a silent gate failure: `analyze` reported `"hardGatePassed": false` with no reason. The
   cause was `bass_pedal` REGISTER D1..D3. The gate checks every note against the **role's default instrument
   range** (`synth_bass` 28..67, so E1 at the lowest), whatever PROGRAM or REGISTER says. The compiler accepted
   the register, `mgl validate` passed, and `midigenesis validate` on the MIDI was silent. Fix: E1..D3. (Boom-bap
   D1 and neo-soul Eb1 would have failed the same way.) Role floors/ceilings from
   `src/theory/voice_counterpoint_instruments.cpp`: bass 28..67, lead 36..96, pad 36..96, strings 28..103,
   brass 34..84, piano 21..108, chords 28..103, arpeggio 48..96.

The offline theme checker in build.py (bar sums, barline crossings, strong-beat chord tones against the declared
harmony, including split bars like `G A`) found no problems in any revision. It is cheap, and it is the check an AI
should run before compiling.

## Findings (product proposals, not implemented)

1. **Melody metrics see one track.** `melodyLine()` (src/analysis/analysis.cpp) takes the first Lead-role track,
   or, if there is none, the highest pitched track. A song that splits the melody into per-section theme tracks
   (the only way to change themes per section, see 2) is judged on its verse alone. The cinematic H song, with brass
   and strings melodies, was judged on its octave-doubled violins. Proposal: build the melody line from all
   Lead/Brass/Winds melody tracks, or let a plan mark melody tracks. `melody.py` here is a lab prototype.
2. **No per-section THEME override.** `IN <SECTION> { ... }` accepts ENGINE, PARAM, DENSITY, MUTE and VARIATION but
   not THEME, so one instrument needs one TRACK per theme (VOX_VERSE, VOX_CHORUS). Proposal: `IN CHORUS { THEME HOOK }`.
3. **Gate failures should explain themselves.** `analyze` should list the gate diagnostics (e.g. `gate.range ...
   synth_bass`), and `mgl validate` should warn when a REGISTER reaches outside the role's default range.
4. **Engine minimum registers are not discoverable before compiling.** The 24-semitone minimum for groove and
   accompaniment engines appears only as a compile failure. Proposal: show it in `strategies` / `catalog ID`, or
   have `mgl validate` check it.

## Lessons for teaching an AI (new this round)

- **Registers have both a floor and a width.** Keep REGISTER inside the role's default range (bass at E1 or
  above). `gv_*` groove and `at_*`/`comp_*` accompaniment engines need **24 semitones** (two octaves), more than the
  "over an octave" lesson from round 1. `bi_*` bass still needs 15 or more.
- **Stack the bands, then check with collide.py.** Collisions come from two accompaniment parts sharing a band
  (pad vs stabs, pad vs ostinato), not from the melody. Put a sustained pad **above** the lead (G5..G6 or A5..A6)
  when Rhodes or stabs fill the middle, or mute it in the sections where another part takes that band. 0.39 fell
  to 0.03 this way.
- **Extended chords are a free chord-tone budget.** With maj9/m9/m11/13 symbols the 9th, 11th and 13th count as
  chord tones, so a neo-soul line can land on 9ths on strong beats and still fit (strong-beat CT 1.00, chord-tone
  time 0.98). Write those symbols explicitly; the compiler accepts `maj9 m9 m11 9 13 maj13 m13 7#11 6/9 add9`.
- **Steps vs entropy is a trade-off.** Turning two leaps into steps raised stepwise and lowered interval entropy.
  Aim for both bands (stepwise 0.6-0.75, entropy 0.55-0.7) by mixing chord-tone skips (3rds/4ths) with steps.
  Avoid runs of pure steps or pure arpeggios.
- **Repeated-note chants count as zero intervals.** They don't count toward stepwise but do lower entropy, so a
  vocal-like hook needs a contour gesture (a leap up and a fall back) in every 4-bar loop.
- **Contrast comes from texture changes per section**: drum engine swap, DENSITY 0.6 to 1, muting the pad, a high
  layer entering. Loop-based genres (boom-bap, contrast 0.25) stay low by nature. That is not a defect.
- **Use split bars carefully**: a chord change on beat 3 (`G A`) needs the beat-3 note to fit the second chord.
  The theme checker handles it, so keep it in the loop.
- **Don't chase the composite**: the final house revision put both melody metrics into their bands, and the
  composite still dropped by 0.008.

> 2026-12-05: `out/songs2-2026-12-02/` was deleted by owner decision (disk cleanup); rerun `build.py` to rebuild
> (new runs keep every song under `out/experiments/`, RP-185).
