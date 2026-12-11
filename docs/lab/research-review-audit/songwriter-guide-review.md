# Review: docs/lab/songwriter-guide.md (paper set file 11)

Reviewed 2026-12-09 against the MG-769 freeze 3190b5597 and research/paper HEAD 2ad7f4e00. The guide itself is not
edited here. Line numbers refer to the guide at 2ad7f4e00 (78 lines, last content change 72d5de774).

## Method

- Every command, flag, MGL keyword, engine, parameter, diagnostic and metric id in the guide was looked up with
  `git grep` in `src/` and `include/`, in `docs/mgl/grammar.md`, and in the MCP registry (`src/mcp/*_tools.cpp`,
  `docs/mcp/tool-catalog.md`).
- `git diff 3190b5597 HEAD` and `git diff 3190b5597 main` are empty for every source and doc file cited below, so each
  finding holds on the frozen build and on current main alike.
- Quality claims were traced to their lab source. No listening evidence exists for any rule: the lab trials say so
  themselves (`songs/TRIAL.md:7-8`, `engine-cookbook.md:5`).
- No binary was run.

## Verdict

The guide is not current. All named commands, flags, engines, parameters, diagnostics and metric ids exist. But
12 of its rules describe behaviour that changed in Rounds 5-6, it misses the three findings of tonight, it gives no
AI route or consent rule, and several rules read as quality claims with metric support only.

## Problem count by type

| Type | Count | Ids |
|---|---|---|
| Stale behaviour (code changed since 2026-12-02) | 12 | S1-S12 |
| Unsupported quality claim (metric only or none; no listening) | 6 | U1-U6 |
| Missing finding of 2026-12-09 | 3 | F1-F3 |
| Missing AI route, offline-default or consent rule | 1 | C1 |
| Wrong reference or link text | 2 | R1-R2 |
| **Total** | **24** | |

Names checked and found present (no problem): `mgl compile --seed --out --project`, `analyze --weights`,
`render --out`, `generate --prompt/--preset` (`src/cli/main.cpp:58-61`, `src/cli/mgl_cli.cpp:58,323-368`); MGL
KEY, TEMPO, METER, SECTION, TYPE, ENERGY, TO, HARMONY, TRACK, THEME, PHRASE, SECTIONS, ENGINE, PARAM, DENSITY,
REGISTER, IN, MUTE, VARIATION, DEVELOPMENT, VOICING, CADENCE (`docs/mgl/grammar.md:287-338`); engines
`af_*`, `bi_*`, `antecedent_consequent`, `motif_sequence_up`, `motif_interpolation`, `motif_interval_contraction`,
`phrase_compound_period`, `contour_arch`, `search_cadence_target`, `gv_ghost_variation`, `at_ostinato_development`,
`drums_rock`, `cpx_contrary_motion`, `vl_register_aware`, `vl_contrary_outer`, `cnf_fugal_exposition`,
`expect_phrase_arch`; parameter `phrase_bars`; codes `gen.bad_range`, `bass_interaction.infeasible`; metrics
`arrangement.register_collisions`, `longform.theme_recurrence`, `melody.interval_entropy`. The `af_*` 5-bar minimum
(`src/generators/algorithmic_form.cpp:195`) and the `bi_*` 15-semitone minimum (`bass_interaction.cpp:27`) hold.

## Top problems

1. **S2/S6: THEME rules are reversed by later code.** A THEME can follow the chords (`FOLLOW HARMONY name SNAP`) and
   one track can switch THEME per section (`IN CHORUS { THEME HOOK }`). The guide says neither is possible.
2. **S1: "recorded but not generated" is wrong for four of five items.** `ENERGY a TO b`, VARIATION, DEVELOPMENT and
   CADENCE now change notes. Only VOICING is still recorded only.
3. **F1: the key verdict passes C major on empty input.** An AI that checks adherence can get a key pass with no
   pitched notes at all.
4. **C1: no AI route, no consent rule.** The guide is the AI songwriting guide but never names the MCP server, the
   in-app providers, consent, the offline default or the announced fallback.
5. **S7/S9: two measurement traps are out of date.** Melody metrics now merge all Lead tracks, and every preset has a
   weight profile; but MGL songs still record no preset and are scored with progressive_trance (now announced).

## Problems

### R1. Header status is stale (line 3-5)

- **Problem.** "proposal R5-F ... held until the owner starts Round 5". Round 5 is complete (CLAUDE.md, Round 5
  32/32). The header gives no build or review date.
- **Evidence.** CLAUDE.md "Round 5 MG-612..MG-643 is complete (32/32)".
- **Replace lines 3-5 with:**
  > Research draft, 2026-12-02; reviewed 2026-12-09 against the MG-769 freeze build 3190b5597. Distilled from the
  > lab trials in this folder. These are lab rules, not product documentation. Every rule cites the lab evidence it
  > comes from. That evidence is metric values only: nobody has listened to the trial songs, so no rule here is a
  > proven quality gain. Metrics are guards, not goals.

### R2. Link text names a file that does not exist (line 9)

- **Problem.** The link text says `docs/mgl/model-reference.md`. That path does not exist. The target resolves to
  `docs/lab/reference/mgl/model-reference.md`. The current public grammar is `docs/mgl/grammar.md`.
- **Evidence.** `ls docs/mgl` gives README.md, grammar, grammar.md, mgl-1.schema.json.
- **Replace** `(see [docs/mgl/model-reference.md](reference/mgl/model-reference.md))` **with:**
  > (see the grammar, [docs/mgl/grammar.md](../mgl/grammar.md), and the model notes in
  > [reference/mgl/model-reference.md](reference/mgl/model-reference.md))

### S1. ENERGY ramps, VARIATION, DEVELOPMENT and CADENCE now generate (line 24-26)

- **Problem.** The guide says `ENERGY a TO b`, VARIATION, DEVELOPMENT, VOICING and CADENCE are "recorded or
  validated but not generated". Four of the five now change notes.
- **Evidence.** `docs/mgl/grammar.md:95-102` (ENERGY ramps velocities on every track, MG-894); `:134` (VOICING
  recorded, `mgl.compile.no_effect`); `:135-143` (CADENCE shapes the ENGINE notes of the cadence bar); `:176`
  (DEVELOPMENT develops every second theme statement); `:231` (VARIATION moves about v/2 of engine notes to
  neighbouring chord tones). Also new: `TENSION` (`:103-112`). Parser: `src/mgl/grammar_export.cpp:65,160-182`.
- **Replace lines 24-26 with:**
  > - Contrast comes from harmony, register and density between sections. `ENERGY a TO b` scales the velocity of
  >   every note in the section along the ramp (0.5 is neutral). `TENSION` shapes engine notes (dynamics and a share of
  >   tension or stable tones). `CADENCE` shapes the engine notes of its bar. `DEVELOPMENT` changes every second
  >   statement of a theme. `VARIATION` moves engine notes to neighbouring chord tones. `VOICING` is recorded only
  >   (`mgl.compile.no_effect`). See [docs/mgl/grammar.md](../mgl/grammar.md). The lab trials predate these changes
  >   and did not measure them.

### S2. A THEME can follow chord changes (line 33-34)

- **Problem.** "A THEME loops verbatim through its section at a fixed pitch and does not follow chord changes."
  `FOLLOW HARMONY [name [SNAP|TRANSPOSE]]` bends a theme to the chords.
- **Evidence.** `docs/mgl/grammar.md:208,228-230`; example `:247`; `src/mgl/grammar_export.cpp:175`.
- **Replace lines 33-34 with:**
  > - The theme is exactly as long as the harmony loop. Without `FOLLOW`, a THEME loops verbatim at a fixed pitch and
  >   ignores chord changes; the lab's 3-bar hook over a 4-bar loop reached 49% strong-beat chord fit. `FOLLOW HARMONY
  >   main SNAP` moves strong-beat notes to chord tones; `FOLLOW HARMONY main TRANSPOSE` moves the theme with each
  >   chord root. The lab did not measure FOLLOW.

### S3. Analyze now reports melody-chord fit itself (line 12-13)

- **Problem.** The guide sends the AI to the lab script `songs/fit.py`. The product `analyze` output now has
  `melodyChordFit` per track (the same fields), `melodySource`, `hardGatePassed` and `hardGateReasons`. Round 8 moves
  Python out, so the lab script is the wrong pointer.
- **Evidence.** `src/cli/main.cpp:296-317` (MG-617 `melodySource`, MG-623 `melodyChordFit`), `:334-336` (MG-618
  gate reasons).
- **Replace lines 12-13 with:**
  > 3. **Check guards**: `midigenesis analyze song.mgproj`. Read `hardGatePassed` and `hardGateReasons`, the metric
  >    `arrangement.register_collisions`, the melody metrics with `melodySource` (which tracks they read) and
  >    `melodyChordFit` (per-track chord fit, strong-beat chord tones and range).

### S4. Motif and phrase engines can now snap to chords (line 46)

- **Problem.** "The motif and phrase engines ignore chords ... whatever the parameters." MG-621 added the opt-in
  parameter `chord_snap` on the motif and phrase engines, and the in-app composer turns it on for Lead tracks.
- **Evidence.** `src/generators/melody.cpp:56` ("1 = move notes on strong beats to the nearest chord tone"),
  `src/generators/phrase_architecture.cpp:308,520`, `src/ai/ai.cpp:668`; commit b11d304c1 (MG-621).
- **Replace line 46 with:**
  > - By default the motif and phrase engines ignore chords: the lab sweep found 43-60% strong-beat chord tones
  >   whatever the other parameters. `PARAM chord_snap = 1` moves their strong-beat notes to the nearest chord tone in
  >   the register (MG-621). The sweep predates it, so the lab has no value for it.

### S5. `phrase_bars = 3` in 3/4 no longer fails (line 48)

- **Problem.** "avoid `phrase_bars = 3` in 3/4". MG-621 folds the last bar into the previous phrase, which fixes the
  `search.infeasible` case the lab found.
- **Evidence.** `src/generators/melody_search.cpp:565-575` (MG-621 comment naming "3/4, phrase_bars 3, 16 bars");
  lab source `params/REPORT.md:71,116,138` (proposed this fix).
- **Replace** `avoid \`phrase_bars = 3\` in 3/4` **with:**
  > `phrase_bars = 3` in 3/4 failed in the lab sweep; MG-621 fixed it, not re-measured

### S6. One track can switch THEME per section (line 39-40 and 62-63)

- **Problem.** Line 39 says to use one track per theme. Line 62-63 says "One track cannot switch THEME per section,
  so the split is forced". `IN <section> { THEME name }` switches the theme of one track per section.
- **Evidence.** `docs/mgl/grammar.md:218-219,233-234`; example `:247` (`IN CHORUS { THEME HOOK }`);
  `src/mgl/grammar_export.cpp:180-182`.
- **Replace line 39-40 with:**
  > - Switch themes per section on one track with `IN CHORUS { THEME HOOK }`, or use one track per theme with
  >   `SECTIONS`. Lab heuristic, not tested by listening: a chorus peak note above every verse note.
- **Replace line 62-63 with** the text in S7.

### S7. Melody metrics read every Lead track, not the first (line 62-63)

- **Problem.** "The product melody metrics read only the first LEAD track". Since MG-617 the melody line merges all
  Lead-role tracks (highest note at each onset), and falls back to theme tracks, then the highest track.
- **Evidence.** `src/analysis/metric_interval.cpp:55-79`; `src/cli/main.cpp:296-301`.
- **Replace lines 62-63 with:**
  > - The product melody metrics merge every LEAD-role track into one line (the highest note at each onset).
  >   `melodySource` in the `analyze` output names the tracks used. Check each melody track's own fit in
  >   `melodyChordFit`.

### S8. The range gate uses the PROGRAM range and reports the reason (line 60-61)

- **Problem.** "The gate checks each role's default instrument range ... A D1 bass fails silently." The gate uses
  the range of the track's PROGRAM, and the role default only when the program is not a catalogued instrument. A
  failure is never silent: `analyze` lists `hardGateReasons` with the range, the source and the REGISTER.
- **Evidence.** `src/analysis/analysis.cpp:27-47` (`rangeReasons`, `RangeSource::Program`); `src/cli/main.cpp:334-336`
  (MG-618 "never a silent failure").
- **Replace lines 60-61 with:**
  > - The gate checks each track against its instrument range (from PROGRAM, or the role default when the program is
  >   not a catalogued instrument), whatever REGISTER says. A note outside it fails the gate; `hardGateReasons` names
  >   the track, the range and its source. Keep REGISTER inside the instrument range.

### S9. Composite profile trap is out of date (line 76)

- **Problem.** "`analyze` without `--weights` scores everything as progressive trance. Only 10 presets have a
  profile." Now every catalogued preset has a profile (MG-634: 15 authored, the rest derived or neutral), and
  `analyze` uses the project's preset. But an MGL-compiled song or an imported MIDI file records no preset, so it is
  still scored with progressive_trance; `profileNote` says so.
- **Evidence.** `src/analysis/analysis.cpp:643-717` (profiles), `:724-732` (`chooseCompositeProfile`);
  `include/midigenesis/generators/preset_alias.h:15`; MGL sets no `preset` (only `src/generators/song.cpp:345` does).
- **Replace line 76 with:**
  > - `analyze` without `--weights` uses the project's preset profile. An MGL-compiled song or an imported MIDI file
  >   records no preset, so it is scored with the default progressive_trance profile and `profileNote` says so. Pass
  >   `--weights <preset>`. Most preset profiles are derived or neutral (`basis`), uncalibrated guards.

### S10. `theme_recurrence` is no longer 0 for every MGL song (line 77)

- **Problem.** "`longform.theme_recurrence` reads 0 for every MGL song. Ignore it." Since MG-615 the compiler tags
  THEME notes with a motif id and the metric counts sections that contain them. A song with no THEME reports it as
  unknown, not 0.
- **Evidence.** `src/mgl/compiler.cpp:523,540`; `src/analysis/analysis.cpp:469-485`;
  `src/analysis/metric_registry.cpp:169` (MG-615).
- **Replace line 77 with:**
  > - `longform.theme_recurrence` counts the share of sections that contain any note of a recorded THEME. Engine-only
  >   songs report it as unknown. It shows that a theme is present, not that it is a good or recognisable theme.

### S11. `generate --prompt` now resolves a genre word (line 78)

- **Problem.** "maps most free text to the same default". Since MG-634 a deterministic alias table maps genre words
  and synonyms to a preset; text with no genre word falls back to progressive_trance with an announcement.
- **Evidence.** `include/midigenesis/generators/preset_alias.h:1-7,15,32-38`.
- **Replace line 78 with:**
  > - `generate --prompt` takes only a genre word from the text (alias table, MG-634). The rest of the text is not
  >   used, and text with no genre word falls back to progressive_trance (announced). Use MGL or `--preset` for
  >   anything more than a genre.

### S12. Range diagnostic codes (line 57-59)

- **Problem.** The 24-semitone engines fail with `accompaniment.infeasible` (`at_*`) and `groove.infeasible` (`gv_*`),
  not `gen.bad_range`; `gen.bad_range` is the one-octave rule and fails below 12 semitones ("at least", not "more
  than"). Evidence: `src/generators/accompaniment_textures.cpp:26`, `groove_algorithms.cpp:34`,
  `rhythm_arrangement.cpp:208,343`.
- **Replace lines 57-59 with:**
  > - Accompaniment engines need a register of at least an octave (`gen.bad_range`). `at_*` texture engines such as
  >   `at_ostinato_development` need at least 24 semitones (`accompaniment.infeasible`), and so do the groove engines
  >   such as `gv_ghost_variation` (`groove.infeasible`). `bi_*` bass engines need at least 15 semitones
  >   (`bass_interaction.infeasible`).

### U1. "Only listening decides quality" with no listening done (line 5 and 16)

- **Problem.** The guide relies on listening, but no listening evidence exists, and an AI cannot listen to a WAV.
- **Evidence.** `songs/TRIAL.md:7-8` ("nobody has listened yet"); `engine-cookbook.md:5`.
- **Replace line 16 with:**
  > 5. **Hand over for listening.** Render (`midigenesis render song.mgproj --out song.wav`) or give the .mid to the
  >    person. Only the person can judge how it sounds; the AI cannot, and the lab has no listening results.

### U2. "The part that matters most" (line 28 and 30-31)

- **Problem.** A quality ranking with metric support only. The "+0.06 to +0.19" is a lab score: the mean of the
  weight-profile composite (C_W) and a lab role score, against preset defaults. It says nothing about how songs sound.
- **Evidence.** `engine-cookbook.md:12-14,25` (score definition and the +0.06..+0.19 range), `:5` (no listening).
- **Replace line 28 with** `## Melody`. **Replace lines 30-31 with:**
  > - In the lab cookbook the lead engine moved the score most (+0.06 to +0.19; other parts mostly under 0.05). That
  >   score is the mean of the weight-profile composite (C_W, see the traps below) and a lab role score. It is a metric
  >   guard, not a quality result.

### U3. Stepwise band and "dull" (line 37-38)

- **Problem.** "About 60-75% of moves are steps ... Too smooth (around 0.9) may be dull." The band is the cookbook's
  heuristic target (stepwise 0.65), not calibrated. "Dull" is a listening claim with no listening.
- **Evidence.** `engine-cookbook.md:22,39` ("heuristic, not calibrated").
- **Replace lines 37-38 with:**
  > - Lab heuristic band (not calibrated, not tested by listening): about 60-75% of moves are steps. Drafts that
  >   outline chords come out near 0.3 stepwise; repetitive engines reach about 0.9.

### U4. "Works when" (line 32)

- **Problem.** The sub-rules are measured by chord fit only. "Works" reads as a quality result.
- **Evidence.** `songs/TRIAL.md:7-8,30`.
- **Replace line 32 with:**
  > - **Writing the melody yourself (THEME/PHRASE): the lab plans met the fit guards when:**

### U5. "For lift" (line 64-65)

- **Problem.** "Switch the drum engine per section ... for lift" is a perceptual claim with no evidence.
- **Evidence.** No lab measurement or listening of section lift; `songs/TRIAL.md:43` lists it under open questions
  for listening.
- **Replace** `for lift.` **with:**
  > to change the chorus groove (the effect on perceived lift is untested).

### U6. Engines to avoid (line 66-67)

- **Problem.** Supported as generation failures in some sections, which is fine, but the list predates MG-621 and
  later fixes and was not re-run on the freeze build.
- **Evidence.** `engine-cookbook.md:66,76,101` (failures by seed, Round 5 build).
- **Replace** `(search or voicing failures in some sections).` **with:**
  > (search or voicing failures in some sections in the Round 5 lab runs; not re-run on the MG-769 freeze build).

### F1. Key verdict passes C major on empty input (missing; add to "Known measurement traps")

- **Problem.** The guide does not warn that the realised-key check passes a C major target with no evidence. Empty or
  flat input gives `defined = false` but the legacy key C major. Plain diatonic material reads as major, so a minor
  brief without tonic emphasis fails. Modal targets are checked by pitch-class set only.
- **Evidence.** `research-review-audit/rev12-construct-checks.md:99-109,117-121,473-475`;
  `src/analysis/brief_adherence.cpp:716-733` (verdict); used by `studio adherence` (`src/cli/studio_adherence.cpp:66`)
  and MCP `evaluate.adherence` (`src/mcp/evaluation_tools.cpp:613,814`).
- **Add after line 78:**
  > - The key check in `studio adherence` and `evaluate.adherence` reads the notes only. A song with no pitched notes,
  >   or a flat chromatic one, reads as C major, so a C major target passes with no evidence. Check that the song has
  >   pitched notes first. Plain diatonic material reads as major: in a minor song, stress the
  >   tonic (long or strong-beat tonic notes and bass). Dorian and other modes are checked by scale set only, never by
  >   tonic.

### F2. Tool route stops at its iteration limit (missing; add to the new AI section, C1)

- **Problem.** The guide does not say that the tool-use route can run out of iterations. In the RP-031 stage 1 run,
  arm B (Claude with tools, `--tool-iterations 2`) ended 6 of 6 cells with `tool.loop_limit`. Those cells count as
  failures. The in-app default is 8 provider calls per loop (range 1-32).
- **Evidence.** `paper/v2/rp031-stage1-commands.md:32,44,50,232-234`; `src/ai/toolloop.cpp:66,190`;
  `include/midigenesis/ai/toolloop.h:52`.
- **Text:** see the C1 section, bullet "Tool budget".

### F3. "Composite" means two different rankers (missing; add to "Known measurement traps")

- **Problem.** The guide says "scores" and "composite" without saying which. There are two: C_W, the weight-profile
  composite (`analyze`, `studio analyze --composite`, campaigns, and the cookbook), and C_F, the fitness composite
  (`studio lab rank --ranker composite`), the equal mean of four of the weakest metrics.
- **Evidence.** `research-review-audit/rev12-construct-checks.md:25-40,157-176,469-472`;
  `src/analysis/analysis.cpp:734-750`; `src/evolution/lab_commands.cpp:427-428`; `src/analysis/ranking.cpp:120-139`.
- **Add after line 78:**
  > - "Composite" names two different rankers. C_W, the weight-profile composite, is the `composite` in `analyze`
  >   output (11 common weights plus genre extras). C_F, the fitness composite, is `studio lab rank --ranker
  >   composite`: the equal mean of melody.leap_recovery, interval.gap_fill, harmony.chord_tone_ratio and
  >   rhythm.accent_alignment, three of them gameable and one read from the plan's own chord map. Say which one you
  >   use. Neither is a quality judgement.

### C1. No AI route, offline default or consent rule (missing; add a section after "The loop")

- **Problem.** The guide is for an AI using MidiGenesis but never names the three routes (in-app Claude, local Qwen,
  Claude Code over MCP/CLI), the MCP tools, or the rules of CLAUDE.md: zero outbound connections until the person
  accepts, recorded cloud consent, an always-announced offline fallback, no silent switch of provider, no automatic
  resend, read/analyse/propose-only role tools.
- **Evidence.** CLAUDE.md "Offline default" and the Round 4 amendment; `docs/guides/ai-composer.md:6-29`;
  `docs/mcp/README.md:8-18,49-54`; `docs/mcp/tool-catalog.md:60-61,96-100`; MCP registry
  (`src/mcp/mgl_tools.cpp`, `evaluation_tools.cpp:814`).
- **Add after line 16:**
  > ## Routes and rules
  >
  > - **Offline first.** The CLI loop above makes no network connection. The studio offers AI first, but contacts
  >   nothing until the person accepts. Consent for a cloud provider is recorded first. A fall back to offline is
  >   always announced. There is no silent switch between providers and no automatic resend of an uncertain request.
  >   See [docs/guides/ai-composer.md](../guides/ai-composer.md) and
  >   [privacy-security.md](../guides/privacy-security.md).
  > - **In-app Claude or local Qwen.** The person connects the provider (File > Connect AI..., or a running LM Studio
  >   server). Role tools are read, analyse and propose only; changes are staged proposals the person approves.
  > - **Claude Code over MCP.** Register the local stdio server `midigenesis_mcp` with `--root` folders. Plan with
  >   `mgl.lint`, `mgl.validate` and `mgl.registers`; compile with `mgl.compile_candidate` (needs
  >   `--grant candidate.write`); check with `evaluate.gate`, `evaluate.metrics` and `evaluate.adherence`. Projects are
  >   addressed by id, never by path. See [docs/mcp/README.md](../mcp/README.md).
  > - **Claude Code over the CLI.** Use the offline commands of the loop above.
  > - **Tool budget.** A tool loop stops with `tool.loop_limit` when it reaches its provider-call limit (default 8).
  >   In the RP-031 stage 1 run, the tools arm at `--tool-iterations 2` hit the limit in 6 of 6 cells. A limit stop is
  >   a failed attempt, not evidence that tools help or hurt; plan-only versus tool use is not yet measured.
  > - **Spend.** Paid calls need a cap the owner approved. Never spend without one.
