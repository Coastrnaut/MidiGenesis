# Songwriter guide for an AI using MidiGenesis (lab draft)

Research draft, 2026-12-02. Distilled from the lab trials in this folder. Not wired into the product: proposal
R5-F for the engineering session, held until the owner starts Round 5. Every rule cites the lab evidence it
comes from. Metrics are guards, not goals; only listening decides quality.

## The loop

1. **Brief → plan.** Write an MGL plan (see [docs/mgl/model-reference.md](reference/mgl/model-reference.md)): KEY, TEMPO,
   METER, SECTIONs with TYPE and ENERGY, one HARMONY loop per section type, then TRACKs.
2. **Compile** with a seed: `midigenesis mgl compile song.mgl --seed 1 --out song.mid --project song.mgproj`.
3. **Check guards**: `midigenesis analyze song.mgproj`, which reports the hard gate, `arrangement.register_collisions`
   and the melody metrics; plus melody-chord fit ([songs/fit.py](songs/fit.py)).
4. **Revise** the plan, not the notes: fix registers, engines, theme lengths, section lengths. At most 3 rounds,
   then try another seed.
5. **Render and listen** (`midigenesis render song.mgproj --out song.wav`), or hand the .mid to the person.

## Form and harmony

- Sections run in order from bar 1. Give every section at least 8 bars unless it is an intro or outro.
  Algorithmic form engines (`af_*`) fail on sections shorter than 5 bars ([engine-cookbook](engine-cookbook.md)).
- Use 4-bar harmony loops per section type (verse, pre, chorus, bridge). Section lengths should be multiples of
  the loop length.
- Contrast comes from harmony, register and density between sections. ENERGY values are stored and passed to
  engines that have an energy parameter. `ENERGY a TO b`, VARIATION, DEVELOPMENT, VOICING and CADENCE goals are
  recorded or validated but not generated, so don't rely on them ([songs/TRIAL.md](songs/TRIAL.md)).

## Melody (the part that matters most)

- The lead engine has the largest effect of any part (+0.06 to +0.19 in the cookbook). Other parts mostly move
  scores by less than 0.05.
- **Writing the melody yourself (THEME/PHRASE) works when:**
  - The theme is exactly as long as the harmony loop. A THEME loops verbatim through its section at a fixed
    pitch and does not follow chord changes; a 3-bar hook over a 4-bar loop drifts to 49% chord fit.
  - Strong beats (1 and 3 in 4/4, 1 in 3/4) land on chord tones. Weak eighths take steps, passing and neighbor
    tones.
  - About 60-75% of moves are steps. Drafts that outline chords come out around 0.3 stepwise (arpeggios). Too
    smooth (around 0.9) may be dull.
  - Use one track per theme, with `SECTIONS` naming where it plays, and a peak note in the chorus higher than
    anything in the verse.
  - Count durations per bar: every bar must sum to the meter.
- **Letting an engine write the melody:**
  - Prefer phrase and motif engines: `antecedent_consequent`, `motif_sequence_up`, `motif_interpolation`,
    `motif_interval_contraction`, `phrase_compound_period`.
  - Always set REGISTER. Without it `contour_arch` spanned MIDI 36-96.
  - The motif and phrase engines ignore chords: expect 43-60% strong-beat chord tones whatever the parameters.
  - For a chord-fitting engine melody use `ENGINE search_cadence_target; PARAM phrase_bars = 4; DENSITY 0.55`
    (strong-beat chord tones 0.95, stepwise 0.67; avoid `phrase_bars = 3` in 3/4) ([params/REPORT.md](params/REPORT.md)).
- Don't trust "more is better" on melody metrics. Repetitive stepwise noodling maximizes motif recurrence and
  stepwise ratio (L-system and cellular-automaton engines). Check interval entropy (at least 0.5) and range
  together.

## Arrangement and registers

- Plan registers for the whole mix, not part by part. Synthwave layout that cut clashes from 0.68 to 0.11:
  bass A1..A2, pad and chords C3..G4, lead C4..C6, arpeggio A5..A6.
- Accompaniment engines need more than an octave (`gen.bad_range`); `gv_ghost_variation` and
  `at_ostinato_development` need at least 24 semitones. `bi_*` bass engines need at least 15 semitones
  (`bass_interaction.infeasible`).
- The gate checks each role's default instrument range whatever REGISTER says (bass lowest E1). A D1 bass fails
  silently.
- The product melody metrics read only the first LEAD track, so check every melody track (lab
  `songs2/melody.py`). One track cannot switch THEME per section, so the split is forced.
- Mute drums in intros (`IN INTRO { MUTE }`). Switch the drum engine per section (`IN CHORUS { ENGINE drums_rock }`)
  for lift.
- Engines to avoid in full songs: `cpx_contrary_motion`, `vl_register_aware`, `vl_contrary_outer`,
  `cnf_fugal_exposition`, `expect_phrase_arch` (search or voicing failures in some sections).

## Per-genre starting points

See the [engine cookbook](engine-cookbook.md) shortlists, and the worked songs in [songs/](songs/) (lofi, pop,
synthwave, folk waltz) and [songs2/](songs2/) (boom-bap, cinematic, neo-soul, deep house; collisions 0.02-0.04 after whole-mix layouts, e.g. a neo-soul string pad above the vocal at G5..G6).

## Known measurement traps

- `analyze` without `--weights` scores everything as progressive trance. Only 10 presets have a profile.
- `longform.theme_recurrence` reads 0 for every MGL song. Ignore it.
- `generate --prompt` maps most free text to the same default. Use MGL or `--preset` instead.
