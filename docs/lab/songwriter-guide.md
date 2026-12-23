# Songwriter guide for an AI using MidiGenesis (lab draft)

Research draft, 2026-12-02; reviewed 2026-12-09 against build 3190b5597, the frozen build of feature MG-769. It sums up the
lab trials in this folder. These are lab rules, not product documentation. The source of each rule, or that it has
none, is listed in [one table](research-review-audit/small-remainders-1223.md). The lab evidence is metric values only: nobody has listened to the trial songs, so no rule here is a
proven quality gain. Metrics are guards (they warn of a fault), not goals. Special terms are explained in the [list at the end](#short-forms-and-terms).

## The loop

1. **Brief → plan.** Write a plan in MGL, the program's text language for songs (see the grammar, [docs/mgl/grammar.md](../mgl/grammar.md), and the model notes in
   [reference/mgl/model-reference.md](reference/mgl/model-reference.md)). It holds KEY, TEMPO,
   METER, SECTIONs with TYPE and ENERGY, one HARMONY loop (repeated chord sequence) per section type, then TRACKs.
2. **Compile** (turn the plan into notes) with a seed, the start number for random choices: `midigenesis mgl compile song.mgl --seed 1 --out song.mid --project song.mgproj`.
3. **Check guards**: `midigenesis analyze song.mgproj`. Read `hardGatePassed` and `hardGateReasons` (did the song pass the checks it must pass; if not, why) and the metric
   `arrangement.register_collisions` (notes of two tracks too close in pitch). Read the melody metrics with `melodySource` (which tracks they read) and
   `melodyChordFit` (per-track chord fit, strong-beat chord tones and range).
4. **Revise** the plan, not the notes: fix registers (pitch ranges), engines (the program's note writers), theme lengths and section lengths. At most 3 rounds,
   then try another seed.
5. **Hand over for listening.** Render (`midigenesis render song.mgproj --out song.wav`) or give the .mid to the
   person. Only the person can judge how it sounds; the AI cannot, and the lab has no listening results.

## Routes and rules

- **Offline first.** The command-line (CLI) loop above makes no network connection. The studio offers AI first, but contacts
  nothing until the person accepts. Consent for a cloud provider is recorded first. A fall back to offline is
  always announced. There is no silent switch between providers and no automatic resend of a request whose outcome is uncertain.
  See [docs/guides/ai-composer.md](../guides/ai-composer.md) and
  [privacy-security.md](../guides/privacy-security.md).
- **In-app Claude or local Qwen.** The person connects the provider (File > Connect AI..., or a running LM Studio
  server on the same computer). Role tools can read, analyse and propose only; changes are staged proposals the person approves.
- **Claude Code over MCP** (Model Context Protocol, the way an AI assistant calls tools). Register the local server `midigenesis_mcp` (it talks over standard input and output, stdio) with `--root` folders. Plan with
  `mgl.lint`, `mgl.validate` and `mgl.registers`; compile with `mgl.compile_candidate` (needs
  `--grant candidate.write`); check with `evaluate.gate`, `evaluate.metrics` and `evaluate.adherence`. Projects are
  addressed by id, never by path. See [docs/mcp/README.md](../mcp/README.md).
- **Claude Code over the CLI.** Use the offline commands of the loop above.
- **Tool budget.** A tool loop (the model calls a tool, reads the answer and goes on) stops with `tool.loop_limit` when it reaches its provider-call limit (default 8).
  In stage 1 of the paid study RP-031, the arm (test setting) with tools at `--tool-iterations 2` hit the limit in 6 of 6 cells (planned runs). A limit stop is
  a failed attempt, not evidence that tools help or hurt. At a limit of 6, with the plan checker as a tool, 54 of 60
  attempts gave an accepted plan, against 35 of 60 direct attempts with one repair (study T1). That cost about three times as much per
  attempt. In a later study, up to three direct attempts did about as well for less money. Nobody has compared how the songs sound.
- **Spend.** Paid calls need a cap the owner approved. Never spend without one.

## Form and harmony

- Sections run in order from bar 1. Give every section at least 8 bars unless it is an intro or outro.
  Algorithmic form engines (names that start with `af_`, written `af_*`) fail on sections shorter than 5 bars ([engine-cookbook](engine-cookbook.md)).
- Use 4-bar harmony loops per section type (verse, pre, chorus, bridge). Section lengths should be multiples of
  the loop length.
- Contrast comes from harmony, register and density (how many notes) between sections. `ENERGY a TO b` scales the velocity (loudness value) of
  every note in the section along the ramp (0.5 is neutral). `TENSION` shapes engine notes: their dynamics, and a share of
  tension or stable tones. `CADENCE` (a closing chord step) shapes the engine notes of its bar. `DEVELOPMENT` changes every second
  statement of a theme. `VARIATION` moves engine notes to neighbouring chord tones. `VOICING` reshapes the chords of engine
  tracks that play chords (at build 3190b5597 it was only recorded). See [docs/mgl/grammar.md](../mgl/grammar.md). The lab trials predate these changes
  and did not measure them.

## Melody

- In the lab cookbook the lead (melody) engine moved the score most (+0.06 to +0.19; other parts mostly under 0.05). That
  score is the mean of two numbers: the composite of the weight profile (C_W, see the traps below) and a lab role score. It is a metric
  guard, not a quality result.
- **Writing the melody yourself (THEME/PHRASE): the lab plans met the fit guards when:**
  - The theme is exactly as long as the harmony loop. Without `FOLLOW`, a THEME repeats unchanged at a fixed pitch and
    ignores chord changes. The lab's 3-bar hook (the catchy main phrase) over a 4-bar loop reached 49% strong-beat chord fit. `FOLLOW HARMONY
    main SNAP` moves strong-beat notes to chord tones; `FOLLOW HARMONY main TRANSPOSE` moves the theme with each
    chord root. The lab did not measure FOLLOW.
  - Strong beats (1 and 3 in 4/4, 1 in 3/4) land on chord tones (notes of the chord). Weak eighths take steps, passing and neighbor
    tones (short notes between or beside chord tones).
  - Lab rule of thumb (not calibrated, not tested by listening): about 60-75% of moves are steps. Drafts that
    outline chords come out near 0.3 stepwise; repetitive engines reach about 0.9.
  - Switch themes per section on one track with `IN CHORUS { THEME HOOK }`, or use one track per theme with
    `SECTIONS`. Lab rule of thumb, not tested by listening: a chorus peak note above every verse note.
  - Count durations per bar: every bar must sum to the meter (for example four quarter notes in common time).
- **Letting an engine write the melody:**
  - Prefer phrase and motif engines: `antecedent_consequent`, `motif_sequence_up`, `motif_interpolation`,
    `motif_interval_contraction`, `phrase_compound_period`.
  - Always set REGISTER. Without it `contour_arch` spanned the note numbers MIDI 36-96, five octaves.
  - By default the motif and phrase engines ignore chords: the lab sweep found 43-60% strong-beat chord tones
    whatever the other parameters. `PARAM chord_snap = 1` moves their strong-beat notes to the nearest chord tone in
    the register (MG-621). The sweep predates it, so the lab has no value for it.
  - For a chord-fitting engine melody use `ENGINE search_cadence_target; PARAM phrase_bars = 4; DENSITY 0.55`
    (strong-beat chord tones 0.95, stepwise 0.67). `phrase_bars = 3` in 3/4 failed in the lab sweep; MG-621 fixed it, not re-measured ([params/REPORT.md](params/REPORT.md)).
- Don't trust "more is better" on melody metrics. Repetitive stepwise noodling scores highest on motif recurrence (repeated short patterns) and
  stepwise ratio; the L-system and cellular-automaton engines (rule-based pattern makers) do this. Check interval entropy (variety of melody steps, at least 0.5) and range
  together.

## Arrangement and registers

- Plan registers for the whole mix, not part by part. This synthwave layout cut clashes from 0.66 to 0.11:
  bass A1..A2, pad and chords C3..G4, lead C4..C6, arpeggio A5..A6.
- Accompaniment engines need a register of at least an octave (`gen.bad_range`). Texture engines (`at_*`) such as
  `at_ostinato_development` need at least 24 semitones (`accompaniment.infeasible`), and so do the groove engines
  such as `gv_ghost_variation` (`groove.infeasible`). Bass engines of the `bi_*` group need at least 15 semitones
  (`bass_interaction.infeasible`). The names in brackets are the error codes you see otherwise.
- The gate checks each track against its instrument range. The range comes from PROGRAM, or from the role default when the program is
  not a catalogued instrument. It holds whatever REGISTER says. A note outside it fails the gate; `hardGateReasons` names
  the track, the range and its source. Keep REGISTER inside the instrument range.
- The product melody metrics merge every LEAD-role track into one line (the highest note at each onset).
  `melodySource` in the `analyze` output names the tracks used. Check each melody track's own fit in
  `melodyChordFit`.
- Mute drums in intros (`IN INTRO { MUTE }`). Switch the drum engine per section (`IN CHORUS { ENGINE drums_rock }`)
  to change the chorus groove. The effect on perceived lift (the chorus feeling bigger) is untested.
- Engines to avoid in full songs: `cpx_contrary_motion`, `vl_register_aware`, `vl_contrary_outer`,
  `cnf_fugal_exposition`, `expect_phrase_arch`. They failed to find notes or chord spacings in some sections in the Round 5 lab runs
  and were not re-run on the MG-769 freeze build.

## Per-genre starting points

See the [engine cookbook](engine-cookbook.md) shortlists, and the worked songs in [songs/](songs/) (lofi, pop,
synthwave, folk waltz) and [songs2/](songs2/) (boom-bap, cinematic, neo-soul, deep house). In songs2, collisions were 0.02-0.04 after whole-mix layouts, e.g. a neo-soul string pad above the vocal at G5..G6.

## Known measurement traps

- `analyze` without `--weights` uses the weight profile (how much each metric counts) of the project's preset. An MGL-compiled song or an imported MIDI file
  records no preset, so it is scored with the default progressive_trance profile and `profileNote` says so. Pass
  `--weights <preset>`. Most preset profiles are derived or neutral (`basis`). They are uncalibrated guards.
- `longform.theme_recurrence` counts the share of sections that contain any note of a recorded THEME. Engine-only
  songs report it as unknown. It shows that a theme is present, not that it is a good or recognisable theme.
- `generate --prompt` runs the offline planner, never a model. A genre word from the alias table picks the preset, and a stated key and tempo are used. Anything not stated gets an announced default, and other wording has little effect. Use MGL or `--preset` for real control (src/cli/main.cpp:133-136, 207-220).
- The key check in `studio adherence` and `evaluate.adherence` reads the notes only. A song with no pitched notes,
  or a flat chromatic one, reads as C major, so a C major target passes with no evidence. Check that the song has
  pitched notes first. Plain diatonic material reads as major: in a minor song, stress the
  tonic (long or strong-beat tonic notes and bass). Dorian and other modes are checked by scale set only, never by
  tonic.
- "Composite" names two different rankers (ways to put songs in order). C_W, the weight-profile composite, is the `composite` in `analyze`
  output (11 common weights plus genre extras). C_F, the fitness composite, is `studio lab rank --ranker
  composite`. It is the equal mean of melody.leap_recovery, interval.gap_fill, harmony.chord_tone_ratio and
  rhythm.accent_alignment. Three of them are gameable (a bad song can score high) and one is read from the plan's own chord map. Say which one you
  use. Neither is a quality judgement.

## How to make the best MIDI files (exploratory)

Every tip below is **exploratory**. It comes from the paid runs of December 2026. It says which settings finish songs
and what they cost. It does not say which songs sound better: nobody has listened to them. All runs used
`claude-opus-5-5`. Counts from different runs are never added together. "Finished" means that the song was saved or the plan
was accepted.

| Tip | Run record |
|---|---|
| **Use medium or high effort for a full AI song, not low.** Plans accepted on the same 30 briefs: low 19, medium 28, high 30. The medium runs came first, so effort is mixed with time. | RC1 arm C and block R-4: [xc13-tables.md](research-review-audit/xc13-tables.md) Section 4 |
| **If a song stops at the plan step, change the brief, not the seed.** With an 8,192-token plan limit, 32 of 136 songs stopped because the plan was too long. Five of the 20 briefs caused 26 of the 32 stops. | MIDI batches M0-M4: [b6-plan-token-failures.md](research-review-audit/agents-1210b/b6-plan-token-failures.md) Sections 1-2 |
| **Declare every name the plan uses, and take instruments from the catalogue.** `mgl.sem.unknown_reference` was the most common reason for refusing a plan written without tools, and `mgl.arr.unknown_instrument` was frequent too. When the model gives ten short plans, plain syntax errors (`mgl.parse.unexpected_token`) come first. | RC1 arms A, D and D2: [a1-rc1-analysis-status.md](research-review-audit/agents-1210/a1-rc1-analysis-status.md) Section 3.3 |
| **Let the model check its plan with tools, and give it enough turns.** With 6 tool turns, 54 of 60 plans were accepted, against 35 of 60 without tools, at about twice the cost per accepted plan (0.393 against 0.190 USD). With 2 turns none of 30 was accepted. This is a plan test, not a full-song test. | Study T1: [t1-report.md](research-review-audit/t1-report.md); RC1 arm B: [a1-rc1-analysis-status.md](research-review-audit/agents-1210/a1-rc1-analysis-status.md) Section 3.2 |
| **Do not expect role tools to finish more full songs.** With tools 33 of 40 songs finished, without tools 32 of 40. This says nothing about how the songs sound. | Lane O: [exploratory-closeouts.md](research-review-audit/lanes/exploratory-closeouts.md) Section 2 |

Still open:
- Whether 12 tool turns give better songs than 6. In study T1b more plans were accepted with 12 (60 of 60 against 52 of 60, medium effort) at a similar cost per accepted plan; nobody compared the songs.
- Whether role answers should get 1,500 tokens instead of 400. Study T2 stopped after 6 of 24 blocks on an unfrozen
  build. Fewer role answers failed at 1,500 (the failed share was 0.45 lower, 90% interval 0.32 to 0.58). But the study's
  own rule for recommending it was not met ([t2-analysis.md](research-review-audit/agents-1210b/t2-result/t2-analysis.md),
  tables T2-T2 and T2-T3).
- Which songs people prefer.

**What it costs.** A finished AI song on the frozen build cost about 0.70 USD (99 songs, 0.55 to 0.91). It was about 0.77
USD counting the failed tries ([b6-plan-token-failures.md](research-review-audit/agents-1210b/b6-plan-token-failures.md)
Section 5). The staged route was measured once: one song cost 0.93 USD. Scaled from that one song, a 4-track EP would
cost about 3.7 USD and a 10-track album about 9.3 USD; neither was measured. Plan with these, not with the older
estimates in the planning notes, which are about 4 to 9 times too low. **Make an EP before an album.** Source:
[song-and-album.md](reference/guides/song-and-album.md) ("Budget"). The dry run shows a far higher worst case; the cap
must cover it, and no paid run starts without an approved cap.

## Merged from docs/lab/prompt-kit/README.md (RP-223 wave 1, 2026-12-10)

This section holds the full text of `docs/lab/prompt-kit/README.md` as it stood before RP-223 wave 1; that file now only points here. Headings are moved two levels down and relative links are rewritten for this folder; nothing else changed.

### Prompt kit for pilots P1/P2 (lab draft, 2026-12-02)

Research draft for the stages in [production-strategy.md](production-strategy.md). Nothing here is wired into
the product and nothing was sent to a provider; token figures are estimates from prompt sizes and MG-607 averages.
Rules come from [songwriter-guide.md](songwriter-guide.md), the song trials ([songs/TRIAL.md](#merged-from-docslabsongstrialmd-rp-223-wave-1-2026-12-10),
[songs2/NOTES.md](songs2/NOTES.md)), [mcp-trial.md](mcp-trial.md) and the literature implications L1-L15
([literature-llm-composition.md](literature-llm-composition.md)).

| file | stage | provider | output |
|---|---|---|---|
| [01-album-bible.md](prompt-kit/01-album-bible.md) | album bible | Claude (Qwen 2nd opinion) | JSON `mg.lab.album_bible/1` |
| [02-tracklist-arc.md](prompt-kit/02-tracklist-arc.md) | track list and arc | Claude + offline re-order | JSON `mg.lab.track_list/1` |
| [03-s0-song-spec.md](prompt-kit/03-s0-song-spec.md) | S0 song spec | Claude (Qwen variants) | JSON `mg.lab.song_spec/1` |
| [04-s1-mgl-plan.md](prompt-kit/04-s1-mgl-plan.md) | S1 MGL plan | Claude (Qwen variants) | MGL 1 text |
| [05-s2-hook-themes.md](prompt-kit/05-s2-hook-themes.md) | S2 hook and themes | Claude 2 + Qwen 2 | JSON `mg.lab.themes/1` -> THEME lines |
| [06-s5-critique-diff.md](prompt-kit/06-s5-critique-diff.md) | S5 critique | Qwen first, Claude final (tools) | JSON `mg.lab.mgl_diff/1` |
| [07-pairwise-judge.md](prompt-kit/07-pairwise-judge.md) | S7 judge | Qwen both orders, Claude tie-break | JSON `mg.lab.judge/1` |
| [test-protocol.md](#merged-from-docslabprompt-kittest-protocolmd-rp-223-wave-1-2026-12-10) | P1/P2 protocol | | |

#### Conventions used in every file
- Placeholders are `{{NAME}}`. Every prompt forbids artist imitation and copied music.
- Qwen gets **facts in the prompt** (it made 0 tool calls in MG-607) and must fit its 8,192-token context.
  Claude may use the role's curated tools ([role-toolsets.md](engineering/rounds/round4/role-toolsets.md)) but also gets the
  facts, so tools confirm rather than discover.
- Output is JSON or MGL only; the harness turns JSON into MGL. Every stage has offline guards, then at most 1
  repair turn (2 per theme in S2) whose message names the check, the location, the measured value and the
  required value.
- Metrics are alarms with bands, never targets. Nothing in the kit claims musical quality; only owner listening does.

#### Compared with the current product prompts

| product prompt (source) | what it does | gap against the kit | what would change |
|---|---|---|---|
| MGL plan, MG-593 (`src/orchestration/llm_song_plan.cpp`, `systemPrompt`) | asks for COMPOSITION, KEY, TEMPO, METER, 1-64 SECTIONs; HARMONY and TRACK optional; appends `mgl::modelReference()`; max 4096 output tokens | no spec layer before MGL (L1); no section floor, loop rule, register layout, avoid list or engine limits; harmony/tracks optional; the draft keeps title, key, tempo, meter and sections | split into K3 spec + K4 plan; add the 7 plan rules and engine limits; require HARMONY and TRACK with REGISTER |
| MGL plan repair (`llmPlanRequest`) | lists rejected `code at where` | the message text and required value are dropped, so the model guesses the fix | K4 repair wording: check, where, found, required |
| Lead composer form (`lead_composer.cpp`) | JSON form types with relative weights and energy shape | weights, not bar counts; no loop or section-length rules | K3 `form` with bars, loop-divisible lengths |
| Melody specialist (`melody_specialist.cpp`) | 1-4 hooks as scale degrees and rhythm filling given bars; 600 output tokens | no chords given, so no strong-beat chord-tone rule; no stepwise band, loop-length, contour or chorus-peak rules | K5: chord-per-beat slots injected, 7 checked rules, per-theme repair |
| Critic and analysts (`specialist_util.cpp` `providerCommentary`, `independent_critic.cpp`) | <= 600-char commentary on findings JSON | prose, not executable (L4); no citation of facts; critic tool set cannot propose or validate MGL | K6: MGL statement diff citing fact ids; add `mgl_validate` to the critic set or route the diff to a planning role |
| Role tool guidance (`role_tool_session.cpp`) | inspect, measure, check draft, propose, answer | good for Claude; Qwen skips tools entirely | K6 facts block for both; Claude keeps the tool order |
| Context payload roles (`src/gui/ai_connection.cpp`) | one `mg.role.result` per region | no stage guards beyond schema | stage guards from K4-K6 before staging |
| Benchmark real arm (`comparative_benchmark.cpp`) | one-shot full MGL piece, 32-128 bars | this is the P2 one-shot baseline | keep as the control arm |
| (none) | no album bible, track list, arc or pairwise judge prompts | missing (EP-8, EP-10) | K1, K2, K7 |

Engineering items this kit depends on or motivates: EP-2 (theme length warning), EP-4 (fit metric), EP-5 (anti-
gaming guards), EP-7 (MGL to candidate), EP-9 (cross-track motifs), EP-10 (judge), EP-18 (songwriter guide as role
prompt text), EP-20 (melody metrics over all melody tracks), EP-21 (gate reasons). Until those land, the lab
helpers (`songs/fit.py`, `songs2/melody.py`, `songs2/collide.py`, the `build.py` theme checker) compute the facts.

## Merged from docs/lab/prompt-kit/test-protocol.md (RP-223 wave 1, 2026-12-10)

This section holds the full text of `docs/lab/prompt-kit/test-protocol.md` as it stood before RP-223 wave 1; that file now only points here. Headings are moved two levels down and relative links are rewritten for this folder; nothing else changed.

### Test protocol for P1 and P2

No provider call runs until the owner sets a new cap (shared cap ~9.5 USD left). Every Claude call goes through
the product's consent, budget reservation and pause machinery or, in a lab harness, a hard pre-call cap check.

#### Fixed inputs
- **Briefs (P2, 6):** reuse lab trial briefs so offline H/E baselines exist: lofi study beat; upbeat pop with a
  catchy chorus; synthwave night drive; 3/4 folk waltz; neo-soul ballad with 9ths and 11ths; deep house groove with
  a vocal-like hook. One line each, no artist names.
- **EP (P1, 4 tracks):** one album brief, frozen once the K1 bible is owner-approved; the K2 track list frozen too.
- **Seeds:** 1, 2, 3 for every compile. Provider sampling: temperature 0 where the API allows (Qwen in LM Studio:
  temperature 0, fixed seed 7), otherwise record the setting.
- **Versions:** git commit, MGL schema hash, kit file hashes, model ids (Claude: newest Opus as connected;
  Qwen: `qwen/qwen3.8-27b`).

#### Arms
- **P1:** EP through K1-K7: Claude for K1-K4, K5 options A/B and the K6 final pass; Qwen for K5 options C/D, K6 first
  passes and K7.
- **P2 (per brief):** (a) plan-first K3->K4 vs one-shot (`comparative_benchmark` real-arm prompt); (b) AI hook (K5)
  vs shortlist engine lead; (c) Claude vs Qwen running K3+K4. Same seeds, same guards.

#### Log per call (JSON lines, no raw transcript unless the owner opts in)
stage, arm, brief id, provider, model, request digest, input/output tokens, USD (reported or estimated, marked),
wall time, tool calls, repair turns, guard results (each check: pass/fail, value), accepted yes/no, failure code.

#### Log per song
compile errors per seed; gate pass and reasons; register collisions; per melody track stepwise, entropy, range,
strong-beat CT; section contrast; S6 rounds used and which facts moved; judge verdicts both orders and flips;
total Claude USD; owner blind A/B result (later, separate sheet, order-balanced, key kept apart).

#### Success readings (descriptive, not quality claims)
- Guard pass on first try and after repair, per stage and provider.
- Plan-first vs one-shot: gate pass rate on 3 seeds, compile errors, length vs spec.
- AI hook vs engine lead: strong-beat CT, bands met; owner preference only from blind A/B.
- Judge flip rate per provider (stop using a judge above 0.3).
- Cost per song vs the 0.10-0.25 USD estimate.

#### Budget per run (to be confirmed by the owner)
| run | Claude calls | Claude cap | Qwen calls |
|---|---|---|---|
| P1 EP (4 tracks) | ~4 album-level + 5-7 per track (~25-30) | 1.50 USD hard stop | ~60 |
| P2 (6 briefs x 3 arms) | ~18-24 (K3+K4 with 1 repair, one-shot control) | 1.00 USD hard stop | ~50 |
Stop rule: when 80% of a cap is reserved, finish the current song offline and report; never auto-resend an
uncertain request.

## Merged from docs/lab/songs/TRIAL.md (RP-223 wave 1, 2026-12-10)

This section holds the full text of `docs/lab/songs/TRIAL.md` as it stood before RP-223 wave 1; that file now only points here. Headings are moved two levels down and relative links are rewritten for this folder; nothing else changed.

### MGL song trial 1: AI-written melodies vs engine melodies (2026-12-02)

The research lead (Claude Code, acting as the AI songwriter, offline, no provider spend) wrote four songs from
briefs as MGL plans, compiled them with the Release CLI and revised them from the numbers. Each song has two
versions with identical accompaniment: **H**, melody written note by note as THEMEs; **E**, melody from the top
cookbook lead engine with a REGISTER. Reproduce: `python -I docs/lab/songs/build.py out/songs-2026-12-02`.
Seed-1 MIDI files are in [midi/](songs/midi/). Metrics are estimates, not judgements; nobody has listened yet (a blind
set is in `out/listening-songs-2026-12-02/`).

| song (brief) | ver | stepwise | interval entropy | lead strong-beat chord tones | register collisions | gate |
|---|---|---|---|---|---|---|
| lofi_window_seat (lofi study beat) | H | 0.70 | 0.51 | 1.00 | 0.22 | pass |
| | E `antecedent_consequent` | 0.52 | 0.70 | 0.77 | 0.31 | pass |
| pop_paper_planes (upbeat pop, catchy chorus) | H | 0.81 | 0.55 | 0.99 | 0.37 | pass |
| | E `motif_interval_contraction` | 0.62 | 0.64 | 0.69 | 0.37 | pass |
| synthwave_night_drive | H | 0.77 | 0.44 | 1.00 | 0.11 | pass |
| | E `motif_interpolation` | 0.78 | 0.49 | 0.44 | 0.13 | pass |
| folk_hill_road (3/4 fiddle waltz) | H | 0.89 | 0.48 | 1.00 | 0.13 | pass |
| | E `motif_interval_contraction` | 0.72 | 0.62 | 0.49 | 0.09 | pass |

Means over seeds 1-3. **Caveat (found in songs2):** the product melody metrics (stepwise, interval entropy) read only the first LEAD-role track, so for H versions they describe the verse theme only; strong-beat chord tones come from fit.py and cover every lead track. "Strong-beat chord tones" comes from [fit.py](songs/fit.py) (beats 1 and 3 in 4/4, beat 1
otherwise), a lab prototype of a melody-chord fit metric.

#### What happened, in order

1. **First drafts of the AI melodies were arpeggios.** Writing chord tones everywhere gave stepwise ~0.30. Rewriting
   with chord tones on strong beats and steps or passing tones on weak eighths raised stepwise to 0.70-0.89 and kept
   strong-beat fit at ~1.0. An AI writing melodies should be told this rule explicitly.
2. **THEMEs loop blindly.** A THEME repeats verbatim through its section at fixed pitch and does not follow the
   harmony. The corpus pop song's 3-bar hook over a 4-bar loop lands on chord tones on only 49% of strong beats.
   Themes must be exactly as long as the harmony loop (or a multiple of it).
3. **Register planning decides clashes.** Setting registers part by part made synthwave clashes worse (0.46 to 0.66);
   a whole-mix layout (bass A1..A2, pad and chords C3..G4, arpeggio A5..A6, lead between) cut them to 0.11.
   Accompaniment engines refuse ranges of about an octave or less (`gen.bad_range`); `bi_*` bass engines need at
   least 15 semitones (`bass_interaction.infeasible`, with a helpful hint).
4. **An engine lead without REGISTER sprawls**: in the corpus pop song `contour_arch` spans MIDI 36-96.
5. **`longform.theme_recurrence` reads 0 for every MGL song**: the metric counts notes tagged with a project motif,
   and the MGL compiler does not tag theme notes (nor register themes as motifs). It should be unknown, and it is in
   the default composite weights, so MGL songs are penalized. Lab note for the Round 5 backlog (R5-E).
6. **Unrealized constructs**: ENERGY ... TO, VARIATION, DEVELOPMENT, VOICING and CADENCE goals are recorded or
   validated but not generated; an AI should not rely on them (the compiler says so in notes).

#### Open questions for listening

- Do the AI-written melodies (higher chord fit, more stepwise) sound better than engine melodies, or just safer?
  Folk H at 0.89 stepwise may be too smooth.
- The owner's first ratings (pairs 01-04) agreed with the metrics in only 1 of 3 decisive pairs; the AI should treat
  metrics as guards (gate, collisions, chord fit), not as the goal.

> 2026-12-05: the listening set (`out/listening-songs-2026-12-02/`, its answer key) and the build output
> (`out/songs-2026-12-02/`) were deleted by owner decision (disk cleanup). The committed text and numbers here stand;
> the songs can be rebuilt with `build.py` (new runs keep every song under `out/experiments/`, RP-185).

## Short forms and terms

This list was added on 2026-12-22 for the guide itself. The merged parts above keep their own wording.

| Term | Meaning |
|---|---|
| MG or RP and a number | an engineering feature or a research work item of this project |
| RC1 | release candidate 1, the frozen version of the program (build 3190b5597) |
| arm; block; cell | a test setting; a planned group of runs; one planned run |
| T1, T1b, T2, lane O, M0-M4, R-4 | names of single paid studies or groups of runs; the linked reports describe them |
| effort | a setting of the Claude model: how much thinking and text it spends on an answer |
| token | the unit in which a language model's text is counted and paid; a short word is about one token |
| preset; profile | a named set of start values, for example for one genre; the weights of the metrics for that genre |
| strong beat | the beats that carry the accent |
| stepwise | the share of melody moves that go to a neighbouring note (one or two semitones) |
| semitone | the smallest step on a keyboard; twelve make an octave |
| A1, C4, G6 | note names with the octave number; a higher number is a higher octave |
| adherence | whether the song has what the request asked for (key, tempo, form) |
| P1, P2; K1 to K7; S0 to S7 | in the merged parts: pilot studies; the prompts of the kit; the stages of [production-strategy.md](production-strategy.md) |
