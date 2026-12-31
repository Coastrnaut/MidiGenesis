# Engines guide

MidiGenesis composes with deterministic algorithmic engines that are always available offline. Optional language
models (Claude over the official API, or a local OpenAI-compatible server) can plan a piece. The engines then write most of
its notes; a plan can bring its own melody (`THEME`) and exact notes (`PATCH`). In the song factory the model writes the
notes itself. Nothing on this page needs a network connection.

## Algorithmic strategies

The catalog holds <!--count:strategies-->299 strategies; each is a distinct, versioned, parameterised generator with
roles, parameter ranges, provenance and a fixture hash. `midigenesis catalog` lists them as `id`, `category`, version
and name, `midigenesis catalog ID` describes one and runs it on the catalog fixture, and `midigenesis strategies`
searches them by text, category, role and seed policy. The full table is in the
[strategy catalog](../../tests/resources/generated/reference/catalog/strategies.md). The families are melody and phrase, harmony and voice
leading, counterpoint and canon, rhythm, drums and groove, bass, accompaniment and arpeggio, mathematical and
generative (sequences, Markov chains, cellular automata, L-systems), minimalism, spectral and texture, and form,
energy, orchestration and expression.

Pick a strategy for a role when composing with `generate --strategy ROLE=ID[,ROLE=ID]`, or preview one with
`midigenesis preview ID`.

```console mg-verify host=windows,linux,macos
$ midigenesis generate --preset techno --form a:8 --seed 4 --strategy lead=contour_wave --out lead.mid
wrote lead.mid bars=8 ...
...
track lead strategy=contour_wave notes=...
```

Brass, guitar and winds each have three strategies written for the instrument: section hits, chorale and call and response;
strummed, picked and voiced chords; thirds and sixths, runs and breathed phrases. `--strategy brass=own` (or `guitar=own`,
`winds=own`) picks the first of them instead of the general chord or melody strategy that a genre names for the part.
`midigenesis strategies --role brass` lists them.

## Genre presets and profiles

`--preset` accepts <!--count:presets-->59 genre profiles: 10 historical presets (such as `progressive_trance`, the
default, `techno`, `ambient`, `classical` and `jazz`) and newer profiles, each with its family, metre, tempo range,
form and the strategy for each role. `midigenesis presets` lists them (id, family, metre, default tempo, name).

```console mg-verify host=windows,linux,macos
$ midigenesis presets
progressive_trance	electronic	4/4	128	Progressive trance	historical
...
folk_waltz	acoustic	3/4	96	Folk waltz
...
59 presets
$ midigenesis generate --preset folk_waltz --form verse:8 --seed 2 --out waltz.mid
wrote waltz.mid bars=8 ...
```

A profile's parameters are widely taught, generic stylistic conventions chosen as starting points. They are not
definitions of a genre, none is modelled on an artist, composer, work or recording, and no claim of authenticity or
listening outcome is made. Every pair of profiles differs in several descriptor fields (family, metre, tempo band,
groove, harmony grammar, form, roles and engines). Section energies come from the section label (for example `intro`
0.3, `verse` 0.5, `chorus` 0.8, `drop` 0.95), and a role sounds only in sections whose energy reaches its threshold.
`generation_settings.json` in every bundle records which strategy played each role, for example
`"lead": "contour_arch"`. More detail: [genre profiles](#genre-profiles-mg-250).

## Forms

`--form` takes either explicit sections (`verse:8,chorus:8`) or the id or alias of one of 108 arrangement templates
(8 historical ones such as `pop`, `rock` and `jazz_aaba`, and 100 newer ones such as `song_radio_single`,
`dance_club_extended` or `song_waltz_ballad`); AI plans use the same names. A template section is
`label:bars:energy:ROLES`: energy (0..1) drives the section's intensity and ROLES lists the roles that play (D drums,
B bass, K piano, C chords, P pad, S strings, A arpeggio, G guitar, L lead, W winds, R brass, X percussion). Each
template declares a duration window between 1 and 20 minutes at its nominal tempo; other tempi scale the length.
Templates are generic form conventions; none reproduces the structure of a specific song or recording. More detail:
[arrangement templates](#arrangement-templates-mg-251).

## Drums that follow the other parts

Off unless you ask for it. The kicks then land with the bass (or on the chord changes where the bass rests), and the
fill at the end of a section fits the other parts. Ask for it with `midigenesis generate ... --drums-follow-parts`, with
the box **Drums follow the other parts** in *Generate > Compose...*, or, for an assistant, with
`drums_follow_parts: true` in the tool `song.compose_draft`. The same request gives the same song on every route; the
tool's revision rounds may then change notes, as in any song.

## Determinism, seeds and reproduction

- All randomness comes from xoshiro256** streams seeded through SplitMix64, integer arithmetic that
  gives the same stream with any compiler (`test_core_model`, cross-checked by the Python oracle
  `oracle.rng_reference`). No standard-library distributions are used. Time is measured in integer ticks.
- The same request and `--seed` produce byte-identical MIDI with the same build: the same compiler
  version, compiler flags and floating-point mode. The generators call no platform maths function whose last
  digit may differ: sine, logarithm, exponential, power and the others go through the program's own portable
  functions (`mg::pmath`, MG-1246 and MG-3786; checked by `governance.portable_math_calls`). A different compiler
  or other flags can still change a result in other ways, such as the order in which a call's arguments are
  evaluated (checked for random draws by `governance.rng_draw_order`), so MIDI from a different build is not
  claimed to be identical.
  Cross-compiler results are tracked by the Round 6 E01 determinism census
  ([experiments](../lab/round6/experiments-r6.md)) and mismatch item 16
  ([paper-code mismatches](https://github.com/Coastrnaut/MidiGenesis/blob/4dfaf356b78affcf3ca07da1acbfccd75ec0a216/docs/lab/round6/paper-code-mismatches.md)). Changing only the seed gives a
  different piece in the same style.
- `generation_settings.json` stores the full request, the engine version, the catalog hash and
  `midiSha256`. `midigenesis reproduce <bundle>\generation_settings.json` composes the song again and exits
  0 with `identical: ...` only when the canonical MIDI matches (`cli.reproduce` test). Otherwise it prints
  `not reproduced: <reason>` and exits 5.
  The file also says what the seed covers (`seedScope`), which model wrote the plan if one is known (`modelRequest`) and which
  plan was compiled (`plan`), as three separate entries. The seed never covers what a model answers.
- Release builds are reproducible: two clean rebuilds gave identical `mg_core.lib` and `midigenesis.exe`
  (MG-004).

## Prompts

`generate --prompt` turns text into a request with an offline, rule-based parser. Explicit options such as
`--preset`, `--tempo` and `--key` override what the parser reads from the text. The command-line tool never contacts
a model, and its output always reports `engine=algorithmic`.

- **Genre.** One alias table maps words to presets: whole words only, case ignored (`lo-fi`, `Lo Fi` and `LOFI`
  read the same). When several phrases match, the earliest wins, then the longest; the others are reported as "also
  matched". With no genre word the default `progressive_trance` is used and a notice says so.
- **Key.** A note letter with an optional accidental and a mode ("E minor", "B-flat", "C-sharp dorian"), or a bare
  capital tonic after "in", "key" or "key of" ("in E" is E major).
- **Tempo.** A number with a unit or tempo word ("120 bpm", "tempo 140"); a range is read as its midpoint. Without a
  number, words such as "slow" or "fast" choose the tempo ("slow trance" plays at 80 BPM). Tempi outside 40-200 BPM are
  clamped, and the line says so.

The command always prints the key and tempo it used and why. `midigenesis aliases` lists the alias table and
`midigenesis aliases --resolve "TEXT"` shows how a prompt is read without generating. More detail:
[prompt aliases](#reference-prompt-aliases-which-words-choose-a-preset).

## Generator pipelines

A pipeline chains catalog strategies and transformations as a JSON document: generate a melody with one strategy,
develop it with motif transforms (transpose, invert, retrograde, augment, sequence and others), let a bass follow it on
chord tones, or take the rhythm of a drum pattern with the pitches of a melody. Pipelines are data, no code is loaded,
and the result is deterministic for a given document and seed. A pitch outside 0..127 is an error, never clamped
silently. Run one with `midigenesis pipeline PIPELINE.json [--seed N] [--project FILE.mgproj] [--out FILE.mid]
[--json]`; with `--project` the outputs go to that project's tracks (the project file is not modified), and a
change of locked material is refused: a locked track, section or region lock. Locked notes are kept. In a new song a pad or
bass line that stays on one pitch for more than four bars is repaired; `--no-guard-pad-bass` keeps it. More detail: [generator pipelines](#generator-pipelines-mg-254).

## Metrics

Metrics are explained estimates of measurable properties of a score: pitch and interval statistics, harmony, voice
leading, tension, rhythm, groove, texture, form, development, expression, originality and prompt adherence. They are
not judgements of taste or quality. The registry holds <!--count:metrics-->153 metrics. `midigenesis analyze FILE`
reports the baseline metrics with an explanation each, a composite score against a genre weight profile and a
structural validity check; `--all` reports every metric. Unknown metrics are left out of the composite, never counted
as zero. In the studio, the Evaluation view shows self-similarity, tension and energy curves. More detail:
[metrics](#reference-metrics).

## Engine limits

Each engine has a measured minimum section length (in bars) and a minimum register span; below them it fails with an
error such as `gen.bad_range`. `midigenesis catalog ID` prints both limits for one engine. When an engine fails for one
track in one section, MGL compile and `midigenesis generate` try the role's fallback engines and announce the switch
(MGL warning `mgl.compile.engine_fallback`, a `fallback:` line from `generate`); if none succeeds the section stays
silent, also announced. To keep the engine you chose, lengthen the section, widen the track's register, or choose
another engine. Both limits are measured twice (MG-3789): `limits.catalogue` with the engine alone in D minor from bar 1, and
`limits.song` in a section inside a C major song from bar 9; each line ends with the input it was measured on. Trust the larger
one, and expect harmony-dependent engines to fail above both now and then. The full table is in [engine limits](../../tests/resources/generated/reference/catalog/engine-limits.md).

The assistant tools that make or change notes, `evolve.search`, `studio auto run --arm best-of-n`, campaigns, the offline benchmark and
`studio lab arm` add the list `engine_swaps` when this happens. Each entry names the part, the section and its bars, the engine that was
asked for, the engine that played (or `"silent": true`) and the reason. For `song.compose_draft` the list describes the proposed version, after
its review rounds. The assistant tools, the search and best of n also give the number,
`engine_swap_count`: 0 means that every asked engine played, and no number means that nobody looked. Campaign records, benchmark cells,
`studio lab arm`, the other arms of `studio auto run`, `studio auto album` and `studio album add-track` have no number, because experiments compare them with earlier results; there an absent list means that nothing was switched.
A locked track keeps its notes, so it is never in the list and never counted.

These commands give the same list and number:

- `studio plan diff` and `studio plan apply`, `studio song create` (for the song and for each attempt) and `studio song status`.
- `studio analyze --seeds` and `studio metrics --seeds`, as `engine_swaps_by_seed`, with one entry for each listed seed.
- `midigenesis_ws compose`.
- `midigenesis mgl patch`, `mgl fill`, `mgl fix-preview`, `mgl contrast` and `mgl effects`.

Without `--json`, `midigenesis_ws compose`, `mgl fix-preview`, `mgl contrast` and `mgl effects` print one line for each switch, as do
`midigenesis batch` and `midigenesis reproduce`. In `generate`, the line of a track names the asked engine as `strategy=` and, when they differ, the engines that played as `played=`; `silent` stands there when nobody
could write a section. The other commands of `studio lab`, `studio analyze seeds`, `studio analyze seeds-compare` and `studio critique consistency` add the list without a number;
the last three only for the seeds with a switch, so there a missing `engine_swaps_by_seed` means that nothing was switched. In `seeds-compare`
it has one list for each plan, `spec` and `against`; an empty one means that nothing was switched in that plan.
An AI role that checks or proposes a draft gets the list too.

In the studio window a switch is named in the preview of a fix, after a plan is applied in the plan editor or loaded in the composer workbench, when the workbench compares a
proposal, behind the status of a composer session and behind each of its proposals. One message names at most three switches and says how many
more there are.

A saved song keeps the engine that was asked for, not the one that played: the engine of a track, and `engines` in `score.summary`, are the asked
engines. The `engines` in the manifest of an exported package are the engines asked for too. So look at `engine_swaps` in the answer that made the notes. When you open a composer session again to look at it, the studio shows it without
these notices; when you resume it, the notice of its plan is there again.

## Optional language models (off by default)

General-purpose language models can act as planners for MidiGenesis' own engines; see
[API and MCP setup](../mcp/README.md).

- **Providers.** **File > Connect AI...** connects Claude with your key or offers a model on this computer. For the
  advanced settings, in the studio's *Models* panel (*AI providers > Setup*) choose a network mode (*Local only
  (this machine)* or *Approved remote providers (HTTPS allowlist)*), then
  Claude (official API, key in Windows Credential Manager or a key file you keep) or a local OpenAI-compatible server
  such as LM Studio. Accepting a URL does not contact it; each destination and model asks for consent first.
- **What a model does.** *Generate > Compose...* with a prompt sends a minimised, previewable request and receives a
  structured plan (form, harmony, tracks with engine ids from this catalog); the plan is validated, repaired with
  at most one follow-up turn, and composed by the engines. If no valid plan arrives, the offline rule-based planner
  is used instead; there is never a silent switch to another provider.
- **Mock versus real.** Mock providers report the provenance `mock`; they are used only in tests and never count as
  real model results.
- **No neural music models.** MidiGenesis does not ship, download or connect symbolic-music neural models. Old
  requests or projects that name a legacy `neural:*` engine still work: the track's algorithmic fallback plays.
- **SoundFonts / FluidSynth.** None bundled. Audio previews use the built-in oscillator synth by default. A
  user-installed FluidSynth library and a SoundFont approved by SHA-256 can be selected in the studio's instrument
  preview ([professional guide](professional.md)); the command-line tool always uses the oscillator.

## Extension SDK

Extensions are separate executables that talk JSON lines over stdin and stdout. They are never loaded
into the MidiGenesis process.

- Manifest: `<extensions-dir>\<id>\extension.json` with `schema: "midigenesis.extension"`, `id`, `name`,
  `version`, `apiVersion` (currently `1`), `license`, `capabilities` (for example `["generator"]`) and
  `executable`. See [plugins/sample_extension/extension.json](../../plugins/sample_extension/extension.json).
- Protocol: the host sends `hello` and the extension answers with its capabilities and license. Then the
  host sends `generate` with `id`, `start`, `end`, `low` and `high`, and the extension returns
  `{"type":"result","id":..,"notes":[{start,duration,pitch,velocity},...]}`. Finally the host sends
  `shutdown`. See [plugins/sample_extension/sample_extension.cpp](../../plugins/sample_extension/sample_extension.cpp),
  a pentatonic generator.
- A process starts only after an explicit enable; invalid manifests and API versions that do not match are refused,
  and returned notes are validated.
- An extension runs with the rights of your user account and can read your files. On Linux and macOS it starts without
  network access; on Windows the network is not blocked. Enable only extensions you trust.
- The installer copies the sample to `bin\extensions\sample_extension\`. In the studio, **Tools > Extensions...**
  lists the extensions found and enables one, and **Tools > Generate into selected track (extension)** runs an
  enabled extension on the selection.

## Reference: Mutation catalog (MG-277, `mg.mutations.v2`)

Qt-free API: `include/midigenesis/evolution/mutation_catalog.h`. Tests: `tests/unit/test_mutation_catalog.cpp`.

### Count

| | operators |
|---|---|
| Before MG-277 (round-1 MG-089 `Mutation` enum: phrase, rhythm, chord, octave, arrangement, instrumentation) | 6 |
| MG-277 catalog (separate, versioned; round-1 set unchanged and not counted) | **66** |
| by family | motif 19, rhythm 15, harmony 11, arrangement 7, expression 14 |

The round-1 operators, `evolve()` and every evolution / campaign fixture are unchanged.

### Contract

`applyMutation(composition, opId, {track, startBar, bars}, rng)`:

- **Region**: `bars = 0` means the whole piece (start bar must be 0); otherwise bars `[startBar, startBar + bars)`, which must lie
  inside the piece. Region membership is by note onset / chord start.
- **Editable note**: on the target track, track unlocked, note unlocked, onset in the region, onset not inside a
  locked section. **Editable chord**: unlocked, start in the region, not inside a locked section.
- **Track choice** (`track = -1`): the seed picks uniformly among tracks with notes in the region (pitched tracks
  only for pitch / program / controller operators) that have editable material. Harmony operators ignore the track.
- **Single-item operators** pick uniformly by seed among the items that satisfy their precondition.
- **Allowed pitch range**: `[min(role low, lowest editable pitch), max(role high, highest editable pitch)]` within 0..127.
- **Postcondition (generic)**: only the fields in the operator's touch mask change, and only on editable notes or chords
  (program / controller operators change only the target track's program or the controller events in the region).
  Everything else stays byte-identical, including the ids of kept notes. Added notes get fresh ids, lie in the region and
  never start in a locked section. The result passes `validateComposition` without errors.
- **Program change** is refused (`mutation.locked`) when the track has a locked note or any section is locked, because
  the program affects every note. Controller operators skip bars in locked sections.
- **Transactional**: the work is done on a copy, which is then audited and validated. On any error the input is left
  unchanged.
- **Bounds**: O(n log n) per operator on the target track; at most one added note per editable note (pedal: one per
  bar); at most 20 000 notes per track afterwards (`mutation.size_limit`).

Errors: `mutation.unknown_op`, `mutation.bad_target`, `mutation.no_material`, `mutation.locked`,
`mutation.not_applicable` (precondition not met, or the result would change nothing or move material into a locked
section), `mutation.out_of_range`, `mutation.size_limit`, and `mutation.invalid_result` (defensive, internal; never
expected).

### Operators

Exact per-operator postconditions are the `changes` / `preserves` strings of `mutationCatalog()` and the tables
in `specs/277-mg-277-mutation-catalog/spec.md` § Operator postconditions. Each operator is tested for seed
determinism, the generic invariant, an independent postcondition oracle, full-lock refusal and partial-lock
preservation.

- **motif**: transpose_diatonic, transpose_chromatic, invert, retrograde, retrograde_inversion, rotate_pitches,
  swap_adjacent, octave_note, octave_region, contour_expand, contour_compress, step_one_note,
  repeat_previous_pitch, snap_to_scale, snap_to_chord_tone, passing_tone, neighbor_embellish, fragment_repeat,
  sequence
- **rhythm**: shift_later, shift_earlier, split_note, merge_repeated, dot_note, halve_durations, legato,
  quantize_sixteenth, swing_eighths, syncopate, rest_insert, fill_gap, rotate_bar, augment, diminish
- **harmony**: substitute, tritone_substitute, relative_swap, add_seventh, reduce_to_triad, sus4,
  first_inversion, second_inversion, root_position, swap_adjacent, repeat_previous
- **arrangement**: thin_alternate, dropout, octave_double, harmonize_third, pedal_tonic, copy_bar, change_program
- **expression**: velocity_up, velocity_down, crescendo, decrescendo, accent_downbeats, ghost_offbeats,
  humanize_velocity, humanize_timing, flatten_velocity, articulation_staccato, articulation_legato,
  articulation_accent_beats, sustain_pedal, swell_cc11

### Metre and key

- **Beats** are those of the bar a note is in, counted from the start of that bar. The beat is the note value below the
  line: a quarter in x/4, a half in x/2, an eighth in 5/8. In 6/8, 9/8 and 12/8 it is the dotted quarter, so the beats of
  6/8 are eighths 1 and 4. `articulation_accent_beats`, `ghost_offbeats` and `syncopate` use these beats. `syncopate`
  moves a note by a third of a three-part beat and by half of any other beat.
- `swing_eighths` leaves bars with an eighth or a shorter note below the line alone.
- **Keys** are those at the place an operator writes to, so after a key change the new key holds. A chord that is moved or
  copied over a key change gets the Roman numeral of its new place.
- The operators that follow these rules have version 2. In x/4 songs with one key they give the same notes as version 1.
  Songs in 2/2 now vary differently, because their beat is the half note.

### The first operator set is gone

`mg.mutations.v1` can no longer be run. Since MG-1507 the set is `mg.mutations.v2`, and work that is recorded for later names
its set:

- The request that `evolve.refine_keep` returns as `replay` has `operators_version`.
- The `checkpoint.json` of a staged campaign has `operatorsVersion`.

Outputs of seeded searches name the set in `catalog_version`: `studio lab qd`, `lab critique-loop --mode a1`,
`lab critic-ablation` and `lab arm` with A1 or A3 (the last two in `manifest`), and the report of the comparative benchmark.

A request or a checkpoint with another set, or with none, is refused (`mcp.evolve.operators_version`,
`campaign.operators_version`). Start the refinement or the campaign again. Songs made so far stay valid, and
`exportFinalists` still exports the finished songs of such a campaign.

### Limitations

- Moves by a sixteenth are measured from the start of the song. They are grid moves, not accents.
- Roman numerals written by harmony operators (other than `substitute`) are informational labels derived from the
  root and quality.
- Operators are moves for search and editing. They make no claim about musical quality.

## Crossover catalog (MG-278, `mg.crossover.v1`)

Qt-free API: `include/midigenesis/evolution/crossover_catalog.h`. Tests: `tests/unit/test_crossover_catalog.cpp`.
The round-1 MG-090 `crossover` (identical forms and track order only, ids reassigned) is unchanged.

`crossoverWithProvenance(a, idA, b, idB, kind, rng, {track})` returns a child based on parent A, with
note and chord origins, provenance spans and repair notes, or a typed error.

- **Alignment**: ticks per quarter and the meter at every bar must match (`crossover.incompatible`). B is
  transposed by the shortest signed interval between the tonics (-6..+5). When the scale names differ, only the
  tonic is aligned and this is recorded. Each A track pairs with the first unused B track of the same role, in
  order. Each A section maps to the first unused B section with the same label, else to the B section with the
  same index; A bar j of the section maps to B bar (j mod B section length), so B bars tile when B's section is
  shorter. Without a mapping, A bar i maps to B bar i mod (B bars).
- **Kinds**: `section` (each eligible section from B with probability 1/2; at least one from B, and at least one
  from A when A has two or more sections); `phrase` (one phrase of a paired track, where phrases are split by rests of
  at least one quarter note); `rhythm` (in one section, B's onsets, durations and velocities, with A's pitches cycled
  in onset order); `harmonic` (one section's chords from B, with nearby non-chord tones of A's harmonic-role tracks
  snapped to chord tones); `motif` (B's first bar of the paired track placed in one A bar, transposed to A's first
  pitch there, then snapped to A's scale).
- **What is replaced**: only A's editable material (track, note and chord unlocked, onset not in a locked section).
  Bars inside locked sections are skipped. A's identities are kept, and inserted notes get fresh ids.
- **Repair**: clip at the end of the replaced unit, fold by octaves into the A track's role range, shorten or drop
  inserted notes that overlap a same-pitch onset, clamp velocities. Repaired origins are flagged. The child is
  validated before return.
- **Provenance**: one `NoteOrigin` per child note (A: same id, identical unless harmonic repair changed the pitch;
  B: source id, transposition, time shift; rhythm also has the A pitch-source id) and one `ChordOrigin` per chord.
  Metadata `lineage` = `crossover.<kind>(<idA>,<idB>)`; `crossover.spans` holds one line per span.
- **Errors**: `crossover.incompatible`, `crossover.no_material`, `crossover.locked`, `crossover.bad_options`,
  `crossover.unknown_kind`, `crossover.size_limit` (more than 200 000 notes), `crossover.invalid_result`
  (defensive).

## Diversity search (MG-279, research candidates)

Qt-free API: `include/midigenesis/evolution/diversity_search.h`. Tests: `tests/unit/test_diversity_search.cpp`.
These are opt-in research candidates. The default composition and evolution paths do not call them.

- **Novelty archive** (after Lehman & Stanley 2011): novelty is the mean Euclidean distance to the k nearest
  descriptors among the archive and the current population (the item itself excluded); with none it is infinite.
  A descriptor joins when its novelty is at least the threshold and the archive is below capacity. Novelty search
  keeps the `populationSize` most novel of population plus children; the final set is the archive.
- **Quality-diversity grid** (after Mouret & Clune 2015): per dimension, bin = floor((x - lo)/(hi - lo) * bins),
  clamped; row-major cells (at most 1 000 000). A cell's elite is replaced only by strictly greater fitness.
  Parents are chosen uniformly among elites. Coverage = filled / cells; QD (quality-diversity) score = sum of elite fitness.
- **Deterministic crowding** (after Mahfoud 1995): children pair with the more similar parents (straight when
  equal); a child replaces its parent only when strictly fitter.
- **Driver**: `runDiversitySearch<G>` for any genome (variation, fitness, descriptor). Every evaluation counts,
  including the seed and refused variations; stops on the budget, cancellation or the optional time budget.
  Deterministic per seed without a time budget. When every variation is refused (for example, everything locked),
  the search ends at the budget with the seed as the final set.
- **Compositions**: `diversitySearchCompositions` varies with MG-277 operators (locks honoured). Descriptors are
  round-1 baseline metric values from the public catalog (unknown values = 0.5). The report adds the MG-270
  fingerprint duplicate rate and the mean nearest distance of the final set.
- **Report** (`DiversityReport::toJson`): method, evaluations, rejected, generations, stop reason, final set size,
  archive size, grid cells / filled / coverage / QD score, best fitness and id, mean nearest descriptor distance,
  distinct descriptors and fingerprint figures. These are descriptor statistics, not a quality judgement.
- **Toy oracle**: a 10 x 10 integer grid where every genome owns one cell, so a complete QD search has an exactly
  known QD score. The novelty and crowding thresholds in the tests are fixed-seed oracles, not statistical
  guarantees.
- **Errors**: `diversity.bad_config`, `diversity.bad_grid`, `diversity.bad_descriptor`, `diversity.bad_fitness`,
  `diversity.unknown_metric`, `mutation.unknown_op`.

## Local refinement (MG-280)

Qt-free API: `include/midigenesis/evolution/local_refinement.h`. Tests: `tests/unit/test_local_refinement.cpp`.

`refine(start, cfg, score, objectives, constraint, cancel)` improves one region (track and bars) of a composition.
Each proposal applies one MG-277 operator, drawn uniformly by seed from `cfg.ops` (default all), to the region. So
locked material and everything outside the region are preserved by construction, and an audit checks this for
every proposal. An optional hard constraint must hold for every accepted state, and the start state must satisfy
it (`refine.constraint_violated`).

- **hill_climb**: accept only when the score rises by more than 1e-12.
- **annealing** (after Kirkpatrick, Gelatt & Vecchi 1983; Metropolis acceptance): T_k = T0 * cooling^k; a
  non-improving move is accepted when u < exp(delta / T), with one uniform draw only when T > 0. At T0 = 0 this
  is exactly hill climbing. The best state so far is returned.
- **beam**: each round expands every kept state `beamExpansions` times, merges kept and new distinct states
  (canonical JSON), and keeps the best `beamWidth` (stable on ties).
- **pareto**: objectives are all maximized; a proposal is accepted when no archived state dominates it and its
  objective vector is new. Dominated archive states are removed, the archive is capped at 64, and the current
  state moves to the accepted proposal. The best state is the one with the highest first objective.
- **Result**: best state and score or objectives, Pareto front, proposals, accepted, refused by operator,
  rejected by constraint, maximum beam size, stop reason, best trajectory per proposal and a step log.
- **Errors**: `refine.bad_config`, `refine.constraint_violated`, `refine.invalid_result` (defensive audit),
  `mutation.unknown_op`, `mutation.bad_target`.
- Refinement optimizes only the supplied objective; it makes no claim of musical improvement.

## Critic-guided evolution (MG-281)

Qt-free API: `include/midigenesis/evolution/critic_guided.h`. Tests: `tests/unit/test_critic_guided.cpp`.

- **Critique schema** `midigenesis.critique` v1: `source` (`offline`, `mock` or `model`), optional `provider` and
  `model`, and 0..64 findings. Each finding has `id` (1..64 chars, unique), `area` (melody, rhythm, harmony,
  arrangement, expression), `track` (-1 = any unlocked track), 0-based `startBar`, `bars` >= 1, `severity` in
  [0, 1], optional registered `metric` and `text` (<= 500 chars). `critiqueFromJson` is strict (unknown keys,
  wrong types and out-of-range values give `critique.invalid`); `critiqueJsonSchema()` is the same contract as a
  JSON Schema for a provider's structured output. No provider is called here: a real Claude critique arrives as
  JSON through the owner-enabled provider path.
- **Conversion** (`critiqueToOperators`): each finding becomes an MG-277 target (track, bars) plus the catalog
  operators of its family (melody -> motif, rhythm -> rhythm, harmony -> harmony, arrangement -> arrangement,
  expression -> expression; pitched-only operators dropped on drum tracks), weighted by severity. Unusable
  findings are kept as rejections: `bad_region`, `locked`, `no_operator`, `zero_severity`.
- **Offline critic** (`offlineCritique`): flagged bar and track slices of MG-272 metric localization become
  findings (severity = flag confidence), ranked by severity, at most 64.
- **Arms**: guided search draws a finding by severity and one of its operators uniformly and applies it inside
  the finding's region; the random baseline draws uniformly from the whole catalog with an automatic whole-piece
  target. Both use the same loop: one proposal = one budget unit (refused proposals count), keep a proposal only
  when the fitness rises by more than 1e-12.
- **Ablation** (`runCriticAblation`): both arms for every seed on the same start, fitness, seed and budget; per
  seed start, final, improvement, proposals, evaluations, accepted and refused; mean improvement per arm and the
  guided arm's wins/ties/losses (tie within 1e-9). `ablationToJson` writes offline results and real-provider
  results in separate sections. Only a critique with source `model` fills `real_provider`; otherwise it reads
  "not run". Mock critiques are labelled "protocol test, not a real model".
- **Reference fixture result** (8 seeds, 80 proposals, test fitness = negative excess lead leap size, critique
  pointing at the leap bars): guided mean improvement 126.1, random 120.4, guided wins 3 / ties 0 / losses 5. The
  mean favours the guided arm, but random mutation wins on most seeds: whole-piece contour operators also reach
  the leap bars. This is a synthetic fitness comparison, not a measure of musical quality, and no significance
  test is claimed. The figures are the MG-281 run log (`TestCriticGuided::guidedBeatsRandomOnReferenceFixture`
  prints them); the test itself asserts only that the guided mean is positive and above the random mean.
- **Errors**: `critique.invalid`, `critic.bad_config`, `critic.no_operators`, `critic.cancelled`.

## Staged campaigns (MG-282)

Qt-free API: `include/midigenesis/evolution/staged_campaign.h`. Tests: `tests/unit/test_staged_campaign.cpp`. The
MG-129 campaign (`campaign.h`) and its checkpoint format are unchanged; staged campaigns use their own schemas
(`midigenesis.staged-campaign`, `midigenesis.staged-checkpoint`, `midigenesis.campaign-finalists`).

- **Stages per job**: `evolve` (MG-091 evolution with the job's budget; best piece saved as `evolve.mgproj`),
  `critique` (MG-281 offline metric critic; no provider call), `refine` (MG-281 critic-guided search with the
  job's proposal budget; skipped when the budget is 0 or no finding is usable), `finalize` (score, `best.mid`,
  `result.json`). Each stage reads its inputs only from saved artifacts whose hashes are cross-checked, so an
  uninterrupted run and a resumed run take the same path.
- **Per-job budgets**: population (0 = default, 2..256), generations (0 = default, 1..1000), refinement proposals
  (0..100 000), maximum notes of the evolved piece (1..50 000 000; exceeding it fails the job with
  `job_over_budget`, the campaign continues) and an optional wall-clock limit for the evolve stage (default 0;
  any value > 0 makes results depend on machine speed).
- **Guard**: a job whose finished piece repeats too much or breaks a melody rule ends as failed with `guard_rejected`. No other
  piece takes its place, and the campaign continues. `"guard": false` in the configuration switches this off.
- **Checkpoint lineage**: after every stage, `checkpoint.json` is rewritten atomically with an integrity hash and
  one new lineage entry (seq, job, stage, artifact, artifact hash, parent entry hash, entry hash). Loading
  verifies integrity (`campaign.checkpoint_corrupt`) and the chain (`campaign.lineage_broken`); resume also
  verifies the interrupted job's artifacts (`campaign.artifact_mismatch`).
- **Stop and resume**: a per-session stage limit, a cancellation flag (checked before every stage and inside
  evolution and refinement) and an `onStage` callback. A cancelled stage is discarded and reruns on resume.
  Tests show that stopping after 1 stage then resuming 3 at a time, or cancelling after stage 5, ends with the
  same lineage, stage records, MIDI hashes and `finalists.json` as an uninterrupted run.
- **Finalists**: on completion (and on demand with `exportFinalists(dir, k)`), the best completed jobs by final
  composite score (then job id) are copied to `finalists/<rank>-<id>.mid` with a manifest naming rank, job,
  score, MIDI hash and the lineage entry. Scores are composite metric scores, not a measure of musical quality.
- **Errors**: `campaign.config_invalid`, `campaign.config_mismatch`, `campaign.no_campaign`,
  `campaign.no_checkpoint`, `campaign.checkpoint_corrupt`, `campaign.lineage_broken`, `campaign.artifact_mismatch`,
  `campaign.operators_version`, `campaign.bad_config`, `campaign.no_finalists`.

## Reference: Engines guide

MidiGenesis composes with deterministic algorithmic engines that are always available offline. Optional language
models (Claude over the official API, or a local OpenAI-compatible server) can plan a piece. The engines then write most of
its notes; a plan can bring its own melody (`THEME`) and exact notes (`PATCH`). In the song factory the model writes the
notes itself. Nothing on this page needs a network connection.

### Algorithmic strategies

The catalog holds <!--count:strategies-->299 strategies; each is a distinct, versioned, parameterised generator with
roles, parameter ranges, provenance and a fixture hash. `midigenesis catalog` lists them as `id`, `category`, version
and name, `midigenesis catalog ID` describes one and runs it on the catalog fixture, and `midigenesis strategies`
searches them by text, category, role and seed policy. The full table is
[strategies.md](../../tests/resources/generated/reference/catalog/strategies.md); the [catalog overview](../README.md#strategy-catalog) has worked
examples. `test_catalog` checks every strategy and that no two are aliases (no two produce the same output from the
same random stream); the semantic-diversity check compares them across seeds and contexts.

| Family | Catalog categories | Examples |
|---|---|---|
| Melody and phrase | melody, motif, phrase, technique, expectation, search | contour phrases, motif sequences and answers, constrained and beam-search melodies |
| Harmony and voice leading | progression, tonal, voice_leading | progression grammars, tonal motion, voice-leading optimisation |
| Counterpoint and canon | counterpoint, canon, serial | species counterpoint, canons at intervals, augmentation and diminution, fugal exposition, twelve-tone rows |
| Rhythm, drums and groove | rhythm, drums, groove | Euclidean layers, additive meter, polyrhythms, drum styles, micro-timing grooves |
| Bass, accompaniment, arpeggio | bass, accompaniment, arpeggio | walking and pedal bass, comping textures, arpeggiators |
| Mathematical and generative | sequence, math, stochastic, chaos, automata, lsystem, fractal, graph | integer sequences, Markov and random walks, logistic map and Lorenz, cellular automata, L-systems, graph walks |
| Minimalism, spectral, texture | minimalism, spectral, ambient, texture | phasing and additive processes, harmonic-series melodies, drones and pads |
| Form, energy, orchestration, expression | form, energy, transition, orchestration, idiom, expression | form builders, energy arcs, risers and fills, orchestration textures, instrument idioms, dynamics |

Pick a strategy for a role when composing with `generate --strategy ROLE=ID[,ROLE=ID]`, preview one with
`midigenesis preview ID`, or chain several with a [generator pipeline](#generator-pipelines-mg-254).

```console mg-verify host=windows,linux,macos
$ midigenesis generate --preset techno --form a:8 --seed 4 --strategy lead=contour_wave --out lead.mid
wrote lead.mid bars=8 ...
...
track lead strategy=contour_wave notes=...
```

### Genre presets and profiles

`--preset` accepts <!--count:presets-->59 genre profiles: the 10 historical presets below (unchanged since the first version)
and the profiles added in MG-250 and MG-635, each with its family, metre, tempo range, form and the strategy for each role.
`midigenesis presets` lists them (id, family, metre, default tempo, name); [genre profiles](#genre-profiles-mg-250)
documents every one. Profiles describe generic stylistic conventions; none names or imitates an artist or a work.

```console mg-verify host=windows,linux,macos
$ midigenesis presets
progressive_trance	electronic	4/4	128	Progressive trance	historical
...
folk_waltz	acoustic	3/4	96	Folk waltz
...
59 presets
$ midigenesis generate --preset folk_waltz --form verse:8 --seed 2 --out waltz.mid
wrote waltz.mid bars=8 ...
```

| Historical `--preset` | Character |
|---|---|
| `progressive_trance` | four-on-the-floor, long builds, recurring lead theme (default) |
| `techno` | hypnotic, percussive, pedal bass, layering |
| `ambient` | slow consonant drones and swells, no drums |
| `synthwave` | backbeat, octave bass, bright arpeggios, minor key |
| `classical` | ternary ABA, functional harmony, Alberti accompaniment |
| `cinematic` | sustained strings, brass chords, augmented motif |
| `jazz` | 32-bar AABA, ii-V-I, walking bass, swung ride |
| `progressive_rock` | additive-meter riffs, modal harmony, solo section |
| `piano_solo` | ternary solo piano |
| `experimental` | chaotic melodies, automaton harmony, Euclidean percussion |

`generation_settings.json` in every bundle records which strategy played each role, for example
`"lead": "contour_arch"`. [Arrangement templates](#arrangement-templates-mg-251) describe the section forms.

### Determinism, seeds and reproduction

- All randomness comes from xoshiro256** streams seeded through SplitMix64, integer arithmetic that
  gives the same stream with any compiler (`test_core_model`, cross-checked by the Python oracle
  `oracle.rng_reference`). No standard-library distributions are used. Time is measured in integer ticks.
- The same request and `--seed` produce byte-identical MIDI with the same build: the same compiler
  version, compiler flags and floating-point mode. The generators call no platform maths function whose last
  digit may differ: sine, logarithm, exponential, power and the others go through the program's own portable
  functions (`mg::pmath`, MG-1246 and MG-3786; checked by `governance.portable_math_calls`). A different compiler
  or other flags can still change a result in other ways, such as the order in which a call's arguments are
  evaluated (checked for random draws by `governance.rng_draw_order`), so MIDI from a different build is not
  claimed to be identical.
  Cross-compiler results are tracked by the E01 determinism census
  ([experiments](../lab/round6/experiments-r6.md)) and mismatch item 16
  ([paper-code mismatches](https://github.com/Coastrnaut/MidiGenesis/blob/4dfaf356b78affcf3ca07da1acbfccd75ec0a216/docs/lab/round6/paper-code-mismatches.md)). Changing only the seed gives a
  different piece in the same style.
- `generation_settings.json` stores the full request, the engine version, the catalog hash and
  `midiSha256`. `midigenesis reproduce <bundle>\generation_settings.json` composes the song again and exits
  0 with `identical: ...` only when the canonical MIDI matches (`cli.reproduce` test). Otherwise it prints
  `not reproduced: <reason>` and exits 5.
- Release builds are reproducible: two clean rebuilds gave identical `mg_core.lib` and `midigenesis.exe`
  (MG-004).

### Prompts

`generate --prompt` turns text into a request with an offline, rule-based parser. Explicit options such as
`--preset`, `--tempo` and `--key` override what the parser reads from the text. The command-line tool never contacts
a model, and its output always reports `engine=algorithmic`.

### Optional language models (off by default)

MidiGenesis uses general-purpose language models as planners for MidiGenesis' own engines; see
[API and MCP setup](../mcp/README.md#api-and-mcp-setup) and [provider operations](ai-composer.md#reference-provider-operations-budgets-resilience-local-servers-privacy-and-audit).

- **Providers.** **File > Connect AI...** connects Claude with your key or offers a model on this computer. For the
  advanced settings, in the studio's *Models* panel (*AI providers > Setup*) choose a network mode (*Local only
  (this machine)* or *Approved remote providers (HTTPS allowlist)*), then
  Claude (official API, key in Windows Credential Manager or a key file you keep) or a local OpenAI-compatible server
  such as LM Studio. Accepting a URL does not contact it; each destination and model asks for consent first.
- **What a model does.** *Generate > Compose...* with a prompt sends a minimised, previewable request and receives a
  structured plan (form, harmony, tracks with engine ids from this catalog); the plan is validated, repaired with
  at most one follow-up turn, and composed by the engines. If no valid plan arrives, the offline rule-based planner
  is used instead; there is never a silent switch to another provider.
- **Mock versus real.** Mock providers report `isMock() == true` and the provenance `mock`; they are used only in
  tests and never count as real model results. A real local-model run is recorded (MG-128); one owner-approved real
  smoke run with Claude and the local Qwen model is recorded (MG-181), and one full song was made with both (MG-642).
- **MCP.** The `midigenesis_mcp` server lets an MCP host call MidiGenesis tools directly ([API and MCP setup](../mcp/README.md#api-and-mcp-setup)).
- **Specialized neural music models were removed** (MG-138). MidiGenesis does not ship, download or
  connect symbolic-music neural models and has no model tokenizer. The historical candidate list is kept in
  [docs/lab/engineering/rounds/archive/round1-neural-candidates.json](../lab/engineering/rounds/archive/round1-neural-candidates.json). Old requests or projects
  that name a legacy `neural:*` engine still work: a project keeps its notes and the old name. When a song is composed from an
  old plan, that engine is left out and the engine usually chosen for the track's role plays; the change isn't recorded.
- **SoundFonts / FluidSynth.** None bundled (the package ships no SoundFont and no SoundFont manifest). Audio previews use the built-in oscillator synth by default. A user-installed FluidSynth library and
  a SoundFont approved by SHA-256 can be selected in the studio's instrument preview
  ([Instrument preview and the optional FluidSynth backend](professional.md#instrument-preview-and-the-optional-fluidsynth-backend-mg-294)); the command-line tool always uses the oscillator.

### Extension SDK

Extensions are separate executables that talk JSON lines over stdin and stdout. They are never loaded
into the MidiGenesis process.

- Manifest: `<extensions-dir>\<id>\extension.json` with `schema: "midigenesis.extension"`, `id`, `name`,
  `version`, `apiVersion` (currently `1`), `license`, `capabilities` (for example `["generator"]`) and
  `executable`. See [plugins/sample_extension/extension.json](../../plugins/sample_extension/extension.json).
- Protocol: the host sends `hello` and the extension answers with its capabilities and license. Then the
  host sends `generate` with `id`, `start`, `end`, `low` and `high`, and the extension returns
  `{"type":"result","id":..,"notes":[{start,duration,pitch,velocity},...]}`. Finally the host sends
  `shutdown`. See [plugins/sample_extension/sample_extension.cpp](../../plugins/sample_extension/sample_extension.cpp),
  a pentatonic generator.
- Host API (`include/midigenesis/qt/extensions.h`): `discoverExtensions(dir)` only reads manifests.
  `ExtensionHost::enable()` starts a process, and only after an explicit enable. It refuses invalid
  manifests and API versions that do not match. Returned notes are validated. Tested by `test_extensions`.
- The installer copies the sample to `bin\extensions\sample_extension\`. In the studio, **Tools > Extensions...**
  lists the extensions found and enables one, and **Tools > Generate into selected track (extension)** runs an
  enabled extension on the selection.
- An extension runs with the rights of your user account and can read your files. On Linux and macOS it starts without
  network access; on Windows the network is not blocked. Enable only extensions you trust.
- An AppContainer/Job Object sandbox (256 MiB, 5 s CPU; `test_sandbox`) exists and is tested, but no part of the studio or
  the command lines uses it yet.

<!-- The parts below were pages of their own until 12 December 2026; their text is unchanged except for heading levels and links. -->

### Generator browser (MG-256)

Browse, search and try the strategy catalog from the studio ("Generators" dock) or the command line. Everything runs
offline; previews never change the document; applying a preview is one undoable step that honours locks.

API: `midigenesis/generators/strategy_browser.h` (Qt-free). Studio: `src/gui/generator_browser.*`.

#### Finding strategies

The search box matches case-insensitively; every whitespace-separated word must occur in the strategy's id, name,
category, description or provenance. Category, role and seed-policy filters combine with the text (AND); results
are in id order. Disabled strategies are listed only with "Include disabled" and cannot be previewed.

Selecting a strategy shows its name, version, category, roles, seed policy (with the reason when the policy is
limited or independent), whether it is enabled, its description, its provenance and every parameter with range and
default.

#### Preview, compare, apply, export

- **Parameters** are spin boxes bounded to the declared ranges (integers when range and default are integral);
  Reset restores the declared defaults.
- **Seed**: any non-negative integer. **Pin seed** stores the seed for that strategy in the studio settings
  (`generators/pins`, same JSON as the CLI pins file); a pinned seed is restored whenever the strategy is selected.
- **Role** (the strategy's declared roles) and **Start bar / bars** (0..1023, 1..64) define the request.
- **Preview** runs a one-stage MG-254 pipeline (`preview` stage) on the current composition's tempo, meter, key and
  harmony. The status line shows note count and fingerprint and states that the document is unchanged.
- **Keep as A / Keep as B** store two previews; the comparison table lists every registered symbolic metric of
  both (each preview measured as a single-track composition) and the difference B - A, largest first. These are
  measurements, not judgements.
- **Apply** writes the preview to the **Target** track (or the first track of the role, or a new track) through the
  document's undo path with the MG-254 transactional apply: locked tracks are refused, locked notes and events
  outside the region stay unchanged, and a percussion preview cannot go to a pitched track (`pipeline.type_mismatch`).
- **Export MIDI** writes the preview as a single-track MIDI file in the document's context.

#### Keyboard

| Key | Action |
|---|---|
| Ctrl+F | Focus the search box |
| Arrow keys / Home / End | Move in the strategy table |
| Enter (in the table) | Preview |
| Alt+P | Preview |
| Alt+K / Alt+B | Keep as A / B |
| Alt+A | Apply |
| Alt+X | Export MIDI |
| Alt+Z | Reset parameters |
| Tab / Shift+Tab | Every control, in visual order |

Every interactive control has an accessible name; action buttons also carry their shortcut in the label and in
their accessible description.

#### Command line

```text mg-usage
midigenesis strategies [--search TEXT] [--category C] [--role R] [--seed-policy P] [--include-disabled] [--pins FILE]
midigenesis preview ID [--param K=V[,K=V]] [--seed N] [--pins FILE] [--role R] [--start-bar N] [--bars N] [--strict] [--manifest FILE.json] [--out FILE.mid]
```

`strategies` prints `id<TAB>roles<TAB>category<TAB>seed policy<TAB>name[<TAB>pinned=<seed>]` per strategy and a count.
`preview` uses the catalog fixture context (D minor, 128 BPM, 4/4, i-VI-III-VII), takes `--seed`, else the pinned
seed from `--pins`, else 1, and prints `preview <id> v<version> role=<role> seed=<seed> bars=<start>+<n> notes=<n>
sha256=<fingerprint>`; `--out` writes the MIDI file. Exit codes: 2 usage, 3 I/O, 4 pins JSON, 5 validation, 6 run.

MG-653 parameter integrity: every `--param` value and the `--seed`, `--start-bar` and `--bars` options must be a
complete finite number (`2.5abc`, `nan`, empty or repeated names exit 2). A fractional value where only whole numbers
act (integer parameters, `density`, the options) is rounded down with `warning: [cli.param_rounded]` or
`[cli.option_rounded]`; `--strict` turns that into exit 5 and writes nothing. A value other than the default whose output
equals the default output warns `[cli.param_no_effect]` (never an error). One `param|option NAME requested=R effective=E
action=A` line per given value follows the preview line, and `--manifest FILE.json` writes the same record as
`midigenesis.param_record` version 1 (deterministic, no paths). `generate` applies the same rule to `--seed` and needs a
complete number for `--tempo`.

Pins file: `{"schema":"midigenesis.pins","version":1,"pins":{"<strategy id>":<seed>}}`. Unknown keys
(`pins.unknown_key`), unknown strategies (`pins.unknown_strategy`) and negative or non-integer seeds
(`pins.bad_seed`) are refused.

### Generator pipelines (MG-254)

A generator pipeline chains catalog strategies and transformations declaratively: generate a melody with one
strategy, develop it with motif transforms, let a bass follow it on chord tones, take the rhythm of a drum pattern
with the pitches of a melody, and write the results into a composition. Pipelines are data (JSON); no code is
loaded. Everything runs offline and is deterministic for a given document and seed.

API: `midigenesis/generators/pipeline.h` (Qt-free `mg_core`). CLI: `midigenesis pipeline`.

#### Document

```json
{
  "schema": "midigenesis.pipeline", "version": 1, "seed": 7, "startBar": 0, "bars": 8,
  "stages": [
    {"id": "lead", "op": "generate", "strategy": "contour_arch", "role": "lead", "low": 60, "high": 84},
    {"id": "lead_dev", "op": "transform", "input": "lead",
     "transforms": [{"name": "invert", "axis": 72}, {"name": "retrograde"}, {"name": "humanize", "amount": 0.3}]},
    {"id": "bass", "op": "follow", "input": "lead", "role": "bass", "low": 28, "high": 55, "every": 2},
    {"id": "drums", "op": "generate", "strategy": "drums_rock", "role": "drums"}
  ],
  "outputs": [{"layer": "lead_dev", "role": "lead"}, {"layer": "bass", "role": "bass"}, {"layer": "drums", "role": "drums"}]
}
```

Full examples: `tests/fixtures/pipeline/melody_bass.json`, `tests/fixtures/pipeline/rhythm_pitch.json`.

Each stage defines one layer named by its `id` (`[a-z0-9_]{1,32}`) and may reference only layers of earlier stages.

| Operation | Inputs | Result |
|---|---|---|
| `generate` | none; `strategy`, optional `role` (default: the strategy's first role), `low`/`high` (default: the catalog fixture range of the role), `params` | the strategy's notes over the region |
| `transform` | `input`, `transforms` (0..8, applied in the listed order) | the transformed layer |
| `follow` | pitched `input`; `role` (default bass), `low`/`high` (default 28..55), `every` beats (1..8, default 1) | per grid cell the first source onset; the note lasts until the next selected onset, at the highest chord tone below the source pitch in range (tonic triad when there is no harmony) |
| `rhythm_pitch` | `rhythm` layer, pitched `pitch` layer | timing and velocity of the rhythm layer with the pitch sequence of the pitch layer cycled |
| `merge` | `inputs` (1..8 layers of one type) | union of the layers |

#### Transforms

| Family | Transform | Arguments | Layer types |
|---|---|---|---|
| motif | `transpose` | `semitones` -48..48 | pitched |
| motif | `transpose_degrees` | `steps` -21..21 (key scale) | pitched |
| motif | `invert` | `axis` 0..127 (p -> 2 axis - p) | pitched |
| motif | `retrograde` | - (note [s, e) -> [S + E - e, S + E - s) in the region [S, E)) | both |
| motif | `augment` / `diminish` | `factor` 2..4 (relative to the region start; diminish uses integer division) | both |
| motif | `sequence` | `interval` -24..24, `repetitions` 1..16 (copy k shifted by k region spans) | pitched |
| harmony | `snap_chord` | - (nearest chord tone, ties downward) | pitched |
| rhythm | `quantize` | `grid` 10..1920 ticks | both |
| rhythm | `groove` | `template` (groove template name), `amount` 0..1 | both |
| expression | `velocity` | `scale` 0..4 (default 1), `offset` -127..127 (default 0) | both |
| expression | `humanize` | `amount` 0..1 (seeded) | both |
| expression | `articulation` | `value` normal, staccato, legato, accent, tenuto, marcato (a mark; length and velocity stay) | both |
| arrangement | `double_octave` | `octaves` -3..3, not 0 | pitched |
| arrangement | `clamp_range` | `low`, `high` (high - low >= 11), octave folding | pitched |

Pitch-changing transforms never clamp silently: a pitch outside 0..127 is the error `pipeline.pitch_out_of_range`
(use `clamp_range` to fold). Exact identities hold and are tested: retrograde twice, invert twice about one axis,
transpose by +n then -n, augment(k) then diminish(k), velocity(1, 0), quantize of aligned notes, an empty transform
list. Order matters and is preserved (for example `transpose +12` then `clamp_range` differs from the reverse).

#### Types, determinism and provenance

- Layers are **pitched** or **percussion** (generated for the drums or percussion role); the type is propagated and
  checked statically for every operation and output before anything runs.
- Every random draw uses a stream derived from the seed and the stage id (`pipeline:<id>`; the registry then
  substreams by strategy id), so inserting an unrelated stage never changes other layers.
- The result lists for every stage: operation, strategy id and version, resolved parameters, stream name, inputs,
  notes in/out, skipped follow onsets, a SHA-256 fingerprint of the layer and a description of the transform chain.
  The pipeline fingerprint is the SHA-256 of `"<stage>:<fingerprint>;"` concatenated in stage order. Fingerprints
  identify note data; they say nothing about musical quality.

#### Writing into a composition

`applyPipeline` binds each output to a track (explicit `track` id, else the first track with the role, else a new
track) and works on a copy that is committed only when every output succeeded. Locked tracks are refused
(`pipeline.locked_track`); locked notes and every event with an onset outside the region stay byte-identical; layer
notes outside the region are dropped and durations clipped at the region end; chords, sections, tempo and other
tracks are never touched. Two outputs may not target the same track.

**The pad and bass guard.** In a new song (no `--project`) a pad or bass output that stays on one pitch for more than four bars is
repaired, and one line is printed for each repair. Engines made for long held notes, such as `bass_pedal`, are left alone. The notes in the file then differ from the layer whose fingerprint is
printed. `--no-guard-pad-bass` or `"guardPadBass": false` in the document switches the guard off. With `--project` the setting of
that project counts; `--guard-pad-bass` switches it on. `--one-note-riff ROLE,ROLE` leaves the named parts alone; in the
document this is `"oneNoteRiff"`, a list of roles, together with `"guardPadBass": true`.

#### Bounds and errors

At most 32 stages, 16 outputs, 64 bars (start bar 0..1023), 4096 notes per layer (checked after every operation),
8 transforms per stage, 8 merge inputs and 16 sequence repetitions. Error codes: `pipeline.bad_json`, `bad_schema`,
`bad_version`, `empty`, `too_many_stages`, `too_many_outputs`, `bad_region`, `bad_id`, `duplicate_layer`,
`unknown_layer`, `unknown_op`, `unknown_transform`, `too_many_transforms`, `bad_param`, `unknown_strategy`,
`disabled_strategy`, `role_mismatch`, `type_mismatch`, `pitch_out_of_range`, `time_out_of_range`, `too_many_notes`,
`stage_failed`, `locked_track`, `unknown_track`, `duplicate_target`. Messages name the stage.

#### CLI

```text mg-usage
midigenesis pipeline PIPELINE.json [--seed N] [--project FILE.mgproj] [--out FILE.mid] [--guard-pad-bass | --no-guard-pad-bass] [--one-note-riff ROLE,ROLE] [--json]
```

Without `--project` the catalog fixture context is used (D minor, 128 BPM, 4/4, i-VI-III-VII) and outputs become new
tracks; with `--project` outputs are applied to that project's tracks (the project file is not modified). `--out`
writes the resulting composition as MIDI; `--json` prints the provenance. Exit codes: 4 parse, 5 validation, 6
run/apply failure.

After each `output ...` line the report states the lengths (`lengths <layer>: layer N notes to <bar.beat.tick>, written
M notes to <bar.beat.tick>, region <first>-<last>`) and names every layer note that was not written because it starts
outside the region (`dropped-addition <layer> at <bar.beat.tick> pitch <name> (<midi>) before|after the applied
region`, at most 32 lines, then `... and N more`). When no note of a layer falls in the region, a `warning:` line says
nothing was written. A stage whose note count rose (for example a `sequence` whose copies all start after the region)
is visible this way (MG-2543).

#### Sources

Design lineage only (register): S044 (functional taxonomy of generation systems: melody, harmony, rhythm and
arrangement functions), S043 (survey of algorithmic composition methods, including hybrid systems). Motif transforms
are textbook technique (see MG-223). Original implementation; no copied code or music.

### Genre profiles (MG-250)

The song engine offers 59 genre profiles: the 10 historical MG-060 presets (unchanged), 42 profiles added in
MG-250, 5 popular-song profiles added in MG-635 and 2 heavy profiles (`industrial_metal`, `metal`) added in MG-3743. Each profile is selected by id (`midigenesis generate --preset <id>`, AI plans, campaigns) and composes a
complete multitrack song with existing engines only. API: `include/midigenesis/generators/genre_profiles.h`
(`genreProfiles()`, `findGenreProfile()`, `profileRequest()`, which also applies the profile's metre). `generate --preset`
uses that metre too, so `folk_waltz` is in 3/4; `--meter N/D` sets another one.

**What a profile is and is not.** Parameters are widely taught, generic stylistic conventions chosen as starting
points. They are not definitions of a genre, not modelled on any artist, composer, work or recording, and no claim
of stylistic authenticity or listening outcome is made. The "sources" column names entries of the research
register (`tools/repo_check/data/research/register/`) that inform a convention; "general practice convention" means the
parameter is unsourced common practice.

**Distinctness.** Every profile has a 12-field descriptor (family, metre, tempo band = floor(default/20),
groove@amount rounded to 0.25, grammar, key mode, bars per chord, form signature "sections x bars", role set, drum,
bass and melodic engine). Every pair involving a new profile differs in at least 4 fields (`test_genre_profiles`).
One pair of frozen historical presets, `classical` and `piano_solo`, differs in 3 fields (role set, bass and
melodic engine); historical presets are not altered, so this is a documented exception, and the other profiles
are pairwise distinct under the rule.

Section energies come from the section label (e.g. `intro` 0.3, `verse` 0.5, `chorus` 0.8, `drop` 0.95, unknown
labels 0.5); a role sounds in sections whose energy reaches its threshold ("from energy").

#### Historical presets (MG-060, unchanged)

Parameters: `src/generators/song.cpp` (`genrePresets()`); family and documentation text: `genre_profiles.cpp`.

| id | family | metre |
|---|---|---|
| `progressive_trance` | electronic | 4/4 |
| `techno` | electronic | 4/4 |
| `ambient` | ambient | 4/4 |
| `synthwave` | electronic | 4/4 |
| `classical` | classical | 4/4 |
| `cinematic` | classical | 4/4 |
| `jazz` | jazz | 4/4 |
| `progressive_rock` | popular | 4/4 |
| `piano_solo` | classical | 4/4 |
| `experimental` | experimental | 4/4 |

#### New profiles (MG-250)

| id | name | family | metre | tempo BPM (default) | key | form | groove and feel | harmony | roles | sources |
|---|---|---|---|---|---|---|---|---|---|---|
| `house` | House | electronic | 4/4 | 118-128 (124) | C minor | `intro:16,groove1:32,breakdown:16,groove2:32,outro:16` | swing_16th 0.25; kick on every quarter, light 16th swing, syncopated bass | pop grammar, 2 bar(s)/chord; minor pop progressions, two bars per chord | Drums: `drums_four_on_floor`; Bass: `bass_syncopated` (synth_bass) from energy 0.3; Chords: `comp_ostinato` (electric_piano) from energy 0.3; Pad: `pad_voice_led` (synth_pad) | general practice convention |
| `deep_house` | Deep house | electronic | 4/4 | 116-124 (120) | A minor | `intro:16,groove1:32,breakdown:16,groove2:32,outro:16` | laid_back 0.50; four-on-the-floor with the bass placed slightly behind the beat | jazz grammar, 4 bar(s)/chord; minor-key seventh chords from the jazz grammar, slow harmonic rhythm | Drums: `drums_four_on_floor`; Bass: `gv_laid_back_bass` (synth_bass); Piano: `comp_comping` (electric_piano) from energy 0.3; Pad: `pad_evolving_sparse` | S020 |
| `drum_and_bass` | Drum and bass | electronic | 4/4 | 160-180 (172) | E minor | `intro:16,drop1:32,breakdown:16,drop2:32,outro:16` | straight 0.00; fast syncopated breakbeat, half-speed bass motion | pop grammar, 4 bar(s)/chord; sparse minor harmony, four bars per chord | Drums: `drums_breakbeat`; Bass: `bass_pedal` (synth_bass) from energy 0.3; Pad: `ambient_texture`; Lead: `motif_fragmentation` (synth_lead) from energy 0.6 | general practice convention |
| `halftime_bass` | Half-time bass | electronic | 4/4 | 135-145 (140) | F phrygian | `intro:16,build1:8,drop1:16,breakdown:16,build2:8,drop2:16,outro:8` | straight 0.00; half-time backbeat (snare on three) at a fast tempo | modal grammar, 4 bar(s)/chord; phrygian minor colour, static four-bar chords | Drums: `drums_half_time`; Bass: `bass_syncopated` (synth_bass) from energy 0.3; Lead: `riser_build` (square_lead) from energy 0.55; Arpeggio: `arp_random` (arp_synth) from energy 0.6 | general practice convention |
| `breakbeat` | Breakbeat | electronic | 4/4 | 125-140 (132) | D dorian | `intro:8,verse1:16,chorus1:16,breakdown:8,chorus2:16,outro:8` | pushed 0.50; breakbeat variations played slightly ahead of the beat; 3+3+2 tresillo bass | modal grammar, 2 bar(s)/chord; dorian modal vamp, two bars per chord | Drums: `pc_breakbeat_variation`; Bass: `tresillo_bass` (synth_bass) from energy 0.3; Guitar: `groove_swing_riff` (clean_guitar) from energy 0.4; Pad: `pad_voice_led` (synth_pad) | S021 |
| `uk_two_step` | Two-step garage | electronic | 4/4 | 128-136 (132) | B minor | `intro:8,verse1:16,chorus1:16,verse2:16,chorus2:16,outro:8` | swing_16th 0.75; two-step kick pattern skipping beats, strong 16th swing | jazz grammar, 2 bar(s)/chord; minor seventh chords from the jazz grammar | Drums: `drums_broken_beat`; Bass: `gv_push_pull` (synth_bass) from energy 0.3; Chords: `comp_block` (electric_piano) from energy 0.3; Lead: `call_response` (synth_lead) from energy 0.5 | S020 |
| `electro` | Electro | electronic | 4/4 | 120-130 (126) | G minor | `intro:8,a1:16,b:16,a2:16,outro:8` | mpc_58 0.25; machine-quantised 16ths with a light MPC (drum machine)-style swing | trance grammar, 2 bar(s)/chord; minor i-VI-III-VII colour | Drums: `euclid_drum_layers`; Bass: `bass_arpeggiated` (synth_bass); Arpeggio: `arp_updown` (arp_synth) from energy 0.4; Lead: `euclidean_melody` (square_lead) from energy 0.5 | S021 |
| `downtempo` | Downtempo | electronic | 4/4 | 85-105 (95) | D minor | `intro:8,a1:16,b:16,a2:16,outro:16` | laid_back 0.50; soft pulse with relaxed, slightly late placement | ambient grammar, 4 bar(s)/chord; consonant minor harmony, four bars per chord | Drums: `drums_ambient_pulse` from energy 0.3; Bass: `bi_delayed_root` (electric_bass); Piano: `comp_broken` (electric_piano); Lead: `pink_noise_melody` (flute) from energy 0.4 | S055 |
| `trip_hop` | Trip-hop | electronic | 4/4 | 70-90 (80) | G harmonic_minor | `intro:8,verse1:16,chorus1:16,verse2:16,chorus2:16,outro:16` | laid_back 0.75; slow, heavy and strongly laid-back drum ostinato | classical grammar, 2 bar(s)/chord; harmonic minor with raised leading tone, functional minor grammar | Drums: `pc_ostinato_development`; Bass: `bi_syncopated_anticipation` (synth_bass); Strings: `pad_voice_led` (strings) from energy 0.4; Lead: `expect_phrase_arch` (synth_lead) from energy 0.5 | general practice convention |
| `chiptune` | Chiptune | electronic | 4/4 | 140-160 (150) | C major | `intro:4,a1:16,b:16,a2:16,outro:4` | straight 0.00; rigid quantised grid with almost no humanization | pop grammar, 1 bar(s)/chord; major pop progressions, one chord per bar | Drums: `euclid_drum_layers`; Bass: `bass_arpeggiated` (synth_bass); Arpeggio: `arp_up` (square_lead); Lead: `contour_wave` (square_lead) | general practice convention |
| `folk_waltz` | Folk waltz | acoustic | 3/4 | 84-112 (96) | G major | `intro:4,verse1:16,chorus1:16,verse2:16,chorus2:16,outro:4` | straight 0.00; 3/4 with strong downbeat and light beats two and three | pop grammar, 2 bar(s)/chord; diatonic major, two bars per chord | Guitar: `at_waltz` (nylon_guitar); Bass: `bass_root_fifth` (cello); Lead: `contour_arch` (flute) | general practice convention |
| `bluegrass_breakdown` | Bluegrass breakdown | acoustic | 2/4 | 150-200 (180) | G mixolydian | `intro:4,a1:16,b1:16,a2:16,solo:16,a3:16` | straight 0.00; fast 2/4 with alternating bass note and off-beat chord | modal grammar, 2 bar(s)/chord; mixolydian I-bVII-IV colour | Guitar: `at_ragtime_alternating` (clean_guitar); Bass: `bass_root_fifth` (electric_bass); Lead: `chord_tone_weighted` (violin) | general practice convention |
| `celtic_jig` | Jig | acoustic | 6/8 | 100-130 (116) | D dorian | `a1:8,a2:8,b1:8,b2:8,a3:8,b3:8` | straight 0.00; 6/8: two dotted-quarter beats of three eighths | modal grammar, 2 bar(s)/chord; dorian modal harmony over a fifth drone | Lead: `ornamented_phrase` (flute); Guitar: `comp_ostinato` (nylon_guitar); Bass: `drone_fifths` (cello) | general practice convention |
| `slip_jig` | Slip jig | acoustic | 9/8 | 100-125 (112) | E minor | `a1:8,a2:8,b1:8,b2:8` | straight 0.00; 9/8: three dotted-quarter beats per bar | pop grammar, 1 bar(s)/chord; natural minor, one chord per bar | Lead: `contour_inverted_arch` (violin); Guitar: `comp_broken` (nylon_guitar); Bass: `bass_pedal` (cello) | general practice convention |
| `singer_songwriter` | Singer-songwriter | acoustic | 4/4 | 70-100 (84) | D major | `intro:4,verse1:16,chorus1:8,verse2:16,chorus2:8,bridge:8,chorus3:8,outro:4` | straight 0.00; straight eighths, arrangement grows from guitar alone to full band | pop grammar, 2 bar(s)/chord; diatonic major pop, bridge contrast | Guitar: `at_broken_contrary` (nylon_guitar); Lead: `antecedent_consequent` (clarinet); Bass: `bass_root_fifth` (electric_bass) from energy 0.5; Drums: `pc_brush_accents` from energy 0.6 | general practice convention |
| `country_shuffle` | Country shuffle | acoustic | 4/4 | 100-130 (112) | G major | `intro:4,verse1:16,chorus1:16,verse2:16,chorus2:16,solo:8,chorus3:16,outro:4` | shuffle 0.75; shuffled eighths over a backbeat, two-beat bass | pop grammar, 2 bar(s)/chord; major I-IV-V emphasis | Drums: `drums_rock`; Bass: `bass_root_fifth` (electric_bass); Guitar: `comp_comping` (clean_guitar); Lead: `question_answer` (clean_guitar) from energy 0.5 | general practice convention |
| `bebop` | Bebop | jazz | 4/4 | 160-200 (190) | Bb major | `head1:32,solo1:32,solo2:32,head2:32` | swing_8th 1.00; full swing at a very fast tempo, walking bass with chromatic approach notes | jazz grammar, 1 bar(s)/chord; ii-V-I grammar, one chord per bar | Drums: `drums_ambient_pulse`; Bass: `bi_chromatic_walk` (electric_bass); Piano: `comp_comping` (acoustic_piano); Lead: `motif_rhythm_rotation` (trumpet) | S049 |
| `cool_jazz` | Cool jazz | jazz | 4/4 | 100-140 (120) | Eb major | `a1:8,a2:8,b1:8,a3:8,solo:32,a4:8,a5:8,b2:8,a6:8` | swing_8th 0.50; light, partial swing with brush accents | jazz grammar, 2 bar(s)/chord; major seventh chords, ii-V motion | Drums: `pc_brush_accents`; Bass: `bi_pedal_to_walking` (electric_bass); Piano: `at_sparse_comping_response` (acoustic_piano); Lead: `phrase_contrasting_period` (trumpet) | S049 |
| `bossa_nova` | Bossa nova | jazz | 4/4 | 110-140 (128) | D major | `intro:4,a1:16,b:16,a2:16,outro:4` | straight 0.00; straight (unswung) syncopated eighths, 3+3+2 bass | jazz grammar, 2 bar(s)/chord; jazz-grammar seventh chords in major | Drums: `pc_brush_accents`; Bass: `tresillo_bass` (electric_bass); Guitar: `comp_ostinato` (nylon_guitar); Lead: `contour_descending` (flute) | S021 |
| `jazz_waltz` | Jazz waltz | jazz | 3/4 | 120-180 (150) | F major | `a1:8,a2:8,b:8,a3:8,solo:32,a4:8` | swing_8th 0.75; swung eighths in 3/4, one bass note per beat | jazz grammar, 2 bar(s)/chord; ii-V-I grammar, two bars per chord | Drums: `drums_ambient_pulse`; Bass: `bass_walking` (electric_bass); Piano: `at_waltz` (acoustic_piano); Lead: `motif_sequence_down` (flute) | S049 |
| `jazz_blues` | Jazz blues | jazz | 4/4 | 100-160 (126) | F mixolydian | `intro:4,chorus1:12,chorus2:12,solo1:12,solo2:12,chorus3:12,outro:4` | shuffle 1.00; full shuffle with call-and-response phrasing | modal grammar, 4 bar(s)/chord; dominant (mixolydian) colour from the modal grammar; not a fixed blues chord sequence | Drums: `pc_call_response`; Bass: `bi_call_response` (electric_bass); Piano: `comp_comping` (acoustic_piano); Lead: `call_response` (trumpet) | general practice convention |
| `modal_jazz` | Modal jazz | jazz | 4/4 | 110-150 (132) | D dorian | `a1:16,a2:16,b:16,a3:16,solo:64` | swing_8th 1.00; full swing over long modal vamps | modal grammar, 8 bar(s)/chord; dorian modal harmony, eight bars per chord | Drums: `drums_ambient_pulse`; Bass: `bass_walking` (electric_bass); Piano: `vl_common_tone` (acoustic_piano); Lead: `motif_interval_expansion` (trumpet) | S049 |
| `latin_jazz` | Latin jazz | jazz | 4/4 | 170-200 (184) | A minor | `intro:8,a1:16,b:16,a2:16,solo:32,outro:8` | straight 0.00; straight eighths organised by a son-clave timeline | jazz grammar, 2 bar(s)/chord; minor jazz grammar, two bars per chord | Percussion: `clave_son`; Bass: `tresillo_bass` (electric_bass); Piano: `comp_ostinato` (acoustic_piano); Lead: `motif_metric_displacement` (trumpet) | S021 |
| `chorale` | Chorale | classical | 4/4 | 60-84 (72) | D major | `phrase1:4,phrase2:4,phrase3:4,phrase4:4,phrase5:4,phrase6:4,phrase7:4,phrase8:4` | straight 0.00; even quarter-note chords with phrase-end pauses | classical grammar, 1 bar(s)/chord; functional major harmony, one chord per bar, cadence per phrase | Chords: `vl_contrary_outer` (choir); Bass: `bi_contrary_to_lead` (cello); Lead: `search_cadence_target` (choir) | S048 |
| `baroque_fugue` | Fugal texture | classical | 4/4 | 72-100 (84) | A minor | `exposition:8,episode1:4,middle:8,episode2:4,final:8` | straight 0.00; steady continuous motion in all voices | classical grammar, 1 bar(s)/chord; functional minor, one chord per bar | Piano: `cnf_fugal_exposition` (acoustic_piano); Strings: `motif_inversion_answer` (strings); Bass: `bass_walking` (cello) | S001 |
| `minuet` | Minuet and trio | classical | 3/4 | 96-132 (112) | G major | `minuet_a:8,minuet_b:8,trio_a:8,trio_b:8,return_a:8,return_b:8` | straight 0.00; moderate 3/4 with downbeat emphasis | classical grammar, 1 bar(s)/chord; functional major harmony, one chord per bar | Piano: `comp_block` (acoustic_piano); Lead: `phrase_sentence` (violin); Bass: `bass_root_fifth` (cello); Strings: `pad_voice_led` (strings) | S017 |
| `nocturne` | Nocturne | classical | 12/8 | 50-72 (60) | C#/Db major | `a1:8,b:8,a2:8,coda:4` | straight 0.00; slow 12/8 with flexible expressive timing | classical grammar, 1 bar(s)/chord; functional major harmony, one chord per bar | Piano: `comp_broken` (acoustic_piano); Lead: `ornamented_phrase` (acoustic_piano) | S017 |
| `sonata_allegro` | Sonata-allegro | classical | 4/4 | 110-150 (132) | C major | `theme1:16,transition:8,theme2:16,closing:8,development:24,recap1:16,recap2:16,coda:8` | straight 0.00; brisk straight metre | classical grammar, 2 bar(s)/chord; functional major harmony, two bars per chord | Strings: `vl_register_aware` (strings); Lead: `phrase_compound_period` (violin); Bass: `bass_root_fifth` (cello); Winds: `pad_voice_led` (clarinet) from energy 0.5 | S017 |
| `march` | March | classical | 2/4 | 104-124 (116) | Bb major | `intro:4,strain1:16,strain2:16,trio1:16,interlude:8,trio2:16` | straight 0.00; strict 2/4 with fills at phrase boundaries | classical grammar, 2 bar(s)/chord; functional major harmony, tonic-dominant emphasis | Drums: `pc_phrase_boundary_fills`; Brass: `comp_block` (brass_section); Bass: `bass_root_fifth` (cello); Lead: `motif_repetition` (trumpet) | general practice convention |
| `renaissance_polyphony` | Modal polyphony | classical | 4/4 | 60-90 (72) | D dorian | `point1:12,point2:12,point3:12,point4:12` | straight 0.00; even, unaccented flowing pulse | modal grammar, 2 bar(s)/chord; dorian modal harmony, two bars per chord | Lead: `first_species_counterpoint` (choir); Strings: `canon_at_octave` (choir); Bass: `bass_pedal` (cello) | S001 |
| `dark_ambient` | Dark ambient | ambient | 4/4 | 50-70 (60) | C#/Db phrygian | `emerge:16,drift:32,dissolve:16` | straight 0.00; no percussion, no perceptible pulse | ambient grammar, 8 bar(s)/chord; phrygian minor, eight bars per chord | Pad: `drone_fifths` (synth_pad); Strings: `pad_evolving_sparse` (strings); Lead: `brownian_bridge_melody` (cello) from energy 0.3 | general practice convention |
| `drone_meditation` | Drone meditation | ambient | 4/4 | 40-60 (48) | D mixolydian | `emerge:32,bloom:32,dissolve:32` | straight 0.00; free time over a constant drone | modal grammar, 16 bar(s)/chord; mixolydian, sixteen bars per chord | Pad: `drone_fifths`; Lead: `harmonic_series_melody` (flute) | general practice convention |
| `ambient_piano` | Ambient piano | ambient | 4/4 | 56-76 (66) | F lydian | `a1:16,b:16,a2:16,coda:8` | straight 0.00; slow sustained notes, rubato-like humanization | ambient grammar, 4 bar(s)/chord; lydian major, four bars per chord | Piano: `tintinnabuli` (acoustic_piano); Pad: `pad_voice_led` (synth_pad) | general practice convention |
| `generative_ambient` | Generative ambient | ambient | 4/4 | 60-90 (72) | A minor | `emerge:16,drift1:32,bloom:32,drift2:32,dissolve:16` | straight 0.00; slowly phasing arpeggio layers without drums | ambient grammar, 4 bar(s)/chord; consonant minor, four bars per chord | Pad: `life_texture`; Arpeggio: `ax_phase_shift` (arp_synth); Lead: `zipf_melody` (flute) from energy 0.3; Bass: `drone_fifths` (synth_bass) | S054, S058 |
| `serial_twelve_tone` | Twelve-tone serial | experimental | 4/4 | 72-108 (88) | C minor | `a1:16,b:16,a2:16` | straight 0.00; straight metre with irregular row-driven rhythm | classical grammar, 2 bar(s)/chord; pitch material from the row; chords from the minor grammar as backdrop | Lead: `twelve_tone_row` (clarinet); Strings: `twelve_tone_retrograde_inversion` (strings); Piano: `comp_block` (acoustic_piano) from energy 0.4 | general practice convention |
| `minimalist_process` | Minimalist process | experimental | 4/4 | 120-160 (140) | E major | `process1:32,process2:32,process3:32,process4:32` | straight 0.00; steady pulse, patterns drift by phase and addition | ambient grammar, 8 bar(s)/chord; static consonant major, eight bars per chord | Piano: `phasing_process` (acoustic_piano); Lead: `additive_process` (flute); Bass: `bass_pedal` (cello) | S058, S059 |
| `stochastic_sieve` | Stochastic sieve | experimental | 5/4 | 60-120 (90) | B phrygian | `cloud1:24,cloud2:24,cloud3:24` | straight 0.00; 5/4 with probabilistic (Poisson) onsets | modal grammar, 4 bar(s)/chord; sieve pitch sets over a phrygian modal backdrop | Lead: `xenakis_sieve` (clarinet); Percussion: `poisson_onsets`; Strings: `levy_flight_melody` (strings) | S052 |
| `fractal_lsystem` | L-system fractal | experimental | 4/4 | 80-120 (100) | G lydian | `axiom:8,gen1:16,gen2:32,gen3:16` | straight 0.00; self-similar rhythms from rewriting systems | ambient grammar, 2 bar(s)/chord; lydian major backdrop, two bars per chord | Lead: `lsys_koch_melody` (synth_lead); Arpeggio: `lsys_plant_branching` (arp_synth); Bass: `lsys_dragon_turns` (synth_bass) | S053 |
| `polymetric_additive` | Polymetric additive | experimental | 7/8 | 100-150 (126) | A dorian | `intro:8,a1:16,b:16,a2:16,outro:8` | straight 0.00; 7/8 additive groupings against cross-rhythms | modal grammar, 2 bar(s)/chord; dorian modal harmony, two bars per chord | Drums: `euclid_drum_layers`; Guitar: `additive_meter_riff` (clean_guitar); Lead: `is_stern_brocot_polyrhythm` (synth_lead); Bass: `rg_additive_grouping` (synth_bass) | S021 |
| `spectral_drift` | Spectral drift | experimental | 4/4 | 50-80 (64) | C major | `emerge:16,bloom:32,rise:16,dissolve:16` | straight 0.00; no pulse emphasis; continuous glissando-like ascent | classical grammar, 4 bar(s)/chord; functional major backdrop, four bars per chord | Lead: `shepard_ascent` (synth_lead); Pad: `ambient_texture` (synth_pad); Strings: `fourier_contour` (strings) from energy 0.3 | general practice convention |
| `funk` | Funk | popular | 4/4 | 95-115 (104) | E dorian | `intro:4,verse1:16,chorus1:8,verse2:16,chorus2:8,bridge:8,vamp:16,outro:4` | swing_16th 0.50; syncopated 16ths with ghost notes and moderate swing | modal grammar, 4 bar(s)/chord; dorian vamp, four bars per chord | Drums: `drums_breakbeat`; Bass: `bass_syncopated` (electric_bass); Guitar: `gv_ghost_variation` (clean_guitar); Brass: `rg_complementary` (brass_section) from energy 0.55 | S020 |
| `boom_bap` | Boom-bap | popular | 4/4 | 84-96 (90) | A minor | `intro:4,verse1:16,hook1:8,verse2:16,hook2:8,verse3:16,hook3:8,outro:4` | mpc_58 0.75; strong MPC-style 16th swing, kick and snare backbeat | jazz grammar, 2 bar(s)/chord; minor seventh chords from the jazz grammar, two bars per chord | Drums: `pc_breakbeat_variation`; Bass: `bass_root_fifth` (synth_bass); Piano: `comp_block` (electric_piano); Lead: `motif_repetition` (flute) from energy 0.5 | general practice convention |

#### Popular-song profiles (MG-635)

Profiles appended after the MG-250 profiles (none of the earlier 52 changed): five from MG-635 and two heavy ones,
`industrial_metal` and `metal`, from MG-3743. Each convention is mapped to its
register source and locator in [docs/lab/engineering/research/studio-research-notes.md](../lab/engineering/research/studio-research-notes.md#mg-635-genre-presets-conventions-and-sources). Each
profile also carries calibrated metric bands (`GenreProfile::bands`: the range its own songs for seeds 1..8 fall in,
widened by 0.05) and a weight profile of the same name, and has an original MGL fixture under
`tests/fixtures/mgl/genres/` that lints without errors and passes the hard gate (CTest `core.genre_presets`).

| id | name | family | metre | tempo BPM (default) | key | form | groove and feel | harmony | roles | sources |
|---|---|---|---|---|---|---|---|---|---|---|
| `pop` | Pop | popular | 4/4 | 96-124 (112) | C major | `intro:4,verse1:16,prechorus1:8,chorus1:16,verse2:16,prechorus2:8,chorus2:16,bridge:8,chorus3:16,outro:4` | straight 0.00; straight backbeat, snare on two and four | pop grammar, 1 bar(s)/chord; diatonic major, IV and vi colour | Drums: `drums_rock` from energy 0.3; Bass: `bass_root_fifth` (electric_bass); Piano: `comp_broken` (acoustic_piano); Pad: `pad_voice_led` (synth_pad) from energy 0.45; Lead: `motif_repetition` (synth_lead) | S1257, S1258 |
| `rock` | Rock | popular | 4/4 | 100-140 (120) | E major | `intro:8,verse1:16,chorus1:16,verse2:16,chorus2:16,solo:16,chorus3:16,outro:8` | straight 0.00; live-band backbeat, bass following the kick | pop grammar, 1 bar(s)/chord; strong IV-I motion | Drums: `drums_rock`; Bass: `bass_octave` (electric_bass); Guitar: `comp_ostinato` (clean_guitar); Lead: `call_response` (clean_guitar) from energy 0.3 | S1258, S1121, S1120, S1257 |
| `lofi_hiphop` | Lo-fi hip-hop | popular | 4/4 | 60-84 (74) | F major | `intro:4,loop1:16,loop2:16,break:8,loop3:16,outro:4` | swing_16th 0.25; light 16th swing (about 1.2:1), relaxed placement | jazz grammar, 1 bar(s)/chord; seventh-chord loop | Drums: `drums_breakbeat` from energy 0.3; Bass: `gv_laid_back_bass` (electric_bass); Piano: `comp_comping` (electric_piano); Lead: `contour_descending` (clean_guitar) from energy 0.5 | S1250, S1251, S1252, S1253 |
| `rnb` | R&B | popular | 4/4 | 60-100 (80) | Eb major | `intro:4,verse1:16,chorus1:16,verse2:16,chorus2:16,bridge:8,chorus3:16,outro:8` | laid_back 0.25; laid-back groove, ghost notes, anticipating bass | jazz grammar, 1 bar(s)/chord; extended-chord loops | Drums: `drums_broken_beat`; Bass: `bi_syncopated_anticipation` (electric_bass); Piano: `gv_ghost_variation` (electric_piano); Strings: `pad_voice_led` (strings) from energy 0.45; Lead: `ornamented_phrase` (synth_lead) | S1256, S1253 |
| `trap` | Trap | popular | 4/4 | 130-160 (140) | C#/Db minor | `intro:8,hook1:16,verse1:16,hook2:16,verse2:16,hook3:16,outro:8` | straight 0.00; half-time snare at a doubled tempo, triplet layer, near-quantized | pop grammar, 2 bar(s)/chord; natural minor static loop | Drums: `drums_half_time`; Percussion: `rg_hemiola` from energy 0.3; Bass: `bass_pedal` (synth_bass); Chords: `comp_ostinato` (electric_piano); Lead: `contour_inverted_arch` (synth_lead) from energy 0.4 | S1254, S1255, S1253 |
| `industrial_metal` | Industrial metal | electronic | 4/4 | 100-150 (128) | E phrygian | `intro:8,verse1:16,chorus1:16,verse2:16,chorus2:16,breakdown:8,chorus3:16,outro:8` | straight 0.00; machine-tight four-on-the-floor with a metallic percussion layer | modal grammar, 4 bar(s)/chord; static phrygian harmony | Drums: `drums_four_on_floor`; Percussion: `euclid_drum_layers` from energy 0.3; Bass: `bass_pedal` (synth_bass); Guitar: `comp_ostinato` (distortion_guitar); Lead: `motif_repetition` (synth_lead) from energy 0.6 | general practice convention (MG-3743) |
| `metal` | Metal | popular | 4/4 | 100-180 (150) | E minor | `intro:8,riff:8,verse1:16,chorus1:16,verse2:16,chorus2:16,solo:16,chorus3:16,outro:8` | straight 0.00; fast straight rock drums with the bass on the kick | modal grammar, 2 bar(s)/chord; natural minor riffs | Drums: `drums_rock`; Bass: `bass_root_fifth` (picked_bass); Guitar: `comp_ostinato` (distortion_guitar); Lead: `additive_meter_riff` (overdriven_guitar) from energy 0.3 | general practice convention (MG-3743) |

### Arrangement templates (MG-251)

108 form templates: the 8 historical MG-060 templates (unchanged) and 100 templates added in MG-251. Any template
id or alias can be used wherever a form name is accepted (`ComposeRequest::form`, `midigenesis generate --form`,
AI plans). API: `include/midigenesis/generators/arrangement_templates.h`.

**Section syntax.** Each section is `label:bars:energy:ROLES`. Energy (0..1) drives the song engine's per-section
intensity; ROLES lists the instrument roles that play in that section (D drums, B bass, K piano, C chords, P pad,
S strings, A arpeggio, G guitar, L lead, W winds, R brass, X percussion). When a song is composed from a new
template, a track is silent in sections that do not list its role (on top of the preset's energy thresholds);
roles the preset does not have produce nothing.

**Duration.** beats = bars x numerator x 4 / denominator; minutes = beats / nominal tempo (quarter-note BPM). Each
template declares a window and the test suite checks the nominal duration falls inside it (1..20 minutes). Other
tempi scale the length.

**Distinctness.** Structural distance = mean of section-type edit distance (normalised), capped |log2| total-beat
ratio, metre mismatch and doubled mean energy-curve difference (64 samples); every pair involving a new template is
at least 0.10 apart (`test_arrangement_templates`).

Templates are generic, widely taught form conventions; none reproduces the structure of a specific song or
recording. "Sources" names research register entries that inform a form; "general practice convention" means unsourced
common practice.

#### Historical templates (MG-060, unchanged)

`progressive_trance`, `pop`, `edm_short`, `classical_aba`, `ambient_arc`, `jazz_aaba`, `rock`, `cinematic`
(sections in `src/generators/rhythm_arrangement.cpp`; energies from section labels; all roles in every section).

#### New templates (MG-251)

| id | aliases | family | metre | tempo | bars | minutes (window) | sections | sources |
|---|---|---|---|---|---|---|---|---|
| `song_radio_single` | `radio_edit_song` | song | 4/4 | 116 | 112 | 3.86 (3-4) | Radio single: Verse, pre-chorus and chorus twice, a bridge and a final lifted chorus. Sections: intro 4 @0.3 `[DBKG]`, verse1 16 @0.5 `[DBKGL]`, prechorus1 8 @0.65 `[DBKGLP]`, chorus1 16 @0.8 `[DBKGLPS]`, verse2 16 @0.5 `[DBKGL]`, prechorus2 8 @0.65 `[DBKGLP]`, chorus2 16 @0.85 `[DBKGLPS]`, bridge 8 @0.55 `[BKPL]`, chorus3 16 @0.95 `[DBKGLPS]`, outro 4 @0.3 `[KP]` | S017 |
| `song_extended_single` | `album_version` | song | 4/4 | 108 | 152 | 5.63 (4.5-6) | Extended single: Album-length song with an instrumental solo and a doubled final chorus. Sections: intro 8 @0.3 `[KP]`, verse1 16 @0.45 `[DBKL]`, prechorus1 8 @0.6 `[DBKLP]`, chorus1 16 @0.8 `[DBKGLPS]`, verse2 16 @0.5 `[DBKGL]`, prechorus2 8 @0.65 `[DBKGLP]`, chorus2 16 @0.85 `[DBKGLPS]`, solo 16 @0.75 `[DBKGL]`, bridge 8 @0.5 `[BKP]`, chorus3 16 @0.95 `[DBKGLPS]`, chorus4 16 @0.9 `[DBKGLPS]`, outro 8 @0.25 `[KP]` | general practice convention |
| `song_ballad` | `slow_ballad` | song | 4/4 | 72 | 64 | 3.56 (3.5-5) | Ballad: Slow song growing from piano alone to full strings and drums by the last chorus. Sections: intro 4 @0.2 `[K]`, verse1 8 @0.35 `[KL]`, verse2 8 @0.4 `[BKL]`, chorus1 8 @0.6 `[BKLS]`, verse3 8 @0.45 `[BKLS]`, chorus2 8 @0.7 `[DBKLS]`, bridge 8 @0.55 `[BKS]`, chorus3 8 @0.85 `[DBKLSP]`, outro 4 @0.2 `[K]` | general practice convention |
| `song_aaba` | `thirty_two_bar_song` | song | 4/4 | 120 | 72 | 2.40 (2-3) | AABA song: Two 32-bar AABA choruses with an intro and a tag ending. Sections: intro 4 @0.3 `[BK]`, a1 8 @0.5 `[DBKL]`, a2 8 @0.55 `[DBKL]`, b 8 @0.65 `[DBKLS]`, a3 8 @0.6 `[DBKL]`, a4 8 @0.55 `[DBKL]`, a5 8 @0.6 `[DBKL]`, b2 8 @0.7 `[DBKLS]`, a6 8 @0.65 `[DBKL]`, tag 4 @0.4 `[BKL]` | S049 |
| `song_verse_chorus_short` | `short_song` | song | 4/4 | 124 | 48 | 1.55 (1.5-2.5) | Short verse-chorus: Compact verse-chorus song with eight-bar sections. Sections: intro 4 @0.3 `[DBG]`, verse1 8 @0.5 `[DBGL]`, chorus1 8 @0.8 `[DBGLC]`, verse2 8 @0.55 `[DBGL]`, chorus2 8 @0.85 `[DBGLC]`, chorus3 8 @0.9 `[DBGLC]`, outro 4 @0.3 `[BG]` | general practice convention |
| `song_jingle` | `sixty_second_spot` | song | 4/4 | 128 | 34 | 1.06 (1-1.3) | Jingle: One-minute spot: hook, short verse, hook and a two-bar button ending. Sections: hook1 8 @0.7 `[DBKL]`, verse 16 @0.55 `[DBKL]`, hook2 8 @0.85 `[DBKLP]`, button 2 @0.6 `[DBKL]` | general practice convention |
| `song_strophic` | `aaa_song` | song | 4/4 | 96 | 88 | 3.67 (3-4.5) | Strophic song: Five strophes of the same 16-bar music framed by a short intro and outro. Sections: intro 4 @0.3 `[G]`, strophe1 16 @0.5 `[GBL]`, strophe2 16 @0.5 `[GBL]`, strophe3 16 @0.5 `[GBL]`, strophe4 16 @0.5 `[GBL]`, strophe5 16 @0.5 `[GBL]`, outro 4 @0.3 `[G]` | general practice convention |
| `song_waltz_ballad` | `three_four_ballad` | song | 3/4 | 90 | 104 | 3.47 (3-4.5) | Waltz ballad: Triple-metre song with sixteen-bar verse and chorus. Sections: intro 8 @0.3 `[K]`, verse1 16 @0.45 `[BKL]`, chorus1 16 @0.7 `[BKLS]`, verse2 16 @0.5 `[BKL]`, chorus2 16 @0.75 `[BKLS]`, bridge 8 @0.55 `[KS]`, chorus3 16 @0.85 `[DBKLS]`, outro 8 @0.25 `[K]` | general practice convention |
| `song_six_eight_ballad` | `six_eight_ballad` | song | 6/8 | 60 | 64 | 3.20 (3-4.5) | Compound ballad: 6/8 ballad in eight-bar sections with a doubled closing chorus. Sections: intro 4 @0.25 `[G]`, verse1 8 @0.4 `[BGL]`, chorus1 8 @0.65 `[BGLS]`, verse2 8 @0.45 `[BGL]`, chorus2 8 @0.7 `[DBGLS]`, bridge 8 @0.55 `[GS]`, chorus3 8 @0.85 `[DBGLS]`, chorus4 8 @0.8 `[DBGLS]`, outro 4 @0.25 `[G]` | general practice convention |
| `song_rock_anthem` | `arena_rock_form` | song | 4/4 | 132 | 120 | 3.64 (3.5-4.5) | Rock anthem: Guitar-driven form with a solo, a drum breakdown and a climactic last chorus. Sections: intro 8 @0.6 `[DBG]`, verse1 16 @0.55 `[DBGL]`, chorus1 16 @0.85 `[DBGLC]`, verse2 16 @0.6 `[DBGL]`, chorus2 16 @0.9 `[DBGLC]`, solo 16 @0.9 `[DBGL]`, breakdown 8 @0.4 `[DG]`, chorus3 16 @1.0 `[DBGLC]`, outro 8 @0.7 `[DBG]` | general practice convention |
| `song_punk_short` | `two_minute_punk` | song | 2/4 | 180 | 100 | 1.11 (1-1.5) | Fast short song: Fast duple-metre song with full energy throughout and a short break. Sections: intro 8 @0.8 `[DBG]`, verse1 16 @0.8 `[DBGL]`, chorus1 16 @0.95 `[DBGL]`, verse2 16 @0.8 `[DBGL]`, chorus2 16 @0.95 `[DBGL]`, break 8 @0.6 `[DG]`, chorus3 16 @1.0 `[DBGL]`, end 4 @0.9 `[DBG]` | general practice convention |
| `song_key_lift` | `power_ballad` | song | 4/4 | 76 | 96 | 5.05 (4.5-6) | Ballad with final lift: Slow build to a lifted final chorus (a key change is a performance choice, not encoded). Sections: intro 8 @0.2 `[K]`, verse1 16 @0.35 `[KL]`, chorus1 8 @0.6 `[BKLS]`, verse2 16 @0.45 `[BKLS]`, chorus2 8 @0.7 `[DBKLS]`, bridge 8 @0.6 `[DBKS]`, solo 8 @0.75 `[DBKGL]`, lift 8 @0.9 `[DBKGLS]`, chorus3 8 @1.0 `[DBKGLS]`, outro 8 @0.3 `[KS]` | general practice convention |
| `song_blues_twelve` | `blues_song` | song | 4/4 | 100 | 92 | 3.68 (3-4.5) | Twelve-bar blues song: Twelve-bar choruses with two instrumental choruses before the last sung one. Sections: intro 4 @0.4 `[DBG]`, chorus1 12 @0.6 `[DBGKL]`, chorus2 12 @0.6 `[DBGKL]`, chorus3 12 @0.6 `[DBGKL]`, chorus4 12 @0.6 `[DBGKL]`, solo1 12 @0.8 `[DBGK]`, solo2 12 @0.85 `[DBGK]`, chorus5 12 @0.7 `[DBGKL]`, outro 4 @0.4 `[DBG]` | general practice convention |
| `song_gospel_call` | `shout_song` | song | 12/8 | 72 | 52 | 4.33 (3-4.5) | Call-and-response shout: 12/8 call-and-response sections building to a vamp and shout chorus. Sections: intro 2 @0.4 `[KB]`, call1 8 @0.55 `[DBKL]`, response1 8 @0.65 `[DBKLW]`, call2 8 @0.6 `[DBKL]`, response2 8 @0.7 `[DBKLW]`, vamp 8 @0.85 `[DBKLW]`, shout 8 @1.0 `[DBKLWR]`, outro 2 @0.4 `[KB]` | general practice convention |
| `song_acoustic_session` | `unplugged_form` | song | 4/4 | 88 | 72 | 3.27 (3-4) | Acoustic session song: Guitar song with a short instrumental break and hand percussion in later choruses. Sections: intro 4 @0.25 `[G]`, verse1 16 @0.4 `[GL]`, chorus1 8 @0.6 `[GLB]`, verse2 16 @0.45 `[GLB]`, chorus2 8 @0.65 `[GLBX]`, instrumental 8 @0.55 `[GBW]`, chorus3 8 @0.7 `[GLBX]`, outro 4 @0.25 `[G]` | general practice convention |
| `song_double_chorus` | `post_chorus_form` | song | 4/4 | 120 | 88 | 2.93 (2.5-3.5) | Double-chorus pop: Chorus followed by a wordless post-chorus hook each time. Sections: intro 4 @0.4 `[DBA]`, verse1 8 @0.5 `[DBAL]`, prechorus1 4 @0.65 `[DBALP]`, chorus1 8 @0.85 `[DBALPC]`, postchorus1 8 @0.9 `[DBAC]`, verse2 8 @0.55 `[DBAL]`, prechorus2 4 @0.7 `[DBALP]`, chorus2 8 @0.9 `[DBALPC]`, postchorus2 8 @0.95 `[DBAC]`, bridge 8 @0.5 `[BAP]`, chorus3 8 @1.0 `[DBALPC]`, postchorus3 8 @0.9 `[DBAC]`, outro 4 @0.3 `[AP]` | general practice convention |
| `dance_club_extended` | `extended_mix` | dance | 4/4 | 124 | 176 | 5.68 (5.5-7) | Club extended mix: DJ (disc jockey)-friendly long intro and outro around two drops. Sections: intro 32 @0.4 `[DB]`, build1 16 @0.6 `[DBA]`, drop1 32 @0.9 `[DBACL]`, breakdown 16 @0.35 `[PA]`, build2 16 @0.65 `[DBAP]`, drop2 32 @0.95 `[DBACLP]`, outro 32 @0.4 `[DB]` | S020 |
| `dance_radio_edit` | `dance_short_edit` | dance | 4/4 | 126 | 104 | 3.30 (3-4) | Dance radio edit: Shortened club structure for broadcast length. Sections: intro 8 @0.4 `[DB]`, build1 8 @0.6 `[DBA]`, drop1 16 @0.9 `[DBACL]`, breakdown 16 @0.35 `[PL]`, build2 8 @0.7 `[DBAP]`, drop2 32 @0.95 `[DBACLP]`, outro 16 @0.4 `[DB]` | S020 |
| `dance_dj_tool` | `mix_tool` | dance | 4/4 | 126 | 256 | 8.13 (7-9) | DJ tool: Percussive mix tool with very long rhythm-only intro and outro for beat matching. Sections: intro 64 @0.4 `[D]`, groove1 64 @0.6 `[DB]`, peak 32 @0.8 `[DBA]`, groove2 64 @0.6 `[DB]`, outro 32 @0.4 `[D]` | general practice convention |
| `dance_trance_epic` | `trance_long` | dance | 4/4 | 138 | 240 | 6.96 (6.5-8) | Epic trance: Long-form trance with an extended melodic breakdown and a 64-bar climax. Sections: intro 32 @0.4 `[DB]`, build1 32 @0.6 `[DBA]`, theme 32 @0.8 `[DBALP]`, breakdown 32 @0.3 `[PSL]`, build2 16 @0.7 `[DBAP]`, climax 64 @1.0 `[DBALPS]`, outro 32 @0.35 `[DB]` | general practice convention |
| `dance_progressive_journey` | `progressive_long` | dance | 4/4 | 122 | 320 | 10.49 (10-12) | Progressive journey: Slow layering in 32-bar steps with two peaks and a quiet valley. Sections: intro 32 @0.3 `[D]`, layer1 32 @0.45 `[DB]`, layer2 32 @0.55 `[DBA]`, peak1 32 @0.75 `[DBAP]`, valley 32 @0.35 `[PA]`, layer3 32 @0.6 `[DBAP]`, peak2 64 @0.9 `[DBAPL]`, release 32 @0.5 `[DBP]`, outro 32 @0.3 `[D]` | general practice convention |
| `dance_dnb` | `dnb_form` | dance | 4/4 | 174 | 240 | 5.52 (4.5-6) | Drum and bass form: Long intro for mixing, two 64-bar drops around a breakdown. Sections: intro 32 @0.4 `[DP]`, drop1 64 @0.95 `[DBPL]`, breakdown 32 @0.3 `[PL]`, build 16 @0.7 `[DBP]`, drop2 64 @1.0 `[DBPL]`, outro 32 @0.4 `[DP]` | general practice convention |
| `dance_halftime` | `halftime_form` | dance | 4/4 | 140 | 128 | 3.66 (3.5-4.5) | Half-time bass form: Build-drop pairs at a fast tempo felt in half time. Sections: intro 16 @0.4 `[DP]`, build1 8 @0.65 `[DBA]`, drop1 32 @0.95 `[DBAL]`, breakdown 16 @0.35 `[PL]`, build2 8 @0.7 `[DBA]`, drop2 32 @1.0 `[DBAL]`, outro 16 @0.4 `[DP]` | general practice convention |
| `dance_two_step` | `garage_form` | dance | 4/4 | 132 | 128 | 3.88 (3.5-4.5) | Two-step garage form: Song-structured club form with an instrumental dub section. Sections: intro 16 @0.4 `[DB]`, verse1 16 @0.55 `[DBCL]`, chorus1 16 @0.8 `[DBCLP]`, verse2 16 @0.55 `[DBCL]`, chorus2 16 @0.85 `[DBCLP]`, dub 16 @0.6 `[DB]`, chorus3 16 @0.85 `[DBCLP]`, outro 16 @0.4 `[DB]` | S020 |
| `dance_techno_hypnotic` | `techno_long` | dance | 4/4 | 130 | 256 | 7.88 (7-9) | Hypnotic techno: Repetitive form evolving by layering over long 32- and 64-bar blocks. Sections: intro 32 @0.4 `[D]`, groove1 64 @0.6 `[DB]`, tension 32 @0.75 `[DBA]`, peak 64 @0.85 `[DBAX]`, release 32 @0.5 `[DB]`, outro 32 @0.35 `[D]` | general practice convention |
| `dance_minimal_long` | `minimal_extended` | dance | 4/4 | 124 | 480 | 15.48 (14-16) | Minimal long-form: Very long minimal piece changing one layer at a time over 96-bar phases. Sections: intro 64 @0.35 `[D]`, phase1 96 @0.55 `[DBX]`, phase2 96 @0.55 `[DBX]`, phase3 96 @0.55 `[DBX]`, peak 64 @0.7 `[DBXA]`, outro 64 @0.35 `[D]` | S059 |
| `dance_house` | `house_form` | dance | 4/4 | 124 | 208 | 6.71 (5.5-7) | House form: Groove-based house arrangement with hook sections and a breakdown. Sections: intro 32 @0.4 `[DB]`, groove1 32 @0.6 `[DBC]`, vocal_hook 32 @0.8 `[DBCLP]`, breakdown 16 @0.35 `[PC]`, groove2 32 @0.75 `[DBCL]`, hook2 32 @0.85 `[DBCLP]`, outro 32 @0.4 `[DB]` | S020 |
| `dance_breakbeat` | `breaks_form` | dance | 4/4 | 132 | 176 | 5.33 (4.5-6) | Breakbeat form: Breakbeat arrangement with 32-bar sections. Sections: intro 16 @0.4 `[DG]`, verse1 32 @0.6 `[DBGL]`, peak1 32 @0.85 `[DBGLP]`, breakdown 16 @0.35 `[PL]`, verse2 32 @0.65 `[DBGL]`, peak2 32 @0.9 `[DBGLP]`, outro 16 @0.4 `[DG]` | S021 |
| `dance_electro` | `electro_form` | dance | 4/4 | 126 | 176 | 5.59 (5-6) | Electro form: Riff-based electro with alternating A and B sections. Sections: intro 16 @0.45 `[DA]`, a1 32 @0.65 `[DBAL]`, b1 16 @0.8 `[DBALP]`, a2 32 @0.7 `[DBAL]`, b2 16 @0.85 `[DBALP]`, break 16 @0.4 `[A]`, a3 32 @0.75 `[DBAL]`, outro 16 @0.4 `[DA]` | general practice convention |
| `dance_chiptune_loop` | `game_loop_8bit` | dance | 4/4 | 150 | 72 | 1.92 (1.5-2.5) | Chiptune loop: Looping AB AB form typical of game music, with a short ending. Sections: intro 4 @0.5 `[DA]`, a1 16 @0.7 `[DBAL]`, b1 16 @0.75 `[DBAL]`, a2 16 @0.8 `[DBAL]`, b2 16 @0.85 `[DBAL]`, ending 4 @0.6 `[DAL]` | general practice convention |
| `dance_synthwave` | `retro_synth_form` | dance | 4/4 | 100 | 152 | 6.08 (5.5-6.5) | Synthwave form: Synth-pop form with a long intro, an instrumental interlude and solo, and a doubled final chorus. Sections: intro 16 @0.4 `[DAP]`, verse1 16 @0.55 `[DBAPL]`, chorus1 16 @0.8 `[DBAPLC]`, interlude 8 @0.5 `[AP]`, verse2 16 @0.6 `[DBAPL]`, chorus2 16 @0.85 `[DBAPLC]`, solo 16 @0.8 `[DBAPL]`, chorus3 16 @0.9 `[DBAPLC]`, chorus4 16 @0.85 `[DBAPLC]`, outro 16 @0.3 `[AP]` | general practice convention |
| `dance_downtempo` | `chill_form` | dance | 4/4 | 92 | 104 | 4.52 (4.5-6) | Downtempo form: Relaxed groove and theme pairs with a short interlude. Sections: intro 16 @0.3 `[PK]`, groove1 16 @0.45 `[DBPK]`, theme1 16 @0.6 `[DBPKL]`, interlude 8 @0.35 `[PK]`, groove2 16 @0.5 `[DBPK]`, theme2 16 @0.65 `[DBPKL]`, outro 16 @0.3 `[PK]` | general practice convention |
| `dance_trip_hop` | `trip_hop_form` | dance | 4/4 | 80 | 112 | 5.60 (5-6) | Trip-hop form: Slow song-form with short hooks, an interlude and an instrumental section; strings from the intro. Sections: intro 16 @0.3 `[DS]`, verse1 16 @0.5 `[DBSL]`, hook1 8 @0.7 `[DBSLP]`, interlude1 8 @0.35 `[SP]`, verse2 16 @0.55 `[DBSL]`, hook2 8 @0.75 `[DBSLP]`, instrumental 16 @0.6 `[DBSP]`, hook3 8 @0.8 `[DBSLP]`, outro 16 @0.25 `[S]` | general practice convention |
| `dance_ambient_techno` | `ambient_techno_form` | dance | 4/4 | 118 | 320 | 10.85 (9-11) | Ambient techno: Beatless intro and outro around long pulsing sections. Sections: intro 32 @0.3 `[P]`, pulse1 64 @0.5 `[DP]`, theme 64 @0.65 `[DBPL]`, drift 64 @0.4 `[PA]`, pulse2 64 @0.6 `[DBPA]`, outro 32 @0.3 `[P]` | general practice convention |
| `jazz_aaba_choruses` | `standard_aaba_blowing` | jazz | 4/4 | 160 | 176 | 4.40 (3.5-5) | AABA with solos: Head, three 32-bar solo choruses, head and tag. Sections: intro 8 @0.4 `[BK]`, head1 32 @0.55 `[DBKL]`, solo1 32 @0.7 `[DBKL]`, solo2 32 @0.75 `[DBKL]`, solo3 32 @0.7 `[DBK]`, head2 32 @0.6 `[DBKL]`, tag 8 @0.45 `[DBKL]` | S049 |
| `jazz_blues_choruses` | `jazz_blues_blowing` | jazz | 4/4 | 140 | 128 | 3.66 (3-4.5) | Blues choruses: Twelve-bar head twice, six solo choruses and the head twice. Sections: intro 4 @0.4 `[BK]`, head1 12 @0.55 `[DBKL]`, head2 12 @0.55 `[DBKL]`, solo1 12 @0.75 `[DBKL]`, solo2 12 @0.75 `[DBKL]`, solo3 12 @0.75 `[DBKL]`, solo4 12 @0.75 `[DBKL]`, solo5 12 @0.75 `[DBKL]`, solo6 12 @0.75 `[DBKL]`, head3 12 @0.6 `[DBKL]`, head4 12 @0.6 `[DBKL]`, ending 4 @0.4 `[DBK]` | S049 |
| `jazz_rhythm_changes` | `aaba_fast_blowing` | jazz | 4/4 | 200 | 160 | 3.20 (2.5-3.5) | Rhythm-changes form: Fast 32-bar AABA choruses including a chorus of traded fours. Sections: head1 32 @0.6 `[DBKL]`, solo1 32 @0.75 `[DBKL]`, solo2 32 @0.8 `[DBKL]`, trades 32 @0.85 `[DBKL]`, head2 32 @0.65 `[DBKL]` | S049 |
| `jazz_modal_vamp` | `modal_blowing` | jazz | 4/4 | 132 | 208 | 6.30 (5-6.5) | Modal vamp: Long modal solos over vamps framed by the head. Sections: intro 16 @0.4 `[BK]`, head1 32 @0.55 `[DBKL]`, solo1 64 @0.75 `[DBKL]`, solo2 32 @0.8 `[DBK]`, vamp 16 @0.6 `[DBK]`, head2 32 @0.6 `[DBKL]`, outro 16 @0.35 `[BK]` | S049 |
| `jazz_waltz_form` | `three_four_jazz` | jazz | 3/4 | 160 | 144 | 2.70 (2.5-3.5) | Jazz waltz form: 32-bar choruses in 3/4. Sections: intro 8 @0.4 `[BK]`, head1 32 @0.55 `[DBKL]`, solo1 32 @0.7 `[DBKL]`, solo2 32 @0.75 `[DBKL]`, head2 32 @0.6 `[DBKL]`, coda 8 @0.4 `[BKL]` | S049 |
| `jazz_bossa` | `bossa_form` | jazz | 4/4 | 130 | 128 | 3.94 (3-4) | Bossa form: Gentle AB form with an instrumental chorus. Sections: intro 8 @0.35 `[GB]`, a1 16 @0.5 `[DBGL]`, b1 16 @0.6 `[DBGL]`, a2 16 @0.55 `[DBGL]`, solo 32 @0.65 `[DBGW]`, a3 16 @0.55 `[DBGL]`, b2 16 @0.6 `[DBGL]`, outro 8 @0.3 `[GB]` | S021 |
| `jazz_big_band_shout` | `shout_chorus_chart` | jazz | 4/4 | 168 | 208 | 4.95 (4.5-6) | Big-band chart: Head, solos with horn backgrounds, a full-ensemble shout chorus and the head out. Sections: intro 8 @0.5 `[DBKR]`, head1 32 @0.6 `[DBKRW]`, solo1 32 @0.7 `[DBKL]`, solo2 32 @0.75 `[DBKL]`, backgrounds 32 @0.8 `[DBKLRW]`, shout 32 @1.0 `[DBKRW]`, head2 32 @0.7 `[DBKRW]`, coda 8 @0.85 `[DBKRW]` | S049 |
| `jazz_ballad_form` | `rubato_ballad_form` | jazz | 4/4 | 66 | 72 | 4.36 (4-5.5) | Jazz ballad: Slow 32-bar ballad with a half-chorus solo and a short coda. Sections: intro 4 @0.2 `[K]`, head1 32 @0.4 `[BKL]`, solo 16 @0.5 `[BKL]`, head2 16 @0.45 `[BKL]`, coda 4 @0.25 `[KL]` | S049 |
| `jazz_latin_montuno` | `montuno_form` | jazz | 4/4 | 184 | 216 | 4.70 (4.5-6) | Latin montuno form: Head, montuno vamps around solos, head out; clave-driven percussion throughout. Sections: intro 16 @0.5 `[XBK]`, head1 32 @0.65 `[XDBKL]`, montuno1 32 @0.8 `[XDBK]`, solo1 32 @0.8 `[XDBKL]`, solo2 32 @0.85 `[XDBKL]`, montuno2 32 @0.9 `[XDBKR]`, head2 32 @0.7 `[XDBKL]`, coda 8 @0.6 `[XDBK]` | S021 |
| `jazz_five_four` | `five_four_jazz` | jazz | 5/4 | 168 | 136 | 4.05 (3.5-5) | Quintuple-metre jazz: Head and vamps in 5/4 (3+2 grouping). Sections: intro 8 @0.45 `[DBK]`, head1 16 @0.6 `[DBKL]`, vamp1 16 @0.65 `[DBK]`, solo1 32 @0.75 `[DBKL]`, solo2 32 @0.8 `[DBKL]`, head2 16 @0.6 `[DBKL]`, vamp2 16 @0.5 `[DBK]` | S021 |
| `jazz_minor_blues_waltz` | `minor_blues_three_four` | jazz | 3/4 | 168 | 132 | 2.36 (2-3) | Minor blues waltz: Minor twelve-bar choruses in 3/4 after a vamp intro, six solo choruses and a quieter bass solo chorus. Sections: vamp_intro 8 @0.35 `[BK]`, head1 12 @0.5 `[DBKL]`, head2 12 @0.5 `[DBKL]`, solo1 12 @0.75 `[DBKL]`, solo2 12 @0.75 `[DBKL]`, solo3 12 @0.75 `[DBKL]`, solo4 12 @0.75 `[DBKL]`, solo5 12 @0.75 `[DBKL]`, solo6 12 @0.75 `[DBKL]`, bass_solo 12 @0.4 `[DBK]`, head3 12 @0.6 `[DBKL]`, ending 4 @0.45 `[DBK]` | S049 |
| `jazz_suite` | `extended_jazz_suite` | jazz | 4/4 | 144 | 432 | 12.00 (12-14.5) | Jazz suite: Multi-movement extended work with interludes and a full-ensemble finale. Sections: overture 32 @0.5 `[DBKLR]`, movement1 64 @0.6 `[DBKL]`, interlude1 32 @0.35 `[BK]`, movement2 96 @0.75 `[DBKLW]`, interlude2 32 @0.4 `[BKW]`, movement3 96 @0.85 `[DBKLRW]`, finale 64 @1.0 `[DBKLRW]`, coda 16 @0.5 `[DBKR]` | S049 |
| `classical_sonata_allegro` | `sonata_form` | classical | 4/4 | 132 | 288 | 8.73 (7-9) | Sonata-allegro form: Exposition (with repeat), development, recapitulation and coda. Sections: introduction 8 @0.35 `[SW]`, theme1 24 @0.6 `[SWB]`, transition 16 @0.7 `[SWBR]`, theme2 24 @0.55 `[SWB]`, closing 16 @0.65 `[SWB]`, exposition_repeat 80 @0.6 `[SWB]`, development 48 @0.85 `[SWBR]`, retransition 8 @0.7 `[SWB]`, recap_theme1 24 @0.65 `[SWB]`, recap_theme2 24 @0.6 `[SWB]`, coda 16 @0.8 `[SWBR]` | S017 |
| `classical_rondo` | `abaca_rondo` | classical | 2/4 | 120 | 136 | 2.27 (2-3) | Rondo: Refrain alternating with contrasting episodes (ABACABA). Sections: a1 16 @0.6 `[SWB]`, b 16 @0.5 `[SWB]`, a2 16 @0.6 `[SWB]`, c 32 @0.7 `[SWBR]`, a3 16 @0.65 `[SWB]`, b2 16 @0.55 `[SWB]`, a4 16 @0.7 `[SWB]`, coda 8 @0.75 `[SWBR]` | S017 |
| `classical_minuet_trio` | `minuet_form` | classical | 3/4 | 120 | 120 | 3.00 (3-4.5) | Minuet and trio form: Rounded binary minuet with repeats, a lighter trio and the minuet da capo. Sections: minuet_a 8 @0.55 `[SKB]`, minuet_a_rep 8 @0.55 `[SKB]`, minuet_b 16 @0.6 `[SKB]`, minuet_b_rep 16 @0.6 `[SKB]`, trio_a 8 @0.45 `[SW]`, trio_a_rep 8 @0.45 `[SW]`, trio_b 16 @0.5 `[SWB]`, trio_b_rep 16 @0.5 `[SWB]`, minuet_da_capo_a 8 @0.55 `[SKB]`, minuet_da_capo_b 16 @0.6 `[SKB]` | S017 |
| `classical_theme_variations` | `variation_set` | classical | 4/4 | 96 | 176 | 7.33 (7-8.5) | Theme and variations: A sixteen-bar theme followed by eight variations of contrasting texture and a finale. Sections: theme 16 @0.45 `[KS]`, variation1 16 @0.55 `[KSB]`, variation2 16 @0.55 `[KSB]`, variation3 16 @0.55 `[KSB]`, variation4 16 @0.55 `[KSB]`, variation5 16 @0.35 `[K]`, variation6 16 @0.7 `[KSBW]`, variation7 16 @0.8 `[KSBWR]`, variation8 16 @0.6 `[KS]`, finale 32 @0.9 `[KSBWR]` | S017 |
| `classical_binary_dance` | `binary_form` | classical | 3/4 | 108 | 80 | 2.22 (1.5-2.5) | Binary dance: Two repeated halves; the second modulates back to the tonic. Sections: a 16 @0.55 `[KSB]`, a_repeat 16 @0.55 `[KSB]`, b 24 @0.65 `[KSB]`, b_repeat 24 @0.65 `[KSB]` | S017 |
| `classical_ternary_song` | `aba_song_form` | classical | 4/4 | 84 | 52 | 2.48 (2-3) | Ternary song form: Lyric ABA with a short coda. Sections: a1 16 @0.45 `[KSL]`, b 16 @0.6 `[KSLW]`, a2 16 @0.5 `[KSL]`, coda 4 @0.3 `[KS]` | S017 |
| `classical_march_trio` | `march_form` | classical | 2/4 | 116 | 140 | 2.41 (2-3) | March with trio: Two repeated strains, a lyrical trio, a percussive break and a full final trio. Sections: intro 4 @0.7 `[DRB]`, strain1 16 @0.75 `[DRBW]`, strain1_rep 16 @0.75 `[DRBW]`, strain2 16 @0.8 `[DRBW]`, strain2_rep 16 @0.8 `[DRBW]`, trio 32 @0.55 `[DRBW]`, break 8 @0.9 `[DR]`, trio_final 32 @0.95 `[DRBWL]` | general practice convention |
| `classical_nocturne` | `night_piece_form` | classical | 12/8 | 58 | 40 | 4.14 (4-5.5) | Nocturne form: Slow compound-metre ternary piece for melody and broken-chord accompaniment. Sections: a1 8 @0.35 `[KL]`, a2 8 @0.4 `[KL]`, b 12 @0.6 `[KL]`, a3 8 @0.45 `[KL]`, coda 4 @0.25 `[K]` | S017 |
| `classical_prelude` | `prelude_form` | classical | 4/4 | 88 | 24 | 1.09 (1-1.8) | Short prelude: Single-texture keyboard piece moving from opening through sequence to cadence. Sections: opening 8 @0.45 `[K]`, sequence 8 @0.6 `[K]`, climax 4 @0.75 `[K]`, cadence 4 @0.35 `[K]` | S017 |
| `classical_fugue` | `fugue_form` | classical | 4/4 | 80 | 80 | 4.00 (3-4.5) | Fugue: Exposition, episodes and middle entries, stretto and a closing pedal point. Sections: exposition 16 @0.5 `[KS]`, episode1 8 @0.55 `[KS]`, middle_entry1 12 @0.65 `[KSB]`, episode2 8 @0.6 `[KS]`, middle_entry2 12 @0.7 `[KSB]`, stretto 12 @0.85 `[KSB]`, pedal 8 @0.9 `[KSB]`, final_cadence 4 @0.6 `[KSB]` | S001 |
| `classical_chorale` | `hymn_form` | classical | 4/4 | 72 | 32 | 1.78 (1-2) | Chorale: Eight four-bar phrases each ending in a cadence. Sections: phrase1 4 @0.5 `[SB]`, phrase2 4 @0.5 `[SB]`, phrase3 4 @0.5 `[SB]`, phrase4 4 @0.5 `[SB]`, phrase5 4 @0.5 `[SB]`, phrase6 4 @0.5 `[SB]`, phrase7 4 @0.5 `[SB]`, phrase8 4 @0.5 `[SB]` | S048 |
| `classical_passacaglia` | `ground_bass_form` | classical | 3/4 | 72 | 136 | 5.67 (5-6.5) | Passacaglia: Repeated eight-bar ground in the bass under accumulating variations. Sections: statement1 8 @0.5 `[BS]`, statement2 8 @0.5 `[BS]`, statement3 8 @0.5 `[BS]`, statement4 8 @0.5 `[BS]`, variation1 8 @0.65 `[BSW]`, variation2 8 @0.65 `[BSW]`, variation3 8 @0.65 `[BSW]`, variation4 8 @0.65 `[BSW]`, variation5 8 @0.65 `[BSW]`, variation6 8 @0.65 `[BSW]`, variation7 8 @0.65 `[BSW]`, variation8 8 @0.65 `[BSW]`, intensification1 8 @0.85 `[BSWR]`, intensification2 8 @0.85 `[BSWR]`, intensification3 8 @0.85 `[BSWR]`, intensification4 8 @0.85 `[BSWR]`, close 8 @0.6 `[BS]` | general practice convention |
| `classical_concerto_allegro` | `concerto_form` | classical | 4/4 | 120 | 272 | 9.07 (8.5-10) | Concerto first movement: Orchestral and solo expositions, ritornelli, development, recapitulation, solo cadenza and final tutti. Sections: tutti_exposition 32 @0.75 `[SWRB]`, solo_exposition 48 @0.6 `[KSB]`, tutti_ritornello1 16 @0.8 `[SWRB]`, development 64 @0.75 `[KSWB]`, tutti_ritornello2 16 @0.8 `[SWRB]`, recapitulation 48 @0.65 `[KSWB]`, cadenza 24 @0.5 `[K]`, final_tutti 24 @0.95 `[KSWRB]` | S017 |
| `classical_symphonic_poem` | `tone_poem` | classical | 4/4 | 92 | 432 | 18.78 (17-19.5) | Symphonic poem: Single-movement programmatic arc: dawn, journey, storm, calm, struggle, apotheosis, dusk. Sections: dawn 32 @0.2 `[SW]`, theme_a 48 @0.5 `[SWB]`, journey 64 @0.65 `[SWBR]`, storm 48 @0.95 `[DSWBR]`, calm 48 @0.3 `[SW]`, theme_b 48 @0.55 `[SWBL]`, struggle 64 @0.85 `[DSWBR]`, apotheosis 48 @1.0 `[DSWBRL]`, dusk 32 @0.2 `[SW]` | S062 |
| `classical_scherzo` | `scherzo_form` | classical | 3/4 | 176 | 224 | 3.82 (3.5-4.5) | Scherzo and trio: Fast one-to-a-bar triple metre with a calmer trio and da capo. Sections: scherzo_a 32 @0.75 `[SWB]`, scherzo_b 48 @0.8 `[SWBR]`, scherzo_a2 32 @0.75 `[SWB]`, trio 64 @0.45 `[SW]`, scherzo_da_capo 32 @0.8 `[SWB]`, coda 16 @0.9 `[SWBR]` | S017 |
| `classical_gigue` | `jig_dance_suite` | classical | 12/8 | 120 | 56 | 2.80 (2-3) | Gigue: Compound-metre binary dance movement with both halves repeated. Sections: a 12 @0.6 `[KS]`, a_repeat 12 @0.6 `[KS]`, b 16 @0.7 `[KS]`, b_repeat 16 @0.7 `[KS]` | S017 |
| `score_trailer_build` | `trailer_form` | score | 4/4 | 120 | 80 | 2.67 (2-3) | Trailer build: Three-stage escalation to a climax, a hit button and a quiet tag. Sections: logo 4 @0.2 `[P]`, setup 16 @0.35 `[PS]`, rise1 16 @0.55 `[DPSR]`, rise2 16 @0.75 `[DPSRB]`, climax 16 @1.0 `[DPSRBL]`, button 4 @0.5 `[DR]`, tag 8 @0.3 `[PS]` | S062 |
| `score_underscore_cue` | `dialogue_cue` | score | 4/4 | 70 | 48 | 2.74 (2-3) | Underscore cue: Low-energy bed music with one dramatic shift, entering and leaving softly. Sections: enter 8 @0.2 `[P]`, bed 16 @0.3 `[PS]`, shift 8 @0.4 `[PSL]`, bed2 8 @0.3 `[PS]`, exit 8 @0.15 `[P]` | S062 |
| `score_action_cue` | `chase_cue` | score | 7/8 | 150 | 96 | 2.24 (2-3) | Action cue: Driving 7/8 ostinati and chase sections punctuated by hits and stingers. Sections: hit 4 @0.9 `[DRS]`, ostinato1 16 @0.75 `[DSB]`, chase1 24 @0.9 `[DSBR]`, stinger 4 @1.0 `[DRS]`, ostinato2 16 @0.8 `[DSB]`, chase2 24 @0.95 `[DSBRL]`, resolution 8 @0.5 `[SB]` | S062 |
| `score_title_theme` | `main_title` | score | 4/4 | 104 | 80 | 3.08 (2.5-3.5) | Title theme: Fanfare, two theme statements, development and a full-orchestra return. Sections: fanfare 8 @0.7 `[RDS]`, theme_a 16 @0.6 `[SRBL]`, theme_b 16 @0.7 `[SRBLW]`, development 16 @0.8 `[DSRBL]`, theme_a_full 16 @0.95 `[DSRBLW]`, ending 8 @0.8 `[DSRB]` | S062 |
| `score_suspense` | `tension_cue` | score | 5/4 | 80 | 64 | 4.00 (3-4) | Suspense cue: Rising tension over an irregular 5/4 pulse, peak and sudden release. Sections: drone 12 @0.2 `[P]`, pulse 12 @0.35 `[PX]`, creep 12 @0.5 `[PXS]`, swell 12 @0.7 `[PXSB]`, peak 8 @0.9 `[PXSBR]`, release 8 @0.25 `[P]` | S062 |
| `score_epic_finale` | `finale_cue` | score | 4/4 | 96 | 168 | 7.00 (6.5-8) | Epic finale: Large-scale finale: march, theme, battle, lament and triumph. Sections: prelude 16 @0.4 `[SW]`, march 32 @0.7 `[DSRB]`, theme 32 @0.8 `[DSRBL]`, battle 32 @0.95 `[DSRBLW]`, lament 16 @0.35 `[SW]`, triumph 32 @1.0 `[DSRBLW]`, coda 8 @0.6 `[SR]` | S062 |
| `score_long_suite` | `film_suite` | score | 4/4 | 104 | 512 | 19.69 (19-20) | Score suite: Twenty-minute concert suite of cues tracing a dramatic arc. Sections: opening_titles 32 @0.6 `[DSRBL]`, home_theme 48 @0.4 `[SWL]`, departure 48 @0.55 `[SWB]`, wilderness 64 @0.35 `[PSW]`, first_conflict 48 @0.85 `[DSRB]`, romance 48 @0.45 `[SWL]`, loss 32 @0.25 `[SW]`, gathering 48 @0.65 `[DSRB]`, final_battle 64 @1.0 `[DSRBLW]`, resolution 32 @0.4 `[SWL]`, end_credits 48 @0.6 `[DSRBL]` | S062 |
| `score_montage` | `montage_cue` | score | 4/4 | 112 | 80 | 2.86 (2.5-3.5) | Montage: Steadily accumulating layers for a sequence of short scenes. Sections: start 8 @0.4 `[KP]`, layer1 16 @0.5 `[DKP]`, layer2 16 @0.6 `[DBKP]`, layer3 16 @0.75 `[DBKPL]`, peak 16 @0.85 `[DBKPLS]`, settle 8 @0.45 `[KP]` | general practice convention |
| `score_game_exploration` | `overworld_loop` | score | 3/4 | 96 | 144 | 4.50 (3.5-5) | Exploration loop: Loopable AB AB exploration music in triple metre with a loop transition bar group. Sections: intro 8 @0.3 `[PK]`, a1 32 @0.5 `[PKLB]`, b1 32 @0.55 `[PKLBW]`, a2 32 @0.5 `[PKLB]`, b2 32 @0.6 `[PKLBW]`, transition 8 @0.4 `[PK]` | general practice convention |
| `score_boss_battle` | `boss_theme` | score | 4/4 | 168 | 128 | 3.05 (2.5-3.5) | Battle loop: Intense three-phase battle loop with a loop-point section. Sections: intro 8 @0.8 `[DRS]`, phase1 32 @0.85 `[DSRB]`, phase2 32 @0.9 `[DSRBL]`, bridge 16 @0.7 `[DSB]`, phase3 32 @1.0 `[DSRBLW]`, loop_point 8 @0.85 `[DSRB]` | general practice convention |
| `ambient_arc_long` | `long_ambient_arc` | ambient | 4/4 | 66 | 192 | 11.64 (11-12.5) | Ambient arc: Slow arc from silence to a gentle bloom and back. Sections: emerge 32 @0.15 `[P]`, drift1 48 @0.3 `[PS]`, bloom 32 @0.55 `[PSL]`, drift2 48 @0.35 `[PSA]`, dissolve 32 @0.15 `[P]` | S055 |
| `ambient_drone_long` | `drone_twenty` | ambient | 4/4 | 48 | 240 | 20.00 (19-20) | Long drone: Near-static twenty-minute drone with one overtone episode. Sections: emerge 48 @0.1 `[P]`, hold1 64 @0.2 `[P]`, overtone 48 @0.35 `[PL]`, hold2 64 @0.25 `[PS]`, dissolve 16 @0.1 `[P]` | general practice convention |
| `ambient_sleep` | `night_long` | ambient | 4/4 | 56 | 252 | 18.00 (17-19) | Sleep piece: Monotonically decreasing energy over eighteen minutes. Sections: settle 32 @0.25 `[PK]`, descent1 64 @0.2 `[PK]`, descent2 64 @0.15 `[P]`, deep 64 @0.1 `[P]`, stillness 28 @0.05 `[P]` | general practice convention |
| `ambient_generative` | `process_ambient` | ambient | 4/4 | 72 | 256 | 14.22 (14-16) | Generative ambient form: Four long generations of a process framed by seed and fade sections. Sections: seed 32 @0.2 `[P]`, generation1 48 @0.4 `[PAL]`, generation2 48 @0.4 `[PAL]`, generation3 48 @0.4 `[PAL]`, generation4 48 @0.4 `[PAL]`, fade 32 @0.2 `[P]` | S054 |
| `ambient_piano_form` | `sparse_piano_form` | ambient | 4/4 | 64 | 64 | 4.00 (3.5-5) | Ambient piano form: Sparse ABA piano piece with a long fading coda. Sections: a1 16 @0.3 `[K]`, b 16 @0.4 `[KP]`, a2 16 @0.35 `[KP]`, coda 16 @0.2 `[K]` | general practice convention |
| `ambient_dark` | `dark_drone_form` | ambient | 4/4 | 54 | 160 | 11.85 (11-13) | Dark ambient form: Low-register drones with a single melodic apparition. Sections: abyss 32 @0.2 `[P]`, rumble 48 @0.35 `[PB]`, apparition 32 @0.5 `[PBL]`, rumble2 32 @0.4 `[PB]`, recede 16 @0.15 `[P]` | general practice convention |
| `ambient_meditation` | `meditation_twenty` | ambient | 4/4 | 40 | 192 | 19.20 (19-20) | Meditation: Very slow twenty-minute piece in breath-like long sections. Sections: breath_in 32 @0.15 `[P]`, centre 64 @0.2 `[PL]`, breath_out 32 @0.15 `[P]`, stillness 32 @0.1 `[P]`, return 32 @0.15 `[PL]` | general practice convention |
| `ambient_soundscape` | `landscape_form` | ambient | 4/4 | 70 | 112 | 6.40 (6-7.5) | Soundscape form: Textural scene changes with sparse percussion and arpeggios. Sections: dawn 24 @0.2 `[P]`, motion 32 @0.4 `[PAX]`, clearing 24 @0.5 `[PAL]`, motion2 24 @0.4 `[PAX]`, dusk 8 @0.2 `[P]` | general practice convention |
| `ambient_triple` | `ambient_three_four` | ambient | 3/4 | 60 | 132 | 6.60 (6-7) | Ambient waltz drift: Slow triple-metre ambient piece. Sections: emerge 24 @0.2 `[P]`, drift1 48 @0.35 `[PK]`, bloom 24 @0.5 `[PKL]`, drift2 24 @0.3 `[PK]`, dissolve 12 @0.15 `[P]` | general practice convention |
| `ambient_compound_long` | `ambient_six_eight_long` | ambient | 6/8 | 48 | 240 | 15.00 (15-17) | Compound ambient: Long compound-metre drift with one swell. Sections: emerge 32 @0.15 `[P]`, drift1 64 @0.3 `[PS]`, swell 48 @0.5 `[PSL]`, drift2 64 @0.3 `[PS]`, dissolve 32 @0.15 `[P]` | general practice convention |
| `folk_jig_set` | `jig_aabb_set` | folk | 6/8 | 116 | 128 | 3.31 (2.5-3.5) | Jig set: Two AABB dance tunes each played twice, the second with percussion. Sections: tune1_a1 8 @0.6 `[LGB]`, tune1_a2 8 @0.6 `[LGB]`, tune1_b1 8 @0.65 `[LGB]`, tune1_b2 8 @0.65 `[LGB]`, tune1_a3 8 @0.65 `[LGB]`, tune1_a4 8 @0.65 `[LGB]`, tune1_b3 8 @0.7 `[LGB]`, tune1_b4 8 @0.7 `[LGB]`, tune2_a1 8 @0.75 `[LGBX]`, tune2_a2 8 @0.75 `[LGBX]`, tune2_b1 8 @0.8 `[LGBX]`, tune2_b2 8 @0.8 `[LGBX]`, tune2_a3 8 @0.85 `[LGBX]`, tune2_a4 8 @0.85 `[LGBX]`, tune2_b3 8 @0.9 `[LGBX]`, tune2_b4 8 @0.9 `[LGBX]` | general practice convention |
| `folk_slip_jig` | `nine_eight_tune` | folk | 9/8 | 112 | 96 | 3.86 (3.5-4.5) | Slip jig tune: AABB tune in 9/8 played three times. Sections: a1 8 @0.6 `[LGB]`, a2 8 @0.6 `[LGB]`, b1 8 @0.65 `[LGB]`, b2 8 @0.65 `[LGB]`, a3 8 @0.7 `[LGB]`, a4 8 @0.7 `[LGB]`, b3 8 @0.75 `[LGB]`, b4 8 @0.75 `[LGB]`, a5 8 @0.8 `[LGBX]`, a6 8 @0.8 `[LGBX]`, b5 8 @0.8 `[LGBX]`, b6 8 @0.8 `[LGBX]` | general practice convention |
| `folk_reel` | `reel_aabb` | folk | 4/4 | 112 | 96 | 3.43 (2.5-3.5) | Reel set: Duple dance tune AABB three times with growing accompaniment. Sections: a1 8 @0.65 `[LGB]`, a2 8 @0.65 `[LGB]`, b1 8 @0.7 `[LGB]`, b2 8 @0.7 `[LGB]`, a3 8 @0.75 `[LGBX]`, a4 8 @0.75 `[LGBX]`, b3 8 @0.8 `[LGBX]`, b4 8 @0.8 `[LGBX]`, a5 8 @0.85 `[LGBX]`, a6 8 @0.85 `[LGBX]`, b5 8 @0.85 `[LGBX]`, b6 8 @0.85 `[LGBX]` | general practice convention |
| `folk_waltz_tune` | `folk_waltz_aabb` | folk | 3/4 | 132 | 128 | 2.91 (2-3) | Dance waltz: AABB waltz tune played twice. Sections: a1 16 @0.55 `[LGB]`, a2 16 @0.55 `[LGB]`, b1 16 @0.6 `[LGB]`, b2 16 @0.6 `[LGB]`, a3 16 @0.65 `[LGB]`, a4 16 @0.65 `[LGB]`, b3 16 @0.65 `[LGB]`, b4 16 @0.65 `[LGB]` | general practice convention |
| `folk_bluegrass` | `bluegrass_form` | folk | 2/4 | 180 | 152 | 1.69 (1.5-2) | Breakdown with breaks: Tune, instrumental breaks by different leads and a tag. Sections: kickoff 16 @0.7 `[GBL]`, tune1 32 @0.75 `[GBL]`, break1 32 @0.8 `[GBL]`, break2 32 @0.85 `[GBLW]`, tune2 32 @0.8 `[GBL]`, tag 8 @0.7 `[GBL]` | general practice convention |
| `folk_ballad_strophic` | `story_ballad` | folk | 4/4 | 84 | 112 | 5.33 (5-6.5) | Narrative ballad: Long strophic narrative with an instrumental interlude. Sections: intro 4 @0.25 `[G]`, stanza1 16 @0.45 `[GL]`, stanza2 16 @0.45 `[GL]`, stanza3 16 @0.45 `[GL]`, stanza4 16 @0.45 `[GL]`, interlude 8 @0.4 `[GW]`, stanza5 16 @0.5 `[GLB]`, stanza6 16 @0.5 `[GLB]`, outro 4 @0.25 `[G]` | general practice convention |
| `folk_call_response_work` | `call_response_song` | folk | 4/4 | 100 | 68 | 2.72 (2.5-3.5) | Work-song call and response: Alternating solo calls and group responses over steady percussion. Sections: call1 4 @0.5 `[LX]`, response1 4 @0.7 `[LXW]`, call2 4 @0.5 `[LX]`, response2 4 @0.7 `[LXW]`, call3 4 @0.5 `[LX]`, response3 4 @0.7 `[LXW]`, call4 4 @0.5 `[LX]`, response4 4 @0.7 `[LXW]`, call5 4 @0.5 `[LX]`, response5 4 @0.7 `[LXW]`, call6 4 @0.5 `[LX]`, response6 4 @0.7 `[LXW]`, call7 4 @0.5 `[LX]`, response7 4 @0.7 `[LXW]`, call8 4 @0.5 `[LX]`, response8 4 @0.7 `[LXW]`, outro 4 @0.4 `[X]` | general practice convention |
| `folk_polka` | `two_four_dance` | folk | 2/4 | 120 | 132 | 2.20 (2-3) | Polka: Duple dance with strains, a trio and a return. Sections: intro 4 @0.6 `[GB]`, a1 16 @0.65 `[GBLW]`, a2 16 @0.65 `[GBLW]`, b1 16 @0.7 `[GBLW]`, b2 16 @0.7 `[GBLW]`, trio 32 @0.55 `[GBL]`, a3 16 @0.75 `[GBLW]`, a4 16 @0.75 `[GBLW]` | general practice convention |
| `exp_additive_seven` | `seven_eight_form` | experimental | 7/8 | 140 | 120 | 3.00 (3-4) | Additive 7/8: Riff-based form in 2+2+3 grouping. Sections: intro 8 @0.5 `[DG]`, a1 32 @0.65 `[DGBL]`, b 32 @0.75 `[DGBLA]`, a2 32 @0.7 `[DGBL]`, coda 16 @0.6 `[DGB]` | S021 |
| `exp_progressive_five` | `five_four_prog` | experimental | 5/4 | 120 | 104 | 4.33 (4-5) | Quintuple progressive: Multi-section instrumental in 5/4 with a quiet interlude and climax. Sections: intro 8 @0.5 `[DGB]`, theme 16 @0.65 `[DGBL]`, development 24 @0.75 `[DGBLK]`, interlude 16 @0.4 `[KP]`, theme2 16 @0.7 `[DGBL]`, climax 16 @0.9 `[DGBLKS]`, coda 8 @0.5 `[GK]` | S021 |
| `exp_eleven_eight` | `eleven_eight_form` | experimental | 11/8 | 160 | 120 | 4.12 (3-4.5) | 11/8 cycle: Cyclic form in 11/8 (3+3+3+2). Sections: intro 8 @0.5 `[DX]`, cycle1 32 @0.65 `[DXBL]`, cycle2 32 @0.75 `[DXBLA]`, break 8 @0.4 `[X]`, cycle3 32 @0.85 `[DXBLA]`, end 8 @0.6 `[DX]` | S021 |
| `exp_thirteen_eight` | `thirteen_eight_form` | experimental | 13/8 | 160 | 88 | 3.58 (3-4.5) | 13/8 cycle: ABA form in 13/8 (3+3+3+2+2). Sections: intro 8 @0.5 `[DB]`, a 24 @0.65 `[DBGL]`, b 24 @0.75 `[DBGLA]`, a2 24 @0.7 `[DBGL]`, coda 8 @0.55 `[DB]` | S021 |
| `exp_seven_four` | `seven_four_form` | experimental | 7/4 | 132 | 96 | 5.09 (4-5.5) | 7/4 groove: Long-bar 7/4 groove alternating with theme sections. Sections: intro 8 @0.45 `[DB]`, groove1 24 @0.6 `[DBK]`, theme 16 @0.7 `[DBKL]`, groove2 24 @0.65 `[DBK]`, theme2 16 @0.75 `[DBKL]`, outro 8 @0.4 `[DB]` | S021 |
| `exp_process_long` | `phase_process_long` | experimental | 4/4 | 144 | 688 | 19.11 (18-20) | Gradual process: Seven long phases of an audible gradual process at constant texture. Sections: phase1 96 @0.5 `[KA]`, phase2 96 @0.5 `[KA]`, phase3 96 @0.5 `[KA]`, phase4 96 @0.5 `[KA]`, phase5 96 @0.5 `[KA]`, phase6 96 @0.5 `[KA]`, phase7 96 @0.5 `[KA]`, resolve 16 @0.3 `[K]` | S059 |
| `exp_stochastic` | `cloud_form` | experimental | 4/4 | 90 | 176 | 7.82 (7.5-9) | Stochastic sections: Contrasting densities of probabilistic events. Sections: sparse 48 @0.25 `[LX]`, dense 32 @0.85 `[LXS]`, sparse2 48 @0.3 `[LX]`, mixed 32 @0.6 `[LXS]`, silence_like 16 @0.1 `[X]` | S052 |
| `exp_serial` | `row_form` | experimental | 4/4 | 84 | 88 | 4.19 (4-5.5) | Serial form: Sections presenting the row in its four forms, then combined. Sections: prime 16 @0.5 `[LS]`, inversion 16 @0.55 `[LS]`, retrograde 16 @0.6 `[LSK]`, retrograde_inversion 16 @0.65 `[LSK]`, combination 16 @0.75 `[LSKW]`, coda 8 @0.3 `[L]` | general practice convention |
| `exp_fractal_growth` | `self_similar_form` | experimental | 4/4 | 100 | 208 | 8.32 (7-9) | Fractal growth: Section lengths double as an L-system grows, then decay. Sections: axiom 8 @0.2 `[L]`, gen1 16 @0.35 `[LA]`, gen2 32 @0.5 `[LAB]`, gen3 64 @0.75 `[LABP]`, gen4 64 @0.9 `[LABPS]`, decay 24 @0.3 `[L]` | S053 |
| `exp_arch_palindrome` | `palindrome_form` | experimental | 4/4 | 108 | 128 | 4.74 (4-5.5) | Arch form: Symmetric ABCDCBA arch with the energy peak at the centre. Sections: a 16 @0.3 `[KP]`, b 16 @0.5 `[KPL]`, c 24 @0.7 `[KPLS]`, d 16 @0.95 `[DKPLSB]`, c2 24 @0.7 `[KPLS]`, b2 16 @0.5 `[KPL]`, a2 16 @0.3 `[KP]` | general practice convention |

## Reference: Prompt aliases: which words choose a preset

`midigenesis generate --prompt TEXT`, the simple studio flow and the offline planner read the genre of a description
through one deterministic alias table (MG-634). This page is generated from the actual output of
`midigenesis aliases`; rerun it after changing presets or synonyms.

### How a prompt is read

- Case does not matter. `&` reads as `n` ("R&B" is "rnb", "drum & bass" is "drum n bass"). Every other character
  that is not a letter or digit separates words, so `lo-fi`, `Lo Fi` and `LOFI   hip-hop` read the same.
- A phrase matches whole words only: "popular", "rockets" and "trapped" do not match "pop", "rock" or "trap".
- When several phrases match, the one that starts earliest wins; at the same start the longer phrase wins
  ("progressive rock" beats "rock", "deep house" beats "house"). Every other genre that was matched is reported as
  "also matched ... (not used)".
- When nothing matches, the default preset `progressive_trance` is used and this is always announced:
  `notice: no genre word in the prompt matched a preset; using the default preset progressive_trance (see: midigenesis aliases)`.
- An explicit `--preset` (or a style chosen in the studio) always wins; the command line says so
  (`prompt preset: lofi_hiphop overridden by --preset jazz`).

Inspect a prompt without generating:

```console mg-verify host=windows,linux,macos
$ midigenesis aliases --resolve "jazz and rock fusion"
{
 "alsoMatched": [
  "rock"
 ],
 "announcement": "jazz (matched \"jazz\"); also matched: rock (not used)",
 "fallback": false,
 "matched": "jazz",
 "preset": "jazz",
 "words": "jazz and rock fusion"
}
```

### How the key is read

The same prompt compiler reads the key (MG-064, widened 2026-12-03 after research RP-164 X8):

- A key is a note letter A-G at the start of a word, an optional accidental and a mode. Accidentals: `#`, `♯`, `♭`,
  `b` ("Bb", "Eb"), and `sharp`/`flat` written joined, after a space or after a hyphen ("B-flat", "B flat",
  "F-sharp", "F sharp", "C-sharp dorian").
- A full mode word (major, minor, dorian, phrygian, lydian, mixolydian, aeolian, locrian) is read in any case and
  anywhere ("e minor", "E-Flat Minor").
- A bare tonic is a major key: "in E", "in C", "in B-flat", "key of A", "key: G". Short minor/major forms work the
  same way: "in Em", "in F#m", "in D min", "in G maj".
- Bare tonics and short forms need a capital note letter right after "in", "key" or "key of". So "in a dark mood",
  "music in c", "I am" and "in G-funk style" state no key; write "in A major" or "in A" for a key in A.
- When several keys are stated the first is used and the conflict is reported.
- `generate --prompt` always says which key it used, and stores the line as `promptKey` in a `--project` file:
  `prompt key: E minor (stated "in E minor")`; for a bare tonic the mode is not called stated (MG-3381):
  `prompt key: E major (tonic stated "in E"; mode not stated, major by default)`; or, when no key is stated,
  `notice: key not stated; using D minor (default of preset progressive_trance)`.

### How the tempo is read

The prompt compiler also reads a stated tempo (MG-064, widened 2026-12-03 after research RP-164 X8):

- A tempo is a number with a 2- or 3-digit integer part (decimals allowed) written with a unit after it: "120 bpm",
  "120BPM", "120-bpm", "~100 bpm", "92 beats per minute", "92 beats a minute"; or after a tempo word: "tempo 140",
  "tempo: 140", "a tempo of about 140", "bpm 92", "BPM: 128". Case does not matter.
- A range is read as its midpoint: "90-100 bpm", "90 to 100 BPM", "tempo 150-170" give 95 and 160 ("90-95 bpm" gives
  92.5). The lower bound must come first, be at least 20, and the upper bound at most twice the lower.
- A range in a prompt that also says "accelerando", "accel", "accelerating", "speeding up" or "speed up" (whole words)
  is an accelerando on the offline plan path: the plan starts at the lower bound and keeps the upper one as
  `tempo_end`, the song gets a tempo change at every bar rising evenly to it, and the announcement reads
  `prompt tempo: accelerando 120 to 128 BPM (stated "120 to 128 bpm")`. Other readers of the prompt keep the
  midpoint (MG-2550).
- A number without a unit or tempo word is never a tempo ("808", "1990s", "track 12", "Opus 120"), nor is a number that
  continues a longer one ("1200 bpm") or a metre after "tempo" ("tempo 12/8").
- Tempo words (MG-2603, MG-1405) are read by `generate --prompt` when no tempo is stated. A slow word (slow, slowly, laid-back,
  largo, adagio) takes the low end of the chosen preset's tempo band, but at least 60 and at most 80 BPM. A fast word (fast,
  quick, uptempo, allegro, presto) takes the high end, but at least 130 and at most 160 BPM. "Upbeat" takes the preset's
  default tempo, but at least 110 and at most 130 BPM. A moderate word (moderate, mid-tempo, moderato, andante) takes the
  default. So "slow trance" plays at 80 BPM, although the band of the preset starts at 128. A stated tempo wins and the
  unused word is announced. `generate --prompt TEXT --read-back` shows the same tempo as the song and names the range (MG-4284). The
  studio's offline plan does not read tempo words. Genre words such as
  "downtempo" choose a preset, and that preset's default tempo is announced.
- When different tempi are stated the first is used and the conflict is reported. A tempo outside 40-200 BPM is
  clamped and the line says so.
- `generate --prompt` always says which tempo it used, and stores the line as `promptTempo` in a `--project` file:
  `prompt tempo: 92 BPM (stated "92 bpm")`, `prompt tempo: 95 BPM (stated "90-100 bpm", midpoint of the range)`,
  or, when no tempo is stated, `notice: tempo not stated; using 128 BPM (default of preset progressive_trance)`.
  With `--tempo N` it prints `prompt tempo: ... overridden by --tempo N`.

### Analysis profile

`midigenesis analyze FILE` scores the composite with the project's recorded preset; every one of the 59 presets has a
weight profile (`basis` authored, derived from a related authored profile, or neutral; see
[Why these aliases and profiles](#why-these-aliases-and-profiles)). A file without a recorded preset is scored with the default profile and the
output says so in `profileNote`; an unknown `--weights` name prints `compositeError`.

### Alias table

Origin `id` and `name` come from each preset's id and display name; `synonym` entries are curated everyday words.

The block below is generated by `midigenesis aliases --page` (MG-3841); `midigenesis aliases --check-page FILE` reports
a stale line, so do not edit it by hand.

<!-- mg:aliases-page begin (generated by midigenesis aliases --page) -->

**Scope of the prompt words.** The prompt words are English genre, style and form names. They come mostly from Western popular, dance, jazz and art-music traditions, because those are the traditions the preset catalogue covers. A word from any other tradition, language or spelling selects no preset: the default preset is used and the fallback is announced. No word is translated or guessed. The table records what the catalogue covers; it is not a judgement of any music.

| Phrase | Preset | Origin |
|---|---|---|
| 12 tone | `serial_twelve_tone` | synonym |
| 2 step | `uk_two_step` | synonym |
| 8 bit | `chiptune` | synonym |
| alternative rock | `rock` | synonym |
| ambient | `ambient` | id |
| ambient piano | `ambient_piano` | id |
| avant garde | `experimental` | synonym |
| baroque | `baroque_fugue` | synonym |
| baroque fugue | `baroque_fugue` | id |
| bebop | `bebop` | id |
| bluegrass | `bluegrass_breakdown` | synonym |
| bluegrass breakdown | `bluegrass_breakdown` | id |
| blues | `jazz_blues` | synonym |
| blues rock | `rock` | synonym |
| boom bap | `boom_bap` | id |
| boombap | `boom_bap` | synonym |
| bossa | `bossa_nova` | synonym |
| bossa nova | `bossa_nova` | id |
| breakbeat | `breakbeat` | id |
| celtic | `celtic_jig` | synonym |
| celtic jig | `celtic_jig` | id |
| chill out | `downtempo` | synonym |
| chillhop | `lofi_hiphop` | synonym |
| chillout | `downtempo` | synonym |
| chip tune | `chiptune` | synonym |
| chiptune | `chiptune` | id |
| chorale | `chorale` | id |
| cinematic | `cinematic` | id |
| classical | `classical` | id |
| classical aba | `classical` | name |
| cool jazz | `cool_jazz` | id |
| country | `country_shuffle` | synonym |
| country shuffle | `country_shuffle` | id |
| dark ambient | `dark_ambient` | id |
| death metal | `metal` | synonym |
| deep house | `deep_house` | id |
| dnb | `drum_and_bass` | synonym |
| dodecaphonic | `serial_twelve_tone` | synonym |
| doom metal | `metal` | synonym |
| downtempo | `downtempo` | id |
| drone | `drone_meditation` | synonym |
| drone meditation | `drone_meditation` | id |
| drum and bass | `drum_and_bass` | id |
| drum n bass | `drum_and_bass` | synonym |
| dubstep | `halftime_bass` | synonym |
| electro | `electro` | id |
| experimental | `experimental` | id |
| film music | `cinematic` | synonym |
| film score | `cinematic` | synonym |
| folk waltz | `folk_waltz` | id |
| fractal | `fractal_lsystem` | synonym |
| fractal lsystem | `fractal_lsystem` | id |
| fugal texture | `baroque_fugue` | name |
| fugue | `baroque_fugue` | synonym |
| funk | `funk` | id |
| funky | `funk` | synonym |
| garage | `uk_two_step` | synonym |
| garage rock | `rock` | synonym |
| generative | `generative_ambient` | synonym |
| generative ambient | `generative_ambient` | id |
| half time | `halftime_bass` | synonym |
| half time bass | `halftime_bass` | name |
| halftime | `halftime_bass` | synonym |
| halftime bass | `halftime_bass` | id |
| hard rock | `rock` | synonym |
| heavy metal | `metal` | synonym |
| hip hop | `boom_bap` | synonym |
| hiphop | `boom_bap` | synonym |
| house | `house` | id |
| hymn | `chorale` | synonym |
| indie rock | `rock` | synonym |
| industrial | `industrial_metal` | synonym |
| industrial metal | `industrial_metal` | id |
| industrial rock | `industrial_metal` | synonym |
| irish | `celtic_jig` | synonym |
| jazz | `jazz` | id |
| jazz aaba | `jazz` | name |
| jazz blues | `jazz_blues` | id |
| jazz waltz | `jazz_waltz` | id |
| jig | `celtic_jig` | name |
| jungle | `drum_and_bass` | synonym |
| l system | `fractal_lsystem` | synonym |
| l system fractal | `fractal_lsystem` | name |
| latin jazz | `latin_jazz` | id |
| lo fi | `lofi_hiphop` | synonym |
| lo fi hip hop | `lofi_hiphop` | name |
| lofi | `lofi_hiphop` | synonym |
| lofi hip hop | `lofi_hiphop` | synonym |
| lofi hiphop | `lofi_hiphop` | id |
| march | `march` | id |
| meditation | `drone_meditation` | synonym |
| metal | `metal` | id |
| minimalism | `minimalist_process` | synonym |
| minimalist | `minimalist_process` | synonym |
| minimalist process | `minimalist_process` | id |
| minuet | `minuet` | id |
| minuet and trio | `minuet` | name |
| modal jazz | `modal_jazz` | id |
| modal polyphony | `renaissance_polyphony` | name |
| neo soul | `rnb` | synonym |
| nocturne | `nocturne` | id |
| nu metal | `metal` | synonym |
| orchestral | `classical` | synonym |
| outrun | `synthwave` | synonym |
| piano solo | `piano_solo` | id |
| polymetric | `polymetric_additive` | synonym |
| polymetric additive | `polymetric_additive` | id |
| pop | `pop` | id |
| prog rock | `progressive_rock` | synonym |
| progressive rock | `progressive_rock` | id |
| progressive trance | `progressive_trance` | id |
| r n b | `rnb` | synonym |
| renaissance | `renaissance_polyphony` | synonym |
| renaissance polyphony | `renaissance_polyphony` | id |
| retrowave | `synthwave` | synonym |
| rhythm and blues | `rnb` | synonym |
| rnb | `rnb` | id |
| rock | `rock` | id |
| rock and roll | `rock` | synonym |
| rock n roll | `rock` | synonym |
| serial | `serial_twelve_tone` | synonym |
| serial twelve tone | `serial_twelve_tone` | id |
| singer songwriter | `singer_songwriter` | id |
| slip jig | `slip_jig` | id |
| solo piano | `piano_solo` | synonym |
| sonata | `sonata_allegro` | synonym |
| sonata allegro | `sonata_allegro` | id |
| soul | `rnb` | synonym |
| soundtrack | `cinematic` | synonym |
| spectral | `spectral_drift` | synonym |
| spectral drift | `spectral_drift` | id |
| stochastic | `stochastic_sieve` | synonym |
| stochastic sieve | `stochastic_sieve` | id |
| synth wave | `synthwave` | synonym |
| synthwave | `synthwave` | id |
| techno | `techno` | id |
| thrash | `metal` | synonym |
| thrash metal | `metal` | synonym |
| trance | `progressive_trance` | synonym |
| trap | `trap` | id |
| trip hop | `trip_hop` | id |
| twelve tone | `serial_twelve_tone` | synonym |
| twelve tone serial | `serial_twelve_tone` | name |
| two step | `uk_two_step` | synonym |
| two step garage | `uk_two_step` | name |
| uk garage | `uk_two_step` | synonym |
| uk two step | `uk_two_step` | id |
| waltz | `folk_waltz` | synonym |

Total: 148 aliases.

| Preset | Basis |
|---|---|
| `progressive_trance` | `authored` |
| `techno` | `authored` |
| `ambient` | `authored` |
| `synthwave` | `authored` |
| `classical` | `authored` |
| `cinematic` | `authored` |
| `jazz` | `authored` |
| `progressive_rock` | `authored` |
| `piano_solo` | `authored` |
| `experimental` | `authored` |
| `house` | `derived:techno` |
| `deep_house` | `derived:techno` |
| `drum_and_bass` | `derived:techno` |
| `halftime_bass` | `derived:techno` |
| `breakbeat` | `derived:techno` |
| `uk_two_step` | `derived:techno` |
| `electro` | `derived:techno` |
| `downtempo` | `derived:techno` |
| `trip_hop` | `derived:techno` |
| `chiptune` | `derived:synthwave` |
| `folk_waltz` | `neutral` |
| `bluegrass_breakdown` | `neutral` |
| `celtic_jig` | `neutral` |
| `slip_jig` | `neutral` |
| `singer_songwriter` | `neutral` |
| `country_shuffle` | `neutral` |
| `bebop` | `derived:jazz` |
| `cool_jazz` | `derived:jazz` |
| `bossa_nova` | `derived:jazz` |
| `jazz_waltz` | `derived:jazz` |
| `jazz_blues` | `derived:jazz` |
| `modal_jazz` | `derived:jazz` |
| `latin_jazz` | `derived:jazz` |
| `chorale` | `derived:classical` |
| `baroque_fugue` | `derived:classical` |
| `minuet` | `derived:classical` |
| `nocturne` | `derived:classical` |
| `sonata_allegro` | `derived:classical` |
| `march` | `derived:classical` |
| `renaissance_polyphony` | `derived:classical` |
| `dark_ambient` | `derived:ambient` |
| `drone_meditation` | `derived:ambient` |
| `ambient_piano` | `derived:ambient` |
| `generative_ambient` | `derived:ambient` |
| `serial_twelve_tone` | `derived:experimental` |
| `minimalist_process` | `derived:experimental` |
| `stochastic_sieve` | `derived:experimental` |
| `fractal_lsystem` | `derived:experimental` |
| `polymetric_additive` | `derived:experimental` |
| `spectral_drift` | `derived:experimental` |
| `funk` | `derived:rnb` |
| `boom_bap` | `derived:lofi_hiphop` |
| `pop` | `authored` |
| `rock` | `authored` |
| `lofi_hiphop` | `authored` |
| `rnb` | `authored` |
| `trap` | `authored` |
| `industrial_metal` | `derived:rock` |
| `metal` | `derived:rock` |

Profiles: 15 authored, 38 derived, 6 neutral.

<!-- mg:aliases-page end -->

### Why these aliases and profiles

This section replaces the MG-634 research note. The feature came from the research lead's lab measurements and from
source S313 (visible system status); no new outside source was needed.

| Evidence | What it showed | Limits |
|---|---|---|
| 598407af0:docs/lab/ai-songwriting-agenda.md F1 | `generate --prompt` with "lofi hip hop", "boom bap beat" and "upbeat pop song with a catchy chorus" (seed 1) gave the same 7-track, 160-bar output; "boom bap" did not match the `boom_bap` preset; unmatched prompts fell back without saying so | single probe, seed 1 |
| 598407af0:docs/lab/ai-songwriting-agenda.md F2 | `analyze` scored every piece with the `progressive_trance` profile; `--weights downtempo` printed no composite | single probe |
| docs/lab/paper/handoff.md section 5 item 1 (branch research/paper) | 18 of 24 prose briefs naming a genre silently became progressive_trance; accept criterion: 0 silent fallbacks, the notice names the requested and the used preset | measured before MG-635 added pop, rock, lofi_hiphop, rnb and trap |
| S313 | system status should be visible to the person | general HCI heuristic, not a measurement |

Decisions:

- One table is built from every preset id and display name plus the curated synonyms. The earliest phrase wins, then the
  longer one, and every other matched genre is reported. The fallback stays `progressive_trance`, so prompts without a
  genre keep their output, and it is always announced.
- The announcement says that no genre word matched. It does not name the word the person meant, because the program cannot
  tell which unknown word was a genre ("reggaeton" and "sea" look alike to it). The research criterion asked for the
  requested preset to be named; when a genre has no preset there is nothing to name. This is a recorded deviation.
  MG-3743 narrows it: a word from the fixed list of genre words without a preset (below) is named, with suggestions;
  any other unknown word is still not named.
- Three behaviour changes were intended. "rock" selects the MG-635 `rock` preset, while "progressive rock" and "prog rock"
  still select `progressive_rock`. "waltz" selects `folk_waltz`; it used to set 3/4 on the default preset. Newly matched
  words such as "hip hop", "blues", "country" and "house" follow their preset instead of the default.

| Synonym(s) | Preset | Rationale |
|---|---|---|
| lofi, lo fi, lofi hip hop, chillhop | lofi_hiphop | F1 acceptance word; common spellings of the genre named by the preset |
| hip hop, hiphop, boombap | boom_bap | the catalogue's general hip-hop preset; "lofi hip hop" still wins for lofi (earlier start) |
| hard rock, rock n roll, rock and roll, alternative rock, indie rock, garage rock, blues rock | rock | rock sub-styles closest to the MG-635 rock preset; longer phrases keep "garage" and "blues" from selecting other presets |
| prog rock | progressive_rock | abbreviation of the preset name |
| rhythm and blues, r n b, neo soul, soul | rnb | names of the genre covered by the MG-635 R&B preset |
| trance | progressive_trance | kept from the earlier table |
| retrowave, outrun, synth wave | synthwave | kept / spelling variants |
| dnb, drum n bass, jungle | drum_and_bass | common names of the style |
| halftime, half time, dubstep | halftime_bass | the half-time bass preset is the catalogue's closest |
| two step, 2 step, uk garage, garage | uk_two_step | names of the style |
| 8 bit, chip tune | chiptune | names of the style |
| chillout, chill out | downtempo | names of the style |
| waltz | folk_waltz | the catalogue's general waltz ("jazz waltz" still selects jazz_waltz) |
| bluegrass, celtic, irish, country | bluegrass_breakdown, celtic_jig, celtic_jig, country_shuffle | the single catalogue preset for that tradition |
| bossa, blues | bossa_nova, jazz_blues | short names |
| orchestral, film score, film music, soundtrack, solo piano | classical, cinematic, cinematic, cinematic, piano_solo | kept from the earlier table / variants |
| hymn, fugue, baroque, sonata, renaissance | chorale, baroque_fugue, baroque_fugue, sonata_allegro, renaissance_polyphony | the catalogue preset for that form or period |
| drone, meditation, generative | drone_meditation, drone_meditation, generative_ambient | short names |
| twelve tone, 12 tone, serial, dodecaphonic, minimalist, minimalism, stochastic, fractal, l system, polymetric, spectral, avant garde | experimental presets | short names of the technique each experimental preset is built on |
| funky | funk | adjective form |
| industrial, industrial rock | industrial_metal | MG-3743: the catalogue's industrial preset ("industrial metal" is its name) |
| heavy metal, thrash, thrash metal, doom metal, death metal, nu metal | metal | MG-3743: metal sub-styles closest to the general metal preset ("metal" is its id) |

These words are left out because they fit several presets: "electronic", "edm", "folk", "latin", "chill", "prog" and
"rap". They use the announced fallback.

**Genre words without a preset (MG-3743).** When a prompt falls back, the first of these words it contains is named in
the notice with suggestions ("did you mean ...?"), and `adherence` lists a failed soft genre item with a reason, so the
score falls below 1.0. Prompts without any of these words are unchanged.

| Word(s) | Suggested preset(s) |
|---|---|
| punk, grunge, emo, shoegaze, ska | rock |
| hardcore, grindcore | metal |
| ebm, goth | industrial_metal |
| disco | house |
| gospel | rnb |
| afrobeat | funk |
| salsa | latin_jazz |
| reggae, dub | downtempo |
| electronic | techno, house, synthwave |
| edm | house, progressive_trance |
| folk | folk_waltz, celtic_jig, singer_songwriter |
| latin | latin_jazz, bossa_nova |
| chill | downtempo, lofi_hiphop |
| prog | progressive_rock, progressive_trance |
| rap | boom_bap, trap |

**Analysis profiles.** The 59 presets have 15 authored profiles, 38 derived and 6 neutral:

- **Authored** (the 10 historical ones and the 5 from MG-635): `progressive_trance`, `techno`, `ambient`, `synthwave`,
  `classical`, `cinematic`, `jazz`, `progressive_rock`, `piano_solo`, `experimental`, `pop`, `rock`, `lofi_hiphop`, `rnb`
  and `trap`.
- **Derived**: a preset copies the weights and point targets of a related authored profile. Five are chosen one by one:
  `chiptune` from `synthwave`, `funk` from `rnb`, `boom_bap` from `lofi_hiphop`, and `industrial_metal` and `metal` from
  `rock` (MG-3743; the analysis profile `industrial` of MG-3636 is a different, separate profile). The others follow their family:
  electronic from `techno`, ambient from `ambient`, classical from `classical`, jazz from `jazz` and experimental from
  `experimental`.
- **Neutral**: the acoustic family has no related authored profile. Its presets (`folk_waltz`, `bluegrass_breakdown`,
  `celtic_jig`, `slip_jig`, `singer_songwriter`, `country_shuffle`) use the common weights every authored profile starts from.

The authored profiles already hold a family's emphasis: groove and repetition for club music, texture for ambient, voice
leading for classical, swing and syncopation for jazz. The derived profiles therefore make no new musical claim. They
are uncalibrated guards, not quality judgements, and every `analyze` output names their basis.
`midigenesis analyze FILE --weights <preset>` prints the basis for one preset.

Limits: there is no fuzzy matching, spelling correction or language model, so misspellings and other languages use the
announced fallback. The table covers the catalogue's presets only. Derived and neutral weights are not calibrated per
preset; that is a follow-up if research measures a need. No listening or human evaluation was performed.

## Reference: Metrics

Metrics are explained estimates of measurable properties of a score: pitch and interval statistics, harmony,
voice leading, tension, rhythm, groove, texture, form, development, expression, audio preview, originality and
prompt adherence. They are not judgements of taste or quality. The registry holds <!--count:metrics-->153 metrics
(compared with the built `metric_tool` by the documentation checker); 39 of them form the frozen baseline.

| Page | Contents |
|---|---|
| [metric-catalog.md](../../tests/resources/generated/reference/metrics/metric-catalog.md) | Every registered metric: formula, units, target range, scope, confidence, when it is unknown, overlap, source (generated; `core.metric_baseline` fails when stale) |
| [metric-registry.json](../metrics/metric-registry.json), [metric-schema-v1.json](../metrics/metric-schema-v1.json) | Machine-readable registry and its schema |
| [Round-2 metric families (mg.metrics.v1)](../lab/engineering/metrics-studies/studies.md#round-2-metric-families-mgmetricsv1) | The metric families in detail, with style interpretation |
| [Metric baseline audit](../lab/engineering/metrics-studies/studies.md#metric-baseline-audit-mg-257-schema-mgmetricsv1) | Audit of the 39 baseline metrics (MG-257) |
| [Metric calibration](#metric-calibration-mg-273-mgcalibrationv1), [Multiobjective ranking](#multiobjective-ranking-mg-274-mgrankingv1) | Calibration bands and multiobjective ranking |
| [Evaluation visualization](#evaluation-visualization-mg-276-mgevaluation_viewv1) | The studio's Evaluation dock (self-similarity, tension and energy curves) |
| [Local preference modeling](#local-preference-modeling-mg-283) | Optional local preference model |
| [Metric validity study](../lab/engineering/metrics-studies/studies.md#metric-validity-study-mg-287) | Metric validity study design (no human ratings collected) |

### Analyze a file

`midigenesis analyze` reports the baseline metrics with an explanation each, a composite score against a genre
weight profile and the hard gate (structural validity). Unknown metrics are left out of the composite, never counted
as zero.

```console mg-verify host=windows,linux,macos
$ midigenesis generate --preset cool_jazz --form a1:8,a2:8 --seed 302 --title "Cool jazz sketch" --out cool_jazz_sketch.mid
wrote cool_jazz_sketch.mid ...
$ midigenesis analyze cool_jazz_sketch.mid --weights jazz
"composite": {
...
"profile": "jazz",
...
"hardGatePassed": true,
"metrics": {
...
"harmony.scale_alignment": {
```

By default `analyze` reports the 39 baseline metrics. `midigenesis analyze FILE --all` reports every metric of the
registry instead (one entry per catalogue metric, same entry shape: value, unknown, confidence, explanation; keys in
sorted order) and adds `metricCount`, the number of entries; the composite, song blocks and hard gate are the same as
without `--all`. The metrics are documented in [metric-catalog.md](../../tests/resources/generated/reference/metrics/metric-catalog.md) and
[Round-2 metric families (mg.metrics.v1)](../lab/engineering/metrics-studies/studies.md#round-2-metric-families-mgmetricsv1).

<!-- The parts below were pages of their own until 12 December 2026; their text is unchanged except for heading levels and links. -->

### Metric calibration (MG-273, `mg.calibration.v1`)

API: `include/midigenesis/analysis/calibration.h` (Qt-free). Report: `metric_tool calibrate` (JSON).
Independent oracle: `mg_oracle_stats check calibration` (`tests/oracles/stats/`, C++ since MG-863; CTest `oracle.metric_calibration`).

#### What the reference material is (and is not)

The built-in reference set (`syntheticCalibrationSet()`) is **original synthetic material** written for this
project by fixed rules in `src/analysis/calibration.cpp`: three styles (`common_practice`, `pop_rock`,
`electronic`), twelve 8-bar pieces each (variants 0..11 vary tonic, progression, melody/rhythm pattern, tempo and
arrangement entry). Every piece carries the provenance label "synthetic original fixture (MG-273); ... not a
corpus; no copied music; no human ratings".

Consequences, stated plainly:

- Bands describe these synthetic pieces, i.e. the project's own explicit stylistic assumptions made measurable.
  They are **not** statistics of real-world genres and say nothing about quality or listener preference.
- No human ratings or listening data are used. Human evidence for the evaluation protocol
  (`docs/lab/engineering/protocol/human-evidence.json`) is pending and remains pending.
- The protocol's sealed held-out prompt set (`docs/lab/engineering/protocol/prompts/holdout.json`) is never read.
- Callers can calibrate on any other labelled admissible set (`calibrateMetrics(refs)`).

#### Method

- **Split before fitting**: variant % 4 == 3 is held-out (3 pieces per style), the rest calibration (9 per style).
  Bands are fitted on calibration values only; changing a held-out piece cannot move a band (test
  `heldOutDoesNotMoveBands`).
- **Metrics**: all symbolic registered metrics (the registry minus the 7 audio preview descriptors: 103 of 110 when
  the summary below was measured; new metrics are added to them). Audio descriptors are render-level and listed as `not_calibrated`.
- **Distribution** per (style, metric) over known calibration values: counts, min, max, mean, q10, q25, q50, q75,
  q90 (Hyndman and Fan 1996 definition 7, register S110). Unknown values are excluded and counted, never zero.
- **Band** = [q10 - 0.02, q90 + 0.02] clamped to 0..1; fewer than 5 known values -> `insufficient` (no band;
  interpretation falls back to the MG-261 advisory range, which is unchanged).
- **Confidence** = (known / total) x min(1, known / 30) x mean metric confidence. With 9 calibration pieces it
  is at most 0.3: small synthetic samples cannot support confident targets.
- **Held-out coverage** = held-out known values inside the band / held-out known values, per target and pooled.
- **Calibrated fit** (`calibratedFit`) = 1 inside the band, else max(0, 1 - d / max(0.1, band width)): a two-sided
  distance to the band. There is no maximize-everything objective: the all-maximum vector fits worse than the
  median vector for every style (test `maximumVectorFitsWorse`).
- **Sensitivity sweeps** (`sensitivitySweep`): transpose +k semitones, tempo x (1 + 0.1k), velocity x (1 - 0.06k),
  thinning (drop notes with per-track index i % 8 < k; for k >= 8 every note is dropped and values become unknown).
  Each metric is classified invariant (< 1e-9 change), sensitive, or unknown.

#### Measured summary (built-in set, `metric_tool calibrate`, Debug build, 2026-11-30)

| style | targets | sufficient | band ends below 1.0 | held-out inside / known |
|---|---|---|---|---|
| common_practice | 103 | 95 | 81 | 269 / 285 |
| electronic | 103 | 95 | 78 | 271 / 283 |
| pop_rock | 103 | 94 | 82 | 267 / 280 |

Pooled held-out coverage: 0.952 (stated expectation in the test: >= 0.5). Maximum target confidence: 0.3.
Insufficient targets (25) are mostly section/arc metrics that need three or more sections or phrase rests the
8-bar references do not have (for example `longform.energy_arc_fit`, `tension.curve_correlation`,
`form.phrase_length_entropy`). Built-in calibration plus all tests run in about 2 s in Debug.

Limitation: the held-out pieces are produced by the same rules as the calibration pieces, so high coverage shows
that bands generalise across variants of the same construction, not to other music. External validity requires an
admissible external reference set and, for preference claims, real human evidence; neither exists yet.

### Evaluation visualization (MG-276, `mg.evaluation_view.v1`)

Computation: `include/midigenesis/analysis/evaluation_view.h` (Qt-free, mg_core). Presentation: studio dock
**Evaluation** (`src/gui/evaluation.h`), tabified with Quality, Variations and Jobs.

#### What is shown

| View | Definition | Notes |
|---|---|---|
| Self-similarity heatmap | MG-266 transposition-normalized bar Jaccard matrix (Foote 2000, register S028) | capped at the first 256 bars, as in MG-266 |
| Tension curve | MG-262 per-bar tonal tension proxy | unknown for bars without sounding pitched material; a proxy, not perceived tension |
| Energy curve | (onsets per quarter note) x (mean onset velocity / 127), divided by the busiest bar | 0 for bars without onsets; a proxy, not loudness or arousal |
| Per-track breakdown | default metrics `pitch.range_semitones`, `pitch.class_entropy_weighted`, `interval.mean_abs`, `rhythm.onset_entropy`, `rhythm.syncopation`, `texture.polyphony_mean`, `expressive.dynamic_range`, `harmony.dissonance_rate`, each recomputed with the unchanged registry computation on one track's notes | unknown values shown as "unknown"; audio descriptors refused (`evaluation.unsupported_family`) |
| Candidate differences | union of metric ids, B - A on the normalized scale | largest absolute difference first; rows with an unknown side last, never as 0 |

Bars run from 0 to the bar of the last note end (or the matrix size if larger). The panel recomputes only while
visible; document changes while hidden mark it stale and it recomputes when shown or on Refresh.

#### Exports (Export JSON... / Export CSV..., written atomically)

- JSON: `schema`, `note`, `bars`, `self_similarity` (matrix), `tension` and `energy` (`[{bar, value|null}]`),
  `breakdown_metrics`, `tracks` (`[{track, name, role, notes, metrics:[{id, value|null, unknown, confidence}]}]`),
  `candidates` (`{a, b, note, differences:[{metric, a, b, delta}]}`).
- CSV: header `kind,row,column,value`; rows `similarity,i,j,v`, `tension,bar,,v`, `energy,bar,,v`,
  `track_metric,<track>,<metric>,v`, `difference,<metric>,a|b|delta,v`; empty value = unknown; CSV quoting as in RFC 4180.

#### Tests

`tests/gui/test_evaluation.cpp` (offscreen): core view on an AABA-like fixture (repeated and transposed bars at
similarity 1), table models (counts, roles, headers), rendered plot pixels (heatmap cell colours equal the value
colour; tension and energy colours at computed curve points), exports (row counts per kind; unwritable path fails),
the studio dock and accessible names on every button and table.

Limitations: proxies describe measurable properties of the score, not listener experience; no audio view.

### Local preference modeling (MG-283)

Qt-free API: `include/midigenesis/analysis/preference.h` (namespace `mg::pref`). Tests:
`tests/unit/test_preference_model.cpp`. The MG-093 listening sessions and the MG-094 `PreferenceModel` are unchanged.

#### What it does

- **Local store** of pairwise comparisons: two item ids, an outcome (first preferred, tie, second preferred), an
  optional genre and a provenance: `user` (choices made on this machine, for example imported from a local blind
  A/B session with `importListeningSession`) or `synthetic` (labelled test fixtures).
- **Genre preferences**: ratings from -2 (avoid) to +2 (prefer); 0 removes a rating.
- **Regularized Bradley-Terry ranking** (`fitBradleyTerry`): P(i preferred over j) = sigma(s_i - s_j) (Bradley &
  Terry 1952, register S039). Ties count half a win each way. The log-strengths s carry an L2 penalty
  (default 0.1), so the fit is unique and finite even when one item always wins; Newton steps on the penalized
  log-likelihood; strengths are centred (mean 0). Standard errors come from the inverse penalized information
  matrix; `low`/`high` = strength -/+ 1.96 SE are approximate ranges, not guaranteed confidence intervals.
  Fits can be restricted to one genre's comparisons.
- **Candidate ranking** (`rankCandidates`): score = strength + weight x genre rating (default weight 0.25).
  Unknown candidates get strength 0. The ranking is marked provisional unless the fit is sufficient.
- **Reset and export**: `reset()` forgets everything, `resetGenre(g)` forgets one genre's comparisons and rating;
  `exportJson()` / `importJson()` (schema `midigenesis.preferences` v1) and atomic `saveLocal(path)` /
  `loadLocal(path)`.

#### Honesty and privacy

- **Sufficiency** is always reported: `none` (no comparisons), `insufficient` (fewer than 20 comparisons, a
  disconnected comparison graph, an item with fewer than 2 comparisons, or no convergence; reasons listed) or
  `sufficient`.
- **Data label**: `no data`, `local user comparisons`, `synthetic fixture only (not a human preference)` or
  `mixed user and synthetic comparisons (not a pure human preference)`. A fit without user comparisons is never
  a learned human preference.
- **No human preference data exist in this repository.** All test data are synthetic and labelled; the A/B bridge
  test records choices only to exercise the import path and nothing is persisted or reported as a result.
- **No remote upload**: the module is part of the network-free core, exports carry `"upload": "never"` and only
  the documented keys, and files are written only to the local path the caller chooses.

#### Verification fixtures

- Two items, 3 wins to 1, negligible penalty: strength difference ln 3 (closed form) within 0.001.
- 8 items with known strengths, 3 000 synthetic comparisons (seed 283): fitted order equals the true order
  (Kendall tau 1.0; the test requires >= 0.9).
- Penalty 1.0 shrinks the separation-only difference below the penalty-0.01 value; both are finite.

#### Errors

`pref.bad_options`, `pref.bad_comparison`, `pref.too_large` (more than 300 items per fit or 100 000 comparisons),
`pref.bad_genre`, `pref.bad_store`.

### Multiobjective ranking (MG-274, `mg.ranking.v1`)

API: `include/midigenesis/analysis/ranking.h` (Qt-free). Independent oracle: `mg_oracle_stats check ranking` (`tests/oracles/stats/`, C++ since MG-863)
(CTest `oracle.multiobjective_ranking`, via `metric_tool rank-synthetic`).

Ranking exposes trade-offs between chosen objectives instead of collapsing them into one number. A front is a set
of candidates none of which is beaten on every objective by another; it is not a quality verdict. The original
composite score, weight profiles and the MG-115 dashboard ranking are unchanged.

#### Objectives and the common scale

Each objective names a registered metric, a direction and a weight (default 1). From the metric's normalized value
v (0..1): `more` -> v, `less` -> 1 - v, `target` [low, high] -> 1 inside, else max(0, 1 - d / max(0.1, high - low))
(the MG-273 calibrated fit; `objectivesFromCalibration(profile, style, ids)` builds target objectives from the
sufficient calibrated bands of a style). Higher always means closer to the stated preference.

#### Dominance, unknowns and fronts

a dominates b when a >= b on every objective and a > b on at least one (Pareto dominance; Deb et al. 2002, register
S111). Unknown policy:

- `incomparable` (default): if either candidate has an unknown objective, neither dominates the other. Unknown
  values are never scored as 0; every unknown objective is listed per candidate.
- `pessimistic` (explicit): an unknown counts as -1, below every known value; two unknowns are equal.

Front 0 = candidates no one dominates; front k+1 = candidates dominated only by candidates in fronts <= k.

#### Order, preference score and archive

- Crowding distance per front and objective (Deb et al. 2002): boundary members infinite, inner members add the
  gap between their neighbours on the 0..1 scale.
- Preference score = weighted mean of the policy-resolved objective values (weights > 0): under the default policy
  the known values only; under `pessimistic` an unknown counts as -1 here too (MG-647). The known-weight share reports
  how much of the weight was actually known.
- Order (`kRankingOrder`, emitted as `"order"` in the JSON): front (ascending), preference score (descending; none
  last), crowding (descending), id. Inside a front the **weighted score decides first**; crowding distance only breaks
  exact score ties, so a high-scoring inner member ranks above a boundary member with infinite crowding (test
  `orderInsideFrontScoreFirst`). Weights never lift a candidate above one that dominates it (test
  `weightsNeverOverrideDominance`, 5 weight sets x 2 policies). This is not the NSGA (non-dominated sorting genetic algorithm) II crowded-comparison selection:
  crowding does not retain diversity in the order itself; the archive below does.
- Diversity archive (a separate output; it never reorders the ranking): in rank order, accept a candidate whose RMS distance (over objectives known for both) to
  every archived candidate is >= the minimum distance (default 0.05); size limit default 5; candidates with no
  known objective are skipped.

Errors: `ranking.no_objectives`, `ranking.unknown_metric`, `ranking.bad_options`.

#### Unknown policy, conflict diagnostic and rankers (MG-647)

**One unknown policy.** Every ranker and the diagnostic obtain the value they use for an objective through one function,
`policyValue`. Default `incomparable` follows the **exclude** rule: an unknown value is left out of its objective and
counted, never imputed as 0 (Pareto: a pair with an unknown on either side is incomparable; scalarising rankers: the
objective is dropped from that candidate's score; diagnostic: the candidate is left out of that pair). `exclude` is
accepted as an alias name. `pessimistic` (legacy, explicit only) maps an unknown to -1 in every ranker. Reports name the
policy and print the rule text.

**Conflict diagnostic** (computed before the Pareto sort, carried by `rankingJson` as `diagnostic` and by every
selection report): per objective pair (a < b) the Kendall tau-b over candidates resolved in both, with n, `conflicting`
(tau < 0) and a not-estimable reason (`too_few` for n < 2, `constant` when either side has no variation; tau is then
null, never 0); the first-front size; the pool size; per objective the known and unknown counts and the missingness
rate (unknown / pool size); the overall missingness rate (all unknowns / (pool size x objectives)). Tau near 1 means
the objectives agree and the front collapses; negative tau means they trade off and the front is large.

**Rankers** (`selectCandidates`, report `mg.selection.v1` via `selectionJson`):

| Ranker | Order |
|--------|-------|
| `pareto` (default, unchanged until E11 reports) | the order above |
| `composite` | preference score descending, none last, id |
| `chebyshev` | max over weighted objectives of w_k (1 - v_k) with weights normalised to sum 1; ascending, none last, more resolved objectives first, id |
| `sweep` | Chebyshev for every simplex-grid weight vector (multiples of 1/steps summing to 1, default 4 steps, C(steps + m - 1, m - 1) vectors, at most 10000); most wins first, then mean rank, id |

Refusals use `ranking.bad_options` (unknown ranker or policy name, all-zero Chebyshev weights, sweep steps 0 or an
oversize grid). Under the exclude rule Chebyshev scores a candidate on its resolved objectives only, which can favour
candidates with fewer known objectives; the tie-break and the per-candidate `resolved_objectives` make this visible.
Checks: `core.r6_objective_conflict`, `core.r6_chebyshev`, `core.r6_unknown_policy` (synthetic pools with known tau,
fronts and missingness). Sources: Kendall tau-b (Kendall 1945); Chebyshev scalarisation (Miettinen 1999); simplex
lattice weights (Das and Dennis 1998); own implementation.

#### Oracle fixture

`syntheticRankingCandidates()` draws 240 candidates with three objective values on a 0.1 grid (ties occur) and
about 10% unknown, from a fixed-seed integer LCG (linear congruential generator). The values are labelled with three registered metric ids only so
the objective ids validate; they are synthetic numbers, not metric computations. The oracle recomputes dominance by
brute force and fronts by definition under both policies: 0 mismatches required.

#### Scale in the product

The MCP callers rank small pools: `evolve.rank` takes the project and at most 16 candidates, and `evolve.search` caps
the population at 16, generations at 8 and evaluations at 64 (`src/mcp/tools/evolution_tools.cpp`). Fronts there hold few
members, so the in-front order is mostly the preference score; crowding rarely decides.

#### Not used

Bradley-Terry paired-comparison models (register S039) need human comparisons; human evidence is pending, so no
preference model is fitted. Hypervolume ranking and epsilon-dominance archives were rejected (cost, extra
parameters).

### Two-order pairwise judge (MG-631)

When two candidate versions of a song are close, a language-model judge can prefer whichever version it is shown
first. This position bias is documented for LLM judges in general (song-craft register sources S1117-S1119). It has
not been measured for music yet. MidiGenesis therefore never asks a judge only once:

- every pair is asked twice, once with version A first and once with version B first, each time with fresh arbitrary
  labels (two-character tags such as `Q7`, never `A`/`B`);
- if both answers pick the same version, that version wins; if both say tie, the result is a tie;
- any other combination is a **flip** and becomes a **tie** (default) or, with the escalate policy, an
  **escalation** that names who decides next (the owner by default). An escalation never sends anything by itself;
- a reply that is not the verdict object (`mg.lab.judge/1`, see the prompt kit K7 in
  `90c2e89a0:docs/lab/prompt-kit/07-pairwise-judge.md`) is counted as **invalid**, becomes a tie (or escalation) and is never
  repaired by guessing.

The judge only sees precomputed facts about each version, never the notes, and is told it has not heard them. It
does not change the song: it creates no revision, candidate or proposal.

#### Flip rate per provider

```text mg-usage
midigenesis judge flip --set SET.json (--mock KIND[,KIND...] | --verdicts FILE.jsonl)
                       [--policy tie|escalate] [--escalate-to NAME] [--threshold X] [--seed N] [--text]
```

- `--set`: a fixed evaluation set (`mg.judge.set/1`, up to 500 pairs). The repository ships the synthetic set
  `tests/fixtures/judge/fixed-set.json` (8 pairs, facts written for the tests, no real songs).
- `--mock`: deterministic test judges, `consistent`, `first_position`, `second_position`, `mixed`, `malformed` or
  `all`. They run through the same durable two-order judge as a real provider, in an in-memory workspace.
- `--verdicts`: replies recorded earlier (`mg.judge.verdicts/1`, one JSON object per line with provider, `mock`,
  pair, order, labels and the reply text). Every line must state `mock`.
- Output: one JSON report (`mg.judge.flip/1`) or, with `--text`, one line per provider. A row gives pairs, valid
  pairs, flips, ties, escalations, winners, invalid and failed requests, the **flip rate** (flips divided by the pairs
  with two valid replies; `unknown` when there are none), the **first-position rate** (how often a decisive verdict
  picked the version shown first) and **usable** (flip rate known and at most 0.3, the K7 threshold).

The command never contacts a model. Rows marked `mock=true` are test judges or synthetic recordings, not model
results. Rows from real providers are marked nondeterministic.

On the shipped set the mock judges give: `consistent` flip rate 0.000; `first_position` and `second_position` 1.000
with a tie on all 8 pairs; `mixed` 0.500; `malformed` 8 invalid and flip rate unknown.

#### Real judges (Claude, local Qwen)

A real judge is the studio's provider chain built for the `pairwise_judge` entry point. Each request goes through
validation, audit, privacy, the budget reservation and the consent gate. Each request is recorded in the song
workspace before it is sent (`judge.pair.request`, with the request's SHA-256). The decision is recorded before it
is shown (`judge.pair.result`). Raw replies are not stored: only their hash and the parsed verdict are kept. A
request whose result was never recorded (for example after a crash) is shown as uncertain. It is never resent
automatically: the pair is refused until the person abandons that attempt.

Measuring a real flip rate costs provider budget. That needs an owner-approved cap, and none is part of this
feature, so no real flip rate has been measured. To measure one later, run the fixed set with a capped
`pairwise_judge` chain (local Qwen for every pair; Claude only as a tie-break the person chooses), record the replies
as `mg.judge.verdicts/1` lines with `"mock": false`, and run `judge flip --verdicts`.

#### Related

- Research proposal EP-10: `598407af0:docs/lab/engineering-plan.md`; production strategy stage S7: `598407af0:docs/lab/production-strategy.md`.
- Specification: `specs/631-mg-631-two-order-llm-judge/`.

### Musical regression library (MG-288)

A Qt-free, network-free library of original, hand-constructed musical cases that pins engine and metric behaviour
and proves that metrics respond to the defects they document, while intentional exceptions stay accepted.

- Cases, contrasts and pinned metric list: `tests/support/regression_library.h`
- Tool: `tests/tools/regression_tool.cpp` (links `mg_core` only; built in Debug, Release and the core-only preset)
- Pins: `tests/fixtures/regression/library_vN.txt` (the highest N is checked)

Metric values describe measurable properties, not musical quality. Nothing here was listened to.

#### Cases (16 hand-built, 7 categories)

| Category | Cases | Planted property |
|---|---|---|
| good | `good.reference` | MG-257 `c_major_song` (reused fixture): scale melody, block chords, root bass |
| repetition | `repetition.one_bar_loop`, `repetition.varied_line` | one bar (E E G E) looped eight times vs a line that never repeats a bar |
| incoherence | `incoherence.off_key` | chromatic lead, off-chord piano clusters, bass a tritone from the root, against declared C major |
| empty | `empty.declared_silent_tracks`, `empty.all_silent` | two declared tracks that never play; three declared tracks and no notes at all |
| voice | `voice.smooth_chorale`, `voice.awkward_parallels` | four parts with common tones and steps vs parallel octaves/fifths, leaps and crossing |
| timing | `timing.quantized`, `timing.ragged` | kick/hat/bass on the grid vs fixed displacements of up to 41 ticks (about 43 ms at 120 BPM) |
| exception | ninths declared/undeclared, power riff, straight/swung declared/undeclared | intentional choices a metric would otherwise flag |

#### Pinned per hand-built case

`midi_sha256` (exported MIDI), `tracks`, `notes`, `empty_tracks`, `end_tick`, `roundtrip_notes` (every sounding
track's notes and channel survive export and import), `reexport_stable` (a second export/import cycle reproduces the
first re-export byte for byte) and 29 metric values (`metric:<id>`, value with 9 decimals plus the unknown flag).
The two round-trip fields must also be 1 independently of the pins. Note: the very first export and the re-export
after import are not byte-identical (import does not reconstruct every score-only field), so the library pins note
preservation and re-export stability instead.

Engine paths (pinned): MGL compile of `tests/fixtures/mgl/compile/reference.mgl` with seed 7 (hash, tracks, notes,
source-map entries); a short synthwave song (`intro:4,verse:8,chorus:8,outro:4`, seed 288); the six evolution
mutations on `good.reference` (seed 288, substream per mutation); a section crossover of the two repetition cases;
a small evolution run (population 4, 2 generations, seed 288, pitch-72 landscape).

By reference (read, never copied or re-pinned): baseline songs `progressive_trance/2026`, `ambient/7`, `jazz/99`
against `tests/regression/benchmarks/round1-baseline.json` (hash and notes per role), and five catalog strategies against
`tests/catalog/fixtures.json`. A missing file or entry fails the check.

**Tolerance:** metric values compare with absolute tolerance 1e-9; hashes, counts and flags exactly. Debug,
Release and core-only builds produce identical values.

#### Contrasts (14, not re-pinnable)

Each contrast names the metric, which case must be higher and a minimum margin on the normalized value, with the
reason taken from the construction (see the header). Margins are at most half of the effect the construction is
expected to produce. Measured margins at version 1 (from `regression_tool report`):

| Contrast | Metric | Min | Measured |
|---|---|---|---|
| repetition.block_coverage | form.repeated_block_coverage | 0.20 | 1.000 |
| repetition.novelty | development.novelty_ratio | 0.20 | 0.889 |
| repetition.pitch_repeats | pitch.repeated_ratio | 0.10 | 0.283 |
| repetition.unique_pitches | pitch.unique_count | 0.02 | 0.083 |
| incoherence.scale_fit | harmony.scale_alignment | 0.30 | 0.917 |
| incoherence.chord_fit | harmony.chord_tone_ratio | 0.30 | 0.778 |
| incoherence.dissonance | harmony.dissonance_rate | 0.05 | 0.101 |
| incoherence.chromaticism | harmony.chromaticism | 0.30 | 0.600 |
| empty.coverage | arrangement.instrumentation_coverage | 0.20 | 0.400 |
| voice.parallel_perfects | voice.parallel_perfect_rate | 0.10 | 0.267 |
| voice.crossing | voice.crossing_rate | 0.05 | 0.100 |
| voice.displacement | interval.mean_abs | 0.05 | 0.190 |
| timing.microtiming | expression.microtiming | 0.30 | 1.000 |
| timing.ensemble | groove.timing_deviation | 0.10 | 0.961 |

#### Intentional exceptions (3, not re-pinnable)

- **Declared tensions** (`analysis.tensions = 2`): piano root/third/fifth/ninth over every chord. With the
  declaration `harmony.chord_tone_duration` is exactly 1 (every note is a chord tone or the declared ninth); without
  it the value is lower (0.8 at version 1).
- **Declared style**: a power-chord riff (root + fifth moving stepwise) has `voice.parallel_perfect_rate` = 1.
  `interpretMetric` reports `above` under `common_practice` and `within` under `electronic`.
- **Declared swing** (`analysis.swing = 0.666667`): the swung line (off-beat at 320 of 480 ticks) gives exactly the
  straight line's values for the swing-aware rhythm descriptors (`rhythm.onset_entropy`, `ioi_median`,
  `lhl_syncopation`, `pattern_similarity`, `metric_accent_alignment`); undeclared, `ioi_median` and
  `metric_accent_alignment` differ.

#### Detecting behaviour change (selftest)

`regression_tool selftest <repo> <scratch>` checks that each of these is detected: a note moved one tick, a metric
pin off by 1e-6, a changed mutation seed, a dropped case, an extra unpinned case, a tampered pin file (copy in the
scratch directory), a malformed pin line, all contrasts with low and high swapped, and exceptions evaluated without
their declarations. The repository is never modified.

#### Re-pin procedure (intended behaviour change)

1. Make the change and run `regression_tool check .`. Read every `MISMATCH` line and confirm each one is intended.
2. Run `regression_tool repin . --reason "<single-line reason naming the feature and the change>"`. This writes
   `library_v(N+1).txt` with the reason and date. It never overwrites an existing version and refuses without a
   reason (exit 2), when the target exists (exit 3), or when any contrast, exception, reference or round-trip
   property fails (exit 1).
3. Commit the new file together with the change. Older versions stay in the repository unchanged as history.

Contrasts and exceptions cannot be re-pinned away. If a metric definition changes so much that a contrast no longer
holds, the contrast must be revised in code, with its reason, in a scoped and reviewed change.

#### CTest

`core.regression_library`, `core.regression_selftest`, `core.regression_repin_no_reason` (exit 2),
`core.regression_repin_empty_reason` (exit 2), `core.regression_repin_new` (writes only into the build tree),
`core.regression_repin_exists` (exit 3), `core.regression_check_missing_pins` (exit 1). Reference run: about 0.6 s
in Release and 6 s in Debug on the development machine.
