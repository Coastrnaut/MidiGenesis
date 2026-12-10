# Songwriter guide for an AI using MidiGenesis (lab draft)

Research draft, 2026-12-02; reviewed 2026-12-09 against the MG-769 freeze build 3190b5597. Distilled from the
lab trials in this folder. These are lab rules, not product documentation. Every rule cites the lab evidence it
comes from. That evidence is metric values only: nobody has listened to the trial songs, so no rule here is a
proven quality gain. Metrics are guards, not goals.

## The loop

1. **Brief → plan.** Write an MGL plan (see the grammar, [docs/mgl/grammar.md](../mgl/grammar.md), and the model notes in
   [reference/mgl/model-reference.md](reference/mgl/model-reference.md)): KEY, TEMPO,
   METER, SECTIONs with TYPE and ENERGY, one HARMONY loop per section type, then TRACKs.
2. **Compile** with a seed: `midigenesis mgl compile song.mgl --seed 1 --out song.mid --project song.mgproj`.
3. **Check guards**: `midigenesis analyze song.mgproj`. Read `hardGatePassed` and `hardGateReasons`, the metric
   `arrangement.register_collisions`, the melody metrics with `melodySource` (which tracks they read) and
   `melodyChordFit` (per-track chord fit, strong-beat chord tones and range).
4. **Revise** the plan, not the notes: fix registers, engines, theme lengths, section lengths. At most 3 rounds,
   then try another seed.
5. **Hand over for listening.** Render (`midigenesis render song.mgproj --out song.wav`) or give the .mid to the
   person. Only the person can judge how it sounds; the AI cannot, and the lab has no listening results.

## Routes and rules

- **Offline first.** The CLI loop above makes no network connection. The studio offers AI first, but contacts
  nothing until the person accepts. Consent for a cloud provider is recorded first. A fall back to offline is
  always announced. There is no silent switch between providers and no automatic resend of an uncertain request.
  See [docs/guides/ai-composer.md](../guides/ai-composer.md) and
  [privacy-security.md](../guides/privacy-security.md).
- **In-app Claude or local Qwen.** The person connects the provider (File > Connect AI..., or a running LM Studio
  server). Role tools are read, analyse and propose only; changes are staged proposals the person approves.
- **Claude Code over MCP.** Register the local stdio server `midigenesis_mcp` with `--root` folders. Plan with
  `mgl.lint`, `mgl.validate` and `mgl.registers`; compile with `mgl.compile_candidate` (needs
  `--grant candidate.write`); check with `evaluate.gate`, `evaluate.metrics` and `evaluate.adherence`. Projects are
  addressed by id, never by path. See [docs/mcp/README.md](../mcp/README.md).
- **Claude Code over the CLI.** Use the offline commands of the loop above.
- **Tool budget.** A tool loop stops with `tool.loop_limit` when it reaches its provider-call limit (default 8).
  In the RP-031 stage 1 run, the tools arm at `--tool-iterations 2` hit the limit in 6 of 6 cells. A limit stop is
  a failed attempt, not evidence that tools help or hurt; plan-only versus tool use is not yet measured.
- **Spend.** Paid calls need a cap the owner approved. Never spend without one.

## Form and harmony

- Sections run in order from bar 1. Give every section at least 8 bars unless it is an intro or outro.
  Algorithmic form engines (`af_*`) fail on sections shorter than 5 bars ([engine-cookbook](engine-cookbook.md)).
- Use 4-bar harmony loops per section type (verse, pre, chorus, bridge). Section lengths should be multiples of
  the loop length.
- Contrast comes from harmony, register and density between sections. `ENERGY a TO b` scales the velocity of
  every note in the section along the ramp (0.5 is neutral). `TENSION` shapes engine notes (dynamics and a share of
  tension or stable tones). `CADENCE` shapes the engine notes of its bar. `DEVELOPMENT` changes every second
  statement of a theme. `VARIATION` moves engine notes to neighbouring chord tones. `VOICING` is recorded only
  (`mgl.compile.no_effect`). See [docs/mgl/grammar.md](../mgl/grammar.md). The lab trials predate these changes
  and did not measure them.

## Melody

- In the lab cookbook the lead engine moved the score most (+0.06 to +0.19; other parts mostly under 0.05). That
  score is the mean of the weight-profile composite (C_W, see the traps below) and a lab role score. It is a metric
  guard, not a quality result.
- **Writing the melody yourself (THEME/PHRASE): the lab plans met the fit guards when:**
  - The theme is exactly as long as the harmony loop. Without `FOLLOW`, a THEME loops verbatim at a fixed pitch and
    ignores chord changes; the lab's 3-bar hook over a 4-bar loop reached 49% strong-beat chord fit. `FOLLOW HARMONY
    main SNAP` moves strong-beat notes to chord tones; `FOLLOW HARMONY main TRANSPOSE` moves the theme with each
    chord root. The lab did not measure FOLLOW.
  - Strong beats (1 and 3 in 4/4, 1 in 3/4) land on chord tones. Weak eighths take steps, passing and neighbor
    tones.
  - Lab heuristic band (not calibrated, not tested by listening): about 60-75% of moves are steps. Drafts that
    outline chords come out near 0.3 stepwise; repetitive engines reach about 0.9.
  - Switch themes per section on one track with `IN CHORUS { THEME HOOK }`, or use one track per theme with
    `SECTIONS`. Lab heuristic, not tested by listening: a chorus peak note above every verse note.
  - Count durations per bar: every bar must sum to the meter.
- **Letting an engine write the melody:**
  - Prefer phrase and motif engines: `antecedent_consequent`, `motif_sequence_up`, `motif_interpolation`,
    `motif_interval_contraction`, `phrase_compound_period`.
  - Always set REGISTER. Without it `contour_arch` spanned MIDI 36-96.
  - By default the motif and phrase engines ignore chords: the lab sweep found 43-60% strong-beat chord tones
    whatever the other parameters. `PARAM chord_snap = 1` moves their strong-beat notes to the nearest chord tone in
    the register (MG-621). The sweep predates it, so the lab has no value for it.
  - For a chord-fitting engine melody use `ENGINE search_cadence_target; PARAM phrase_bars = 4; DENSITY 0.55`
    (strong-beat chord tones 0.95, stepwise 0.67; `phrase_bars = 3` in 3/4 failed in the lab sweep; MG-621 fixed it, not re-measured) ([params/REPORT.md](params/REPORT.md)).
- Don't trust "more is better" on melody metrics. Repetitive stepwise noodling maximizes motif recurrence and
  stepwise ratio (L-system and cellular-automaton engines). Check interval entropy (at least 0.5) and range
  together.

## Arrangement and registers

- Plan registers for the whole mix, not part by part. Synthwave layout that cut clashes from 0.68 to 0.11:
  bass A1..A2, pad and chords C3..G4, lead C4..C6, arpeggio A5..A6.
- Accompaniment engines need a register of at least an octave (`gen.bad_range`). `at_*` texture engines such as
  `at_ostinato_development` need at least 24 semitones (`accompaniment.infeasible`), and so do the groove engines
  such as `gv_ghost_variation` (`groove.infeasible`). `bi_*` bass engines need at least 15 semitones
  (`bass_interaction.infeasible`).
- The gate checks each track against its instrument range (from PROGRAM, or the role default when the program is
  not a catalogued instrument), whatever REGISTER says. A note outside it fails the gate; `hardGateReasons` names
  the track, the range and its source. Keep REGISTER inside the instrument range.
- The product melody metrics merge every LEAD-role track into one line (the highest note at each onset).
  `melodySource` in the `analyze` output names the tracks used. Check each melody track's own fit in
  `melodyChordFit`.
- Mute drums in intros (`IN INTRO { MUTE }`). Switch the drum engine per section (`IN CHORUS { ENGINE drums_rock }`)
  to change the chorus groove (the effect on perceived lift is untested).
- Engines to avoid in full songs: `cpx_contrary_motion`, `vl_register_aware`, `vl_contrary_outer`,
  `cnf_fugal_exposition`, `expect_phrase_arch` (search or voicing failures in some sections in the Round 5 lab runs;
  not re-run on the MG-769 freeze build).

## Per-genre starting points

See the [engine cookbook](engine-cookbook.md) shortlists, and the worked songs in [songs/](songs/) (lofi, pop,
synthwave, folk waltz) and [songs2/](songs2/) (boom-bap, cinematic, neo-soul, deep house; collisions 0.02-0.04 after whole-mix layouts, e.g. a neo-soul string pad above the vocal at G5..G6).

## Known measurement traps

- `analyze` without `--weights` uses the project's preset profile. An MGL-compiled song or an imported MIDI file
  records no preset, so it is scored with the default progressive_trance profile and `profileNote` says so. Pass
  `--weights <preset>`. Most preset profiles are derived or neutral (`basis`), uncalibrated guards.
- `longform.theme_recurrence` counts the share of sections that contain any note of a recorded THEME. Engine-only
  songs report it as unknown. It shows that a theme is present, not that it is a good or recognisable theme.
- `generate --prompt` runs the offline planner, never a model. A genre word from the alias table picks the preset, and a stated key and tempo are used. Anything not stated gets an announced default, and other wording has little effect. Use MGL or `--preset` for real control (src/cli/main.cpp:133-136, 207-220).
- The key check in `studio adherence` and `evaluate.adherence` reads the notes only. A song with no pitched notes,
  or a flat chromatic one, reads as C major, so a C major target passes with no evidence. Check that the song has
  pitched notes first. Plain diatonic material reads as major: in a minor song, stress the
  tonic (long or strong-beat tonic notes and bass). Dorian and other modes are checked by scale set only, never by
  tonic.
- "Composite" names two different rankers. C_W, the weight-profile composite, is the `composite` in `analyze`
  output (11 common weights plus genre extras). C_F, the fitness composite, is `studio lab rank --ranker
  composite`: the equal mean of melody.leap_recovery, interval.gap_fill, harmony.chord_tone_ratio and
  rhythm.accent_alignment, three of them gameable and one read from the plan's own chord map. Say which one you
  use. Neither is a quality judgement.
