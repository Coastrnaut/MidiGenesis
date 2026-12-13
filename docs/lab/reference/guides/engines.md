# Engines guide

MidiGenesis composes with deterministic algorithmic engines that are always available offline. Optional language
models (Claude over the official API, or a local OpenAI-compatible server) can plan a piece, but the notes are always
written by these engines. Nothing on this page needs a network connection.

## Algorithmic strategies

The catalog holds <!--count:strategies-->292 strategies; each is a distinct, versioned, parameterised generator with
roles, parameter ranges, provenance and a fixture hash. `midigenesis catalog` lists them as `id`, `category`, version
and name, `midigenesis catalog ID` describes one and runs it on the catalog fixture, and `midigenesis strategies`
searches them by text, category, role and seed policy. The full table is
[docs/catalog/strategies.md](../../../../tests/resources/generated/reference/catalog/strategies.md); the [catalog overview](../README.md#strategy-catalog) has worked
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

```console mg-verify
$ midigenesis generate --preset techno --form a:8 --seed 4 --strategy lead=contour_wave --out lead.mid
wrote lead.mid bars=8 ...
...
track lead strategy=contour_wave notes=...
```

## Genre presets and profiles

`--preset` accepts <!--count:presets-->57 genre profiles: the 10 historical presets below (unchanged since the first version)
and the profiles added in MG-250 and MG-635, each with its family, metre, tempo range, form and the strategy for each role.
`midigenesis presets` lists them (id, family, metre, default tempo, name); [genre profiles](#genre-profiles-mg-250)
documents every one. Profiles describe generic stylistic conventions; none names or imitates an artist or a work.

```console mg-verify
$ midigenesis presets
progressive_trance	electronic	4/4	128	Progressive trance	historical
...
folk_waltz	acoustic	3/4	96	Folk waltz
...
57 presets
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

## Determinism, seeds and reproduction

- All randomness comes from xoshiro256** streams seeded through SplitMix64, integer arithmetic that
  gives the same stream with any compiler (`test_core_model`, cross-checked by the Python oracle
  `oracle.rng_reference`). No standard-library distributions are used. Time is measured in integer ticks.
- The same request and `--seed` produce byte-identical MIDI with the same build: the same compiler
  version, compiler flags and floating-point mode. Several generators also call floating-point library
  functions (`std::sin`, `std::exp`, `std::pow`, `std::log` and others), whose results can differ between
  compilers and runtime libraries, so MIDI from a different build is not claimed to be identical.
  Cross-compiler results are tracked by the E01 determinism census
  ([experiments](../../round6/experiments-r6.md)) and mismatch item 16
  ([paper-code mismatches](https://github.com/Coastrnaut/MidiGenesis/blob/4dfaf356b78affcf3ca07da1acbfccd75ec0a216/docs/lab/round6/paper-code-mismatches.md)). Changing only the seed gives a
  different piece in the same style.
- `generation_settings.json` stores the full request, the engine version, the catalog hash and
  `midiSha256`. `midigenesis reproduce <bundle>\generation_settings.json` composes the song again and exits
  0 with `identical: ...` only when the canonical MIDI matches (`cli.reproduce` test). Otherwise it prints
  `not reproduced: <reason>` and exits 5.
- Release builds are reproducible: two clean rebuilds gave identical `mg_core.lib` and `midigenesis.exe`
  (MG-004).

## Prompts

`generate --prompt` turns text into a request with an offline, rule-based parser. Explicit options such as
`--preset`, `--tempo` and `--key` override what the parser reads from the text. The command-line tool never contacts
a model, and its output always reports `engine=algorithmic`.

## Optional language models (off by default)

MidiGenesis uses general-purpose language models as planners for MidiGenesis' own engines; see
[API and MCP setup](../mcp/host-configuration.md#api-and-mcp-setup) and [provider operations](provider-operations.md).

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
- **MCP.** The `midigenesis_mcp` server lets an MCP host call MidiGenesis tools directly ([API and MCP setup](../mcp/host-configuration.md#api-and-mcp-setup)).
- **Specialized neural music models were removed** (MG-138). MidiGenesis does not ship, download or
  connect symbolic-music neural models and has no model tokenizer. The historical candidate list is kept in
  [docs/lab/engineering/rounds/archive/round1-neural-candidates.json](../../engineering/rounds/archive/round1-neural-candidates.json). Old requests or projects
  that name a legacy `neural:*` engine still work: routing uses the track's algorithmic fallback and records
  "legacy neural engine removed (round 2)".
- **SoundFonts / FluidSynth.** None bundled (the package ships no SoundFont and no SoundFont manifest). Audio previews use the built-in oscillator synth by default. A user-installed FluidSynth library and
  a SoundFont approved by SHA-256 can be selected in the studio's instrument preview
  ([Instrument preview and the optional FluidSynth backend](daw-compatibility.md#instrument-preview-and-the-optional-fluidsynth-backend-mg-294)); the command-line tool always uses the oscillator.

## Extension SDK

Extensions are separate executables that talk JSON lines over stdin and stdout. They are never loaded
into the MidiGenesis process.

- Manifest: `<extensions-dir>\<id>\extension.json` with `schema: "midigenesis.extension"`, `id`, `name`,
  `version`, `apiVersion` (currently `1`), `license`, `capabilities` (for example `["generator"]`) and
  `executable`. See [plugins/sample_extension/extension.json](../../../../plugins/sample_extension/extension.json).
- Protocol: the host sends `hello` and the extension answers with its capabilities and license. Then the
  host sends `generate` with `id`, `start`, `end`, `low` and `high`, and the extension returns
  `{"type":"result","id":..,"notes":[{start,duration,pitch,velocity},...]}`. Finally the host sends
  `shutdown`. See [plugins/sample_extension/sample_extension.cpp](../../../../plugins/sample_extension/sample_extension.cpp),
  a pentatonic generator.
- Host API (`include/midigenesis/qt/extensions.h`): `discoverExtensions(dir)` only reads manifests.
  `ExtensionHost::enable()` starts a process, and only after an explicit enable. It refuses invalid
  manifests and API versions that do not match. Returned notes are validated. Tested by `test_extensions`.
- The installer copies the sample to `bin\extensions\sample_extension\`. In the studio, **Tools > Extensions...**
  lists the extensions found and enables one, and **Tools > Generate into selected track (extension)** runs an
  enabled extension on the selection.
- Experimental algorithms from the discovery lab run in an AppContainer/Job Object sandbox (256 MiB, 5 s
  CPU; `test_sandbox`).

<!-- The parts below were pages of their own until 12 December 2026; their text is unchanged except for heading levels and links. -->

## Generator browser (MG-256)

Browse, search and try the strategy catalog from the studio ("Generators" dock) or the command line. Everything runs
offline; previews never change the document; applying a preview is one undoable step that honours locks.

API: `midigenesis/generators/strategy_browser.h` (Qt-free). Studio: `src/gui/generator_browser.*`.

### Finding strategies

The search box matches case-insensitively; every whitespace-separated word must occur in the strategy's id, name,
category, description or provenance. Category, role and seed-policy filters combine with the text (AND); results
are in id order. Disabled strategies are listed only with "Include disabled" and cannot be previewed.

Selecting a strategy shows its name, version, category, roles, seed policy (with the reason when the policy is
limited or independent), whether it is enabled, its description, its provenance and every parameter with range and
default.

### Preview, compare, apply, export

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

### Keyboard

| Key | Action |
|---|---|
| Ctrl+F | Focus the search box |
| Arrow keys / Home / End | Move in the strategy table |
| Enter (in the table) | Preview |
| Alt+P | Preview |
| Alt+K / Alt+B | Keep as A / B |
| Alt+A | Apply |
| Alt+E | Export MIDI |
| Alt+R | Reset parameters |
| Tab / Shift+Tab | Every control, in visual order |

Every interactive control has an accessible name; action buttons also carry their shortcut in the label and in
their accessible description.

### Command line

```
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

## Generator pipelines (MG-254)

A generator pipeline chains catalog strategies and transformations declaratively: generate a melody with one
strategy, develop it with motif transforms, let a bass follow it on chord tones, take the rhythm of a drum pattern
with the pitches of a melody, and write the results into a composition. Pipelines are data (JSON); no code is
loaded. Everything runs offline and is deterministic for a given document and seed.

API: `midigenesis/generators/pipeline.h` (Qt-free `mg_core`). CLI: `midigenesis pipeline`.

### Document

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

### Transforms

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
| expression | `articulation` | `value` normal, staccato, legato, accent, tenuto, marcato | both |
| arrangement | `double_octave` | `octaves` -3..3, not 0 | pitched |
| arrangement | `clamp_range` | `low`, `high` (high - low >= 11), octave folding | pitched |

Pitch-changing transforms never clamp silently: a pitch outside 0..127 is the error `pipeline.pitch_out_of_range`
(use `clamp_range` to fold). Exact identities hold and are tested: retrograde twice, invert twice about one axis,
transpose by +n then -n, augment(k) then diminish(k), velocity(1, 0), quantize of aligned notes, an empty transform
list. Order matters and is preserved (for example `transpose +12` then `clamp_range` differs from the reverse).

### Types, determinism and provenance

- Layers are **pitched** or **percussion** (generated for the drums or percussion role); the type is propagated and
  checked statically for every operation and output before anything runs.
- Every random draw uses a stream derived from the seed and the stage id (`pipeline:<id>`; the registry then
  substreams by strategy id), so inserting an unrelated stage never changes other layers.
- The result lists for every stage: operation, strategy id and version, resolved parameters, stream name, inputs,
  notes in/out, skipped follow onsets, a SHA-256 fingerprint of the layer and a description of the transform chain.
  The pipeline fingerprint is the SHA-256 of `"<stage>:<fingerprint>;"` concatenated in stage order. Fingerprints
  identify note data; they say nothing about musical quality.

### Writing into a composition

`applyPipeline` binds each output to a track (explicit `track` id, else the first track with the role, else a new
track) and works on a copy that is committed only when every output succeeded. Locked tracks are refused
(`pipeline.locked_track`); locked notes and every event with an onset outside the region stay byte-identical; layer
notes outside the region are dropped and durations clipped at the region end; chords, sections, tempo and other
tracks are never touched. Two outputs may not target the same track.

### Bounds and errors

At most 32 stages, 16 outputs, 64 bars (start bar 0..1023), 4096 notes per layer (checked after every operation),
8 transforms per stage, 8 merge inputs and 16 sequence repetitions. Error codes: `pipeline.bad_json`, `bad_schema`,
`bad_version`, `empty`, `too_many_stages`, `too_many_outputs`, `bad_region`, `bad_id`, `duplicate_layer`,
`unknown_layer`, `unknown_op`, `unknown_transform`, `too_many_transforms`, `bad_param`, `unknown_strategy`,
`disabled_strategy`, `role_mismatch`, `type_mismatch`, `pitch_out_of_range`, `time_out_of_range`, `too_many_notes`,
`stage_failed`, `locked_track`, `unknown_track`, `duplicate_target`. Messages name the stage.

### CLI

```
midigenesis pipeline PIPELINE.json [--seed N] [--project FILE.mgproj] [--out FILE.mid] [--json]
```

Without `--project` the catalog fixture context is used (D minor, 128 BPM, 4/4, i-VI-III-VII) and outputs become new
tracks; with `--project` outputs are applied to that project's tracks (the project file is not modified). `--out`
writes the resulting composition as MIDI; `--json` prints the provenance. Exit codes: 4 parse, 5 validation, 6
run/apply failure.

### Sources

Design lineage only (register): S044 (functional taxonomy of generation systems: melody, harmony, rhythm and
arrangement functions), S043 (survey of algorithmic composition methods, including hybrid systems). Motif transforms
are textbook technique (see MG-223). Original implementation; no copied code or music.

## Genre profiles (MG-250)

The song engine offers 57 genre profiles: the 10 historical MG-060 presets (unchanged), 42 profiles added in
MG-250 and 5 popular-song profiles added in MG-635. Each profile is selected by id (`midigenesis generate --preset <id>`, AI plans, campaigns) and composes a
complete multitrack song with existing engines only. API: `include/midigenesis/generators/genre_profiles.h`
(`genreProfiles()`, `findGenreProfile()`, `profileRequest()`, which also applies the profile's metre; the CLI
composes in 4/4: it has no metre option).

**What a profile is and is not.** Parameters are widely taught, generic stylistic conventions chosen as starting
points. They are not definitions of a genre, not modelled on any artist, composer, work or recording, and no claim
of stylistic authenticity or listening outcome is made. The "sources" column names entries of the research
register (`tools/repo_check/data/research/register/`) that inform a convention; "general practice convention" means the
parameter is unsourced common practice.

**Distinctness.** Every profile has a 12-field descriptor (family, metre, tempo band = floor(default/20),
groove@amount rounded to 0.25, grammar, key mode, bars per chord, form signature "sections x bars", role set, drum,
bass and melodic engine). Every pair involving a new profile differs in at least 4 fields (`test_genre_profiles`).
One pair of frozen historical presets, `classical` and `piano_solo`, differs in 3 fields (role set, bass and
melodic engine); historical presets are not altered, so this is a documented exception, and the other 51 profiles
are pairwise distinct under the rule.

Section energies come from the section label (e.g. `intro` 0.3, `verse` 0.5, `chorus` 0.8, `drop` 0.95, unknown
labels 0.5); a role sounds in sections whose energy reaches its threshold ("from energy").

### Historical presets (MG-060, unchanged)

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

### New profiles (MG-250)

| id | name | family | metre | tempo BPM (default) | key | form | groove and feel | harmony | roles | sources |
|---|---|---|---|---|---|---|---|---|---|---|
| `house` | House | electronic | 4/4 | 118-128 (124) | C minor | `intro:16,groove1:32,breakdown:16,groove2:32,outro:16` | swing_16th 0.25; kick on every quarter, light 16th swing, syncopated bass | pop grammar, 2 bar(s)/chord; minor pop progressions, two bars per chord | Drums: `drums_four_on_floor`; Bass: `bass_syncopated` (synth_bass) from energy 0.3; Chords: `comp_ostinato` (electric_piano) from energy 0.3; Pad: `pad_voice_led` (synth_pad) | general practice convention |
| `deep_house` | Deep house | electronic | 4/4 | 116-124 (120) | A minor | `intro:16,groove1:32,breakdown:16,groove2:32,outro:16` | laid_back 0.50; four-on-the-floor with the bass placed slightly behind the beat | jazz grammar, 4 bar(s)/chord; minor-key seventh chords from the jazz grammar, slow harmonic rhythm | Drums: `drums_four_on_floor`; Bass: `gv_laid_back_bass` (synth_bass); Piano: `comp_comping` (electric_piano) from energy 0.3; Pad: `pad_evolving_sparse` | S020 |
| `drum_and_bass` | Drum and bass | electronic | 4/4 | 160-180 (172) | E minor | `intro:16,drop1:32,breakdown:16,drop2:32,outro:16` | straight 0.00; fast syncopated breakbeat, half-speed bass motion | pop grammar, 4 bar(s)/chord; sparse minor harmony, four bars per chord | Drums: `drums_breakbeat`; Bass: `bass_pedal` (synth_bass) from energy 0.3; Pad: `ambient_texture`; Lead: `motif_fragmentation` (synth_lead) from energy 0.6 | general practice convention |
| `halftime_bass` | Half-time bass | electronic | 4/4 | 135-145 (140) | F phrygian | `intro:16,build1:8,drop1:16,breakdown:16,build2:8,drop2:16,outro:8` | straight 0.00; half-time backbeat (snare on three) at a fast tempo | modal grammar, 4 bar(s)/chord; phrygian minor colour, static four-bar chords | Drums: `drums_half_time`; Bass: `bass_syncopated` (synth_bass) from energy 0.3; Lead: `riser_build` (square_lead) from energy 0.55; Arpeggio: `arp_random` (arp_synth) from energy 0.6 | general practice convention |
| `breakbeat` | Breakbeat | electronic | 4/4 | 125-140 (132) | D dorian | `intro:8,verse1:16,chorus1:16,breakdown:8,chorus2:16,outro:8` | pushed 0.50; breakbeat variations played slightly ahead of the beat; 3+3+2 tresillo bass | modal grammar, 2 bar(s)/chord; dorian modal vamp, two bars per chord | Drums: `pc_breakbeat_variation`; Bass: `tresillo_bass` (synth_bass) from energy 0.3; Guitar: `groove_swing_riff` (clean_guitar) from energy 0.4; Pad: `pad_voice_led` (synth_pad) | S021 |
| `uk_two_step` | Two-step garage | electronic | 4/4 | 128-136 (132) | B minor | `intro:8,verse1:16,chorus1:16,verse2:16,chorus2:16,outro:8` | swing_16th 0.75; two-step kick pattern skipping beats, strong 16th swing | jazz grammar, 2 bar(s)/chord; minor seventh chords from the jazz grammar | Drums: `drums_broken_beat`; Bass: `gv_push_pull` (synth_bass) from energy 0.3; Chords: `comp_block` (electric_piano) from energy 0.3; Lead: `call_response` (synth_lead) from energy 0.5 | S020 |
| `electro` | Electro | electronic | 4/4 | 120-130 (126) | G minor | `intro:8,a1:16,b:16,a2:16,outro:8` | mpc_58 0.25; machine-quantised 16ths with a light MPC-style swing | trance grammar, 2 bar(s)/chord; minor i-VI-III-VII colour | Drums: `euclid_drum_layers`; Bass: `bass_arpeggiated` (synth_bass); Arpeggio: `arp_updown` (arp_synth) from energy 0.4; Lead: `euclidean_melody` (square_lead) from energy 0.5 | S021 |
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

### Popular-song profiles (MG-635)

Five profiles appended after the MG-250 profiles (none of the earlier 52 changed). Each convention is mapped to its
register source and locator in [docs/lab/engineering/research/studio-research-notes.md](../../engineering/research/studio-research-notes.md#mg-635-genre-presets-conventions-and-sources). Each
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

## Arrangement templates (MG-251)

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

### Historical templates (MG-060, unchanged)

`progressive_trance`, `pop`, `edm_short`, `classical_aba`, `ambient_arc`, `jazz_aaba`, `rock`, `cinematic`
(sections in `src/generators/rhythm_arrangement.cpp`; energies from section labels; all roles in every section).

### New templates (MG-251)

| id | aliases | family | metre | tempo | bars | minutes (window) | sections | sources |
|---|---|---|---|---|---|---|---|---|
| `song_radio_single` | `radio_edit_song` | song | 4/4 | 116 | 112 | 3.86 (3-4) | Radio single: Verse, pre-chorus and chorus twice, a bridge and a final lifted chorus. Sections: intro 4 @0.3 [DBKG], verse1 16 @0.5 [DBKGL], prechorus1 8 @0.65 [DBKGLP], chorus1 16 @0.8 [DBKGLPS], verse2 16 @0.5 [DBKGL], prechorus2 8 @0.65 [DBKGLP], chorus2 16 @0.85 [DBKGLPS], bridge 8 @0.55 [BKPL], chorus3 16 @0.95 [DBKGLPS], outro 4 @0.3 [KP] | S017 |
| `song_extended_single` | `album_version` | song | 4/4 | 108 | 152 | 5.63 (4.5-6) | Extended single: Album-length song with an instrumental solo and a doubled final chorus. Sections: intro 8 @0.3 [KP], verse1 16 @0.45 [DBKL], prechorus1 8 @0.6 [DBKLP], chorus1 16 @0.8 [DBKGLPS], verse2 16 @0.5 [DBKGL], prechorus2 8 @0.65 [DBKGLP], chorus2 16 @0.85 [DBKGLPS], solo 16 @0.75 [DBKGL], bridge 8 @0.5 [BKP], chorus3 16 @0.95 [DBKGLPS], chorus4 16 @0.9 [DBKGLPS], outro 8 @0.25 [KP] | general practice convention |
| `song_ballad` | `slow_ballad` | song | 4/4 | 72 | 64 | 3.56 (3.5-5) | Ballad: Slow song growing from piano alone to full strings and drums by the last chorus. Sections: intro 4 @0.2 [K], verse1 8 @0.35 [KL], verse2 8 @0.4 [BKL], chorus1 8 @0.6 [BKLS], verse3 8 @0.45 [BKLS], chorus2 8 @0.7 [DBKLS], bridge 8 @0.55 [BKS], chorus3 8 @0.85 [DBKLSP], outro 4 @0.2 [K] | general practice convention |
| `song_aaba` | `thirty_two_bar_song` | song | 4/4 | 120 | 72 | 2.40 (2-3) | AABA song: Two 32-bar AABA choruses with an intro and a tag ending. Sections: intro 4 @0.3 [BK], a1 8 @0.5 [DBKL], a2 8 @0.55 [DBKL], b 8 @0.65 [DBKLS], a3 8 @0.6 [DBKL], a4 8 @0.55 [DBKL], a5 8 @0.6 [DBKL], b2 8 @0.7 [DBKLS], a6 8 @0.65 [DBKL], tag 4 @0.4 [BKL] | S049 |
| `song_verse_chorus_short` | `short_song` | song | 4/4 | 124 | 48 | 1.55 (1.5-2.5) | Short verse-chorus: Compact verse-chorus song with eight-bar sections. Sections: intro 4 @0.3 [DBG], verse1 8 @0.5 [DBGL], chorus1 8 @0.8 [DBGLC], verse2 8 @0.55 [DBGL], chorus2 8 @0.85 [DBGLC], chorus3 8 @0.9 [DBGLC], outro 4 @0.3 [BG] | general practice convention |
| `song_jingle` | `sixty_second_spot` | song | 4/4 | 128 | 34 | 1.06 (1-1.3) | Jingle: One-minute spot: hook, short verse, hook and a two-bar button ending. Sections: hook1 8 @0.7 [DBKL], verse 16 @0.55 [DBKL], hook2 8 @0.85 [DBKLP], button 2 @0.6 [DBKL] | general practice convention |
| `song_strophic` | `aaa_song` | song | 4/4 | 96 | 88 | 3.67 (3-4.5) | Strophic song: Five strophes of the same 16-bar music framed by a short intro and outro. Sections: intro 4 @0.3 [G], strophe1 16 @0.5 [GBL], strophe2 16 @0.5 [GBL], strophe3 16 @0.5 [GBL], strophe4 16 @0.5 [GBL], strophe5 16 @0.5 [GBL], outro 4 @0.3 [G] | general practice convention |
| `song_waltz_ballad` | `three_four_ballad` | song | 3/4 | 90 | 104 | 3.47 (3-4.5) | Waltz ballad: Triple-metre song with sixteen-bar verse and chorus. Sections: intro 8 @0.3 [K], verse1 16 @0.45 [BKL], chorus1 16 @0.7 [BKLS], verse2 16 @0.5 [BKL], chorus2 16 @0.75 [BKLS], bridge 8 @0.55 [KS], chorus3 16 @0.85 [DBKLS], outro 8 @0.25 [K] | general practice convention |
| `song_six_eight_ballad` | `six_eight_ballad` | song | 6/8 | 60 | 64 | 3.20 (3-4.5) | Compound ballad: 6/8 ballad in eight-bar sections with a doubled closing chorus. Sections: intro 4 @0.25 [G], verse1 8 @0.4 [BGL], chorus1 8 @0.65 [BGLS], verse2 8 @0.45 [BGL], chorus2 8 @0.7 [DBGLS], bridge 8 @0.55 [GS], chorus3 8 @0.85 [DBGLS], chorus4 8 @0.8 [DBGLS], outro 4 @0.25 [G] | general practice convention |
| `song_rock_anthem` | `arena_rock_form` | song | 4/4 | 132 | 120 | 3.64 (3.5-4.5) | Rock anthem: Guitar-driven form with a solo, a drum breakdown and a climactic last chorus. Sections: intro 8 @0.6 [DBG], verse1 16 @0.55 [DBGL], chorus1 16 @0.85 [DBGLC], verse2 16 @0.6 [DBGL], chorus2 16 @0.9 [DBGLC], solo 16 @0.9 [DBGL], breakdown 8 @0.4 [DG], chorus3 16 @1.0 [DBGLC], outro 8 @0.7 [DBG] | general practice convention |
| `song_punk_short` | `two_minute_punk` | song | 2/4 | 180 | 100 | 1.11 (1-1.5) | Fast short song: Fast duple-metre song with full energy throughout and a short break. Sections: intro 8 @0.8 [DBG], verse1 16 @0.8 [DBGL], chorus1 16 @0.95 [DBGL], verse2 16 @0.8 [DBGL], chorus2 16 @0.95 [DBGL], break 8 @0.6 [DG], chorus3 16 @1.0 [DBGL], end 4 @0.9 [DBG] | general practice convention |
| `song_key_lift` | `power_ballad` | song | 4/4 | 76 | 96 | 5.05 (4.5-6) | Ballad with final lift: Slow build to a lifted final chorus (a key change is a performance choice, not encoded). Sections: intro 8 @0.2 [K], verse1 16 @0.35 [KL], chorus1 8 @0.6 [BKLS], verse2 16 @0.45 [BKLS], chorus2 8 @0.7 [DBKLS], bridge 8 @0.6 [DBKS], solo 8 @0.75 [DBKGL], lift 8 @0.9 [DBKGLS], chorus3 8 @1.0 [DBKGLS], outro 8 @0.3 [KS] | general practice convention |
| `song_blues_twelve` | `blues_song` | song | 4/4 | 100 | 92 | 3.68 (3-4.5) | Twelve-bar blues song: Twelve-bar choruses with two instrumental choruses before the last sung one. Sections: intro 4 @0.4 [DBG], chorus1 12 @0.6 [DBGKL], chorus2 12 @0.6 [DBGKL], chorus3 12 @0.6 [DBGKL], chorus4 12 @0.6 [DBGKL], solo1 12 @0.8 [DBGK], solo2 12 @0.85 [DBGK], chorus5 12 @0.7 [DBGKL], outro 4 @0.4 [DBG] | general practice convention |
| `song_gospel_call` | `shout_song` | song | 12/8 | 72 | 52 | 4.33 (3-4.5) | Call-and-response shout: 12/8 call-and-response sections building to a vamp and shout chorus. Sections: intro 2 @0.4 [KB], call1 8 @0.55 [DBKL], response1 8 @0.65 [DBKLW], call2 8 @0.6 [DBKL], response2 8 @0.7 [DBKLW], vamp 8 @0.85 [DBKLW], shout 8 @1.0 [DBKLWR], outro 2 @0.4 [KB] | general practice convention |
| `song_acoustic_session` | `unplugged_form` | song | 4/4 | 88 | 72 | 3.27 (3-4) | Acoustic session song: Guitar song with a short instrumental break and hand percussion in later choruses. Sections: intro 4 @0.25 [G], verse1 16 @0.4 [GL], chorus1 8 @0.6 [GLB], verse2 16 @0.45 [GLB], chorus2 8 @0.65 [GLBX], instrumental 8 @0.55 [GBW], chorus3 8 @0.7 [GLBX], outro 4 @0.25 [G] | general practice convention |
| `song_double_chorus` | `post_chorus_form` | song | 4/4 | 120 | 88 | 2.93 (2.5-3.5) | Double-chorus pop: Chorus followed by a wordless post-chorus hook each time. Sections: intro 4 @0.4 [DBA], verse1 8 @0.5 [DBAL], prechorus1 4 @0.65 [DBALP], chorus1 8 @0.85 [DBALPC], postchorus1 8 @0.9 [DBAC], verse2 8 @0.55 [DBAL], prechorus2 4 @0.7 [DBALP], chorus2 8 @0.9 [DBALPC], postchorus2 8 @0.95 [DBAC], bridge 8 @0.5 [BAP], chorus3 8 @1.0 [DBALPC], postchorus3 8 @0.9 [DBAC], outro 4 @0.3 [AP] | general practice convention |
| `dance_club_extended` | `extended_mix` | dance | 4/4 | 124 | 176 | 5.68 (5.5-7) | Club extended mix: DJ-friendly long intro and outro around two drops. Sections: intro 32 @0.4 [DB], build1 16 @0.6 [DBA], drop1 32 @0.9 [DBACL], breakdown 16 @0.35 [PA], build2 16 @0.65 [DBAP], drop2 32 @0.95 [DBACLP], outro 32 @0.4 [DB] | S020 |
| `dance_radio_edit` | `dance_short_edit` | dance | 4/4 | 126 | 104 | 3.30 (3-4) | Dance radio edit: Shortened club structure for broadcast length. Sections: intro 8 @0.4 [DB], build1 8 @0.6 [DBA], drop1 16 @0.9 [DBACL], breakdown 16 @0.35 [PL], build2 8 @0.7 [DBAP], drop2 32 @0.95 [DBACLP], outro 16 @0.4 [DB] | S020 |
| `dance_dj_tool` | `mix_tool` | dance | 4/4 | 126 | 256 | 8.13 (7-9) | DJ tool: Percussive mix tool with very long rhythm-only intro and outro for beat matching. Sections: intro 64 @0.4 [D], groove1 64 @0.6 [DB], peak 32 @0.8 [DBA], groove2 64 @0.6 [DB], outro 32 @0.4 [D] | general practice convention |
| `dance_trance_epic` | `trance_long` | dance | 4/4 | 138 | 240 | 6.96 (6.5-8) | Epic trance: Long-form trance with an extended melodic breakdown and a 64-bar climax. Sections: intro 32 @0.4 [DB], build1 32 @0.6 [DBA], theme 32 @0.8 [DBALP], breakdown 32 @0.3 [PSL], build2 16 @0.7 [DBAP], climax 64 @1.0 [DBALPS], outro 32 @0.35 [DB] | general practice convention |
| `dance_progressive_journey` | `progressive_long` | dance | 4/4 | 122 | 320 | 10.49 (10-12) | Progressive journey: Slow layering in 32-bar steps with two peaks and a quiet valley. Sections: intro 32 @0.3 [D], layer1 32 @0.45 [DB], layer2 32 @0.55 [DBA], peak1 32 @0.75 [DBAP], valley 32 @0.35 [PA], layer3 32 @0.6 [DBAP], peak2 64 @0.9 [DBAPL], release 32 @0.5 [DBP], outro 32 @0.3 [D] | general practice convention |
| `dance_dnb` | `dnb_form` | dance | 4/4 | 174 | 240 | 5.52 (4.5-6) | Drum and bass form: Long intro for mixing, two 64-bar drops around a breakdown. Sections: intro 32 @0.4 [DP], drop1 64 @0.95 [DBPL], breakdown 32 @0.3 [PL], build 16 @0.7 [DBP], drop2 64 @1.0 [DBPL], outro 32 @0.4 [DP] | general practice convention |
| `dance_halftime` | `halftime_form` | dance | 4/4 | 140 | 128 | 3.66 (3.5-4.5) | Half-time bass form: Build-drop pairs at a fast tempo felt in half time. Sections: intro 16 @0.4 [DP], build1 8 @0.65 [DBA], drop1 32 @0.95 [DBAL], breakdown 16 @0.35 [PL], build2 8 @0.7 [DBA], drop2 32 @1.0 [DBAL], outro 16 @0.4 [DP] | general practice convention |
| `dance_two_step` | `garage_form` | dance | 4/4 | 132 | 128 | 3.88 (3.5-4.5) | Two-step garage form: Song-structured club form with an instrumental dub section. Sections: intro 16 @0.4 [DB], verse1 16 @0.55 [DBCL], chorus1 16 @0.8 [DBCLP], verse2 16 @0.55 [DBCL], chorus2 16 @0.85 [DBCLP], dub 16 @0.6 [DB], chorus3 16 @0.85 [DBCLP], outro 16 @0.4 [DB] | S020 |
| `dance_techno_hypnotic` | `techno_long` | dance | 4/4 | 130 | 256 | 7.88 (7-9) | Hypnotic techno: Repetitive form evolving by layering over long 32- and 64-bar blocks. Sections: intro 32 @0.4 [D], groove1 64 @0.6 [DB], tension 32 @0.75 [DBA], peak 64 @0.85 [DBAX], release 32 @0.5 [DB], outro 32 @0.35 [D] | general practice convention |
| `dance_minimal_long` | `minimal_extended` | dance | 4/4 | 124 | 480 | 15.48 (14-16) | Minimal long-form: Very long minimal piece changing one layer at a time over 96-bar phases. Sections: intro 64 @0.35 [D], phase1 96 @0.55 [DBX], phase2 96 @0.55 [DBX], phase3 96 @0.55 [DBX], peak 64 @0.7 [DBXA], outro 64 @0.35 [D] | S059 |
| `dance_house` | `house_form` | dance | 4/4 | 124 | 208 | 6.71 (5.5-7) | House form: Groove-based house arrangement with hook sections and a breakdown. Sections: intro 32 @0.4 [DB], groove1 32 @0.6 [DBC], vocal_hook 32 @0.8 [DBCLP], breakdown 16 @0.35 [PC], groove2 32 @0.75 [DBCL], hook2 32 @0.85 [DBCLP], outro 32 @0.4 [DB] | S020 |
| `dance_breakbeat` | `breaks_form` | dance | 4/4 | 132 | 176 | 5.33 (4.5-6) | Breakbeat form: Breakbeat arrangement with 32-bar sections. Sections: intro 16 @0.4 [DG], verse1 32 @0.6 [DBGL], peak1 32 @0.85 [DBGLP], breakdown 16 @0.35 [PL], verse2 32 @0.65 [DBGL], peak2 32 @0.9 [DBGLP], outro 16 @0.4 [DG] | S021 |
| `dance_electro` | `electro_form` | dance | 4/4 | 126 | 176 | 5.59 (5-6) | Electro form: Riff-based electro with alternating A and B sections. Sections: intro 16 @0.45 [DA], a1 32 @0.65 [DBAL], b1 16 @0.8 [DBALP], a2 32 @0.7 [DBAL], b2 16 @0.85 [DBALP], break 16 @0.4 [A], a3 32 @0.75 [DBAL], outro 16 @0.4 [DA] | general practice convention |
| `dance_chiptune_loop` | `game_loop_8bit` | dance | 4/4 | 150 | 72 | 1.92 (1.5-2.5) | Chiptune loop: Looping AB AB form typical of game music, with a short ending. Sections: intro 4 @0.5 [DA], a1 16 @0.7 [DBAL], b1 16 @0.75 [DBAL], a2 16 @0.8 [DBAL], b2 16 @0.85 [DBAL], ending 4 @0.6 [DAL] | general practice convention |
| `dance_synthwave` | `retro_synth_form` | dance | 4/4 | 100 | 152 | 6.08 (5.5-6.5) | Synthwave form: Synth-pop form with a long intro, an instrumental interlude and solo, and a doubled final chorus. Sections: intro 16 @0.4 [DAP], verse1 16 @0.55 [DBAPL], chorus1 16 @0.8 [DBAPLC], interlude 8 @0.5 [AP], verse2 16 @0.6 [DBAPL], chorus2 16 @0.85 [DBAPLC], solo 16 @0.8 [DBAPL], chorus3 16 @0.9 [DBAPLC], chorus4 16 @0.85 [DBAPLC], outro 16 @0.3 [AP] | general practice convention |
| `dance_downtempo` | `chill_form` | dance | 4/4 | 92 | 104 | 4.52 (4.5-6) | Downtempo form: Relaxed groove and theme pairs with a short interlude. Sections: intro 16 @0.3 [PK], groove1 16 @0.45 [DBPK], theme1 16 @0.6 [DBPKL], interlude 8 @0.35 [PK], groove2 16 @0.5 [DBPK], theme2 16 @0.65 [DBPKL], outro 16 @0.3 [PK] | general practice convention |
| `dance_trip_hop` | `trip_hop_form` | dance | 4/4 | 80 | 112 | 5.60 (5-6) | Trip-hop form: Slow song-form with short hooks, an interlude and an instrumental section; strings from the intro. Sections: intro 16 @0.3 [DS], verse1 16 @0.5 [DBSL], hook1 8 @0.7 [DBSLP], interlude1 8 @0.35 [SP], verse2 16 @0.55 [DBSL], hook2 8 @0.75 [DBSLP], instrumental 16 @0.6 [DBSP], hook3 8 @0.8 [DBSLP], outro 16 @0.25 [S] | general practice convention |
| `dance_ambient_techno` | `ambient_techno_form` | dance | 4/4 | 118 | 320 | 10.85 (9-11) | Ambient techno: Beatless intro and outro around long pulsing sections. Sections: intro 32 @0.3 [P], pulse1 64 @0.5 [DP], theme 64 @0.65 [DBPL], drift 64 @0.4 [PA], pulse2 64 @0.6 [DBPA], outro 32 @0.3 [P] | general practice convention |
| `jazz_aaba_choruses` | `standard_aaba_blowing` | jazz | 4/4 | 160 | 176 | 4.40 (3.5-5) | AABA with solos: Head, three 32-bar solo choruses, head and tag. Sections: intro 8 @0.4 [BK], head1 32 @0.55 [DBKL], solo1 32 @0.7 [DBKL], solo2 32 @0.75 [DBKL], solo3 32 @0.7 [DBK], head2 32 @0.6 [DBKL], tag 8 @0.45 [DBKL] | S049 |
| `jazz_blues_choruses` | `jazz_blues_blowing` | jazz | 4/4 | 140 | 128 | 3.66 (3-4.5) | Blues choruses: Twelve-bar head twice, six solo choruses and the head twice. Sections: intro 4 @0.4 [BK], head1 12 @0.55 [DBKL], head2 12 @0.55 [DBKL], solo1 12 @0.75 [DBKL], solo2 12 @0.75 [DBKL], solo3 12 @0.75 [DBKL], solo4 12 @0.75 [DBKL], solo5 12 @0.75 [DBKL], solo6 12 @0.75 [DBKL], head3 12 @0.6 [DBKL], head4 12 @0.6 [DBKL], ending 4 @0.4 [DBK] | S049 |
| `jazz_rhythm_changes` | `aaba_fast_blowing` | jazz | 4/4 | 200 | 160 | 3.20 (2.5-3.5) | Rhythm-changes form: Fast 32-bar AABA choruses including a chorus of traded fours. Sections: head1 32 @0.6 [DBKL], solo1 32 @0.75 [DBKL], solo2 32 @0.8 [DBKL], trades 32 @0.85 [DBKL], head2 32 @0.65 [DBKL] | S049 |
| `jazz_modal_vamp` | `modal_blowing` | jazz | 4/4 | 132 | 208 | 6.30 (5-6.5) | Modal vamp: Long modal solos over vamps framed by the head. Sections: intro 16 @0.4 [BK], head1 32 @0.55 [DBKL], solo1 64 @0.75 [DBKL], solo2 32 @0.8 [DBK], vamp 16 @0.6 [DBK], head2 32 @0.6 [DBKL], outro 16 @0.35 [BK] | S049 |
| `jazz_waltz_form` | `three_four_jazz` | jazz | 3/4 | 160 | 144 | 2.70 (2.5-3.5) | Jazz waltz form: 32-bar choruses in 3/4. Sections: intro 8 @0.4 [BK], head1 32 @0.55 [DBKL], solo1 32 @0.7 [DBKL], solo2 32 @0.75 [DBKL], head2 32 @0.6 [DBKL], coda 8 @0.4 [BKL] | S049 |
| `jazz_bossa` | `bossa_form` | jazz | 4/4 | 130 | 128 | 3.94 (3-4) | Bossa form: Gentle AB form with an instrumental chorus. Sections: intro 8 @0.35 [GB], a1 16 @0.5 [DBGL], b1 16 @0.6 [DBGL], a2 16 @0.55 [DBGL], solo 32 @0.65 [DBGW], a3 16 @0.55 [DBGL], b2 16 @0.6 [DBGL], outro 8 @0.3 [GB] | S021 |
| `jazz_big_band_shout` | `shout_chorus_chart` | jazz | 4/4 | 168 | 208 | 4.95 (4.5-6) | Big-band chart: Head, solos with horn backgrounds, a full-ensemble shout chorus and the head out. Sections: intro 8 @0.5 [DBKR], head1 32 @0.6 [DBKRW], solo1 32 @0.7 [DBKL], solo2 32 @0.75 [DBKL], backgrounds 32 @0.8 [DBKLRW], shout 32 @1.0 [DBKRW], head2 32 @0.7 [DBKRW], coda 8 @0.85 [DBKRW] | S049 |
| `jazz_ballad_form` | `rubato_ballad_form` | jazz | 4/4 | 66 | 72 | 4.36 (4-5.5) | Jazz ballad: Slow 32-bar ballad with a half-chorus solo and a short coda. Sections: intro 4 @0.2 [K], head1 32 @0.4 [BKL], solo 16 @0.5 [BKL], head2 16 @0.45 [BKL], coda 4 @0.25 [KL] | S049 |
| `jazz_latin_montuno` | `montuno_form` | jazz | 4/4 | 184 | 216 | 4.70 (4.5-6) | Latin montuno form: Head, montuno vamps around solos, head out; clave-driven percussion throughout. Sections: intro 16 @0.5 [XBK], head1 32 @0.65 [XDBKL], montuno1 32 @0.8 [XDBK], solo1 32 @0.8 [XDBKL], solo2 32 @0.85 [XDBKL], montuno2 32 @0.9 [XDBKR], head2 32 @0.7 [XDBKL], coda 8 @0.6 [XDBK] | S021 |
| `jazz_five_four` | `five_four_jazz` | jazz | 5/4 | 168 | 136 | 4.05 (3.5-5) | Quintuple-metre jazz: Head and vamps in 5/4 (3+2 grouping). Sections: intro 8 @0.45 [DBK], head1 16 @0.6 [DBKL], vamp1 16 @0.65 [DBK], solo1 32 @0.75 [DBKL], solo2 32 @0.8 [DBKL], head2 16 @0.6 [DBKL], vamp2 16 @0.5 [DBK] | S021 |
| `jazz_minor_blues_waltz` | `minor_blues_three_four` | jazz | 3/4 | 168 | 132 | 2.36 (2-3) | Minor blues waltz: Minor twelve-bar choruses in 3/4 after a vamp intro, six solo choruses and a quieter bass solo chorus. Sections: vamp_intro 8 @0.35 [BK], head1 12 @0.5 [DBKL], head2 12 @0.5 [DBKL], solo1 12 @0.75 [DBKL], solo2 12 @0.75 [DBKL], solo3 12 @0.75 [DBKL], solo4 12 @0.75 [DBKL], solo5 12 @0.75 [DBKL], solo6 12 @0.75 [DBKL], bass_solo 12 @0.4 [DBK], head3 12 @0.6 [DBKL], ending 4 @0.45 [DBK] | S049 |
| `jazz_suite` | `extended_jazz_suite` | jazz | 4/4 | 144 | 432 | 12.00 (12-14.5) | Jazz suite: Multi-movement extended work with interludes and a full-ensemble finale. Sections: overture 32 @0.5 [DBKLR], movement1 64 @0.6 [DBKL], interlude1 32 @0.35 [BK], movement2 96 @0.75 [DBKLW], interlude2 32 @0.4 [BKW], movement3 96 @0.85 [DBKLRW], finale 64 @1.0 [DBKLRW], coda 16 @0.5 [DBKR] | S049 |
| `classical_sonata_allegro` | `sonata_form` | classical | 4/4 | 132 | 288 | 8.73 (7-9) | Sonata-allegro form: Exposition (with repeat), development, recapitulation and coda. Sections: introduction 8 @0.35 [SW], theme1 24 @0.6 [SWB], transition 16 @0.7 [SWBR], theme2 24 @0.55 [SWB], closing 16 @0.65 [SWB], exposition_repeat 80 @0.6 [SWB], development 48 @0.85 [SWBR], retransition 8 @0.7 [SWB], recap_theme1 24 @0.65 [SWB], recap_theme2 24 @0.6 [SWB], coda 16 @0.8 [SWBR] | S017 |
| `classical_rondo` | `abaca_rondo` | classical | 2/4 | 120 | 136 | 2.27 (2-3) | Rondo: Refrain alternating with contrasting episodes (ABACABA). Sections: a1 16 @0.6 [SWB], b 16 @0.5 [SWB], a2 16 @0.6 [SWB], c 32 @0.7 [SWBR], a3 16 @0.65 [SWB], b2 16 @0.55 [SWB], a4 16 @0.7 [SWB], coda 8 @0.75 [SWBR] | S017 |
| `classical_minuet_trio` | `minuet_form` | classical | 3/4 | 120 | 120 | 3.00 (3-4.5) | Minuet and trio form: Rounded binary minuet with repeats, a lighter trio and the minuet da capo. Sections: minuet_a 8 @0.55 [SKB], minuet_a_rep 8 @0.55 [SKB], minuet_b 16 @0.6 [SKB], minuet_b_rep 16 @0.6 [SKB], trio_a 8 @0.45 [SW], trio_a_rep 8 @0.45 [SW], trio_b 16 @0.5 [SWB], trio_b_rep 16 @0.5 [SWB], minuet_da_capo_a 8 @0.55 [SKB], minuet_da_capo_b 16 @0.6 [SKB] | S017 |
| `classical_theme_variations` | `variation_set` | classical | 4/4 | 96 | 176 | 7.33 (7-8.5) | Theme and variations: A sixteen-bar theme followed by eight variations of contrasting texture and a finale. Sections: theme 16 @0.45 [KS], variation1 16 @0.55 [KSB], variation2 16 @0.55 [KSB], variation3 16 @0.55 [KSB], variation4 16 @0.55 [KSB], variation5 16 @0.35 [K], variation6 16 @0.7 [KSBW], variation7 16 @0.8 [KSBWR], variation8 16 @0.6 [KS], finale 32 @0.9 [KSBWR] | S017 |
| `classical_binary_dance` | `binary_form` | classical | 3/4 | 108 | 80 | 2.22 (1.5-2.5) | Binary dance: Two repeated halves; the second modulates back to the tonic. Sections: a 16 @0.55 [KSB], a_repeat 16 @0.55 [KSB], b 24 @0.65 [KSB], b_repeat 24 @0.65 [KSB] | S017 |
| `classical_ternary_song` | `aba_song_form` | classical | 4/4 | 84 | 52 | 2.48 (2-3) | Ternary song form: Lyric ABA with a short coda. Sections: a1 16 @0.45 [KSL], b 16 @0.6 [KSLW], a2 16 @0.5 [KSL], coda 4 @0.3 [KS] | S017 |
| `classical_march_trio` | `march_form` | classical | 2/4 | 116 | 140 | 2.41 (2-3) | March with trio: Two repeated strains, a lyrical trio, a percussive break and a full final trio. Sections: intro 4 @0.7 [DRB], strain1 16 @0.75 [DRBW], strain1_rep 16 @0.75 [DRBW], strain2 16 @0.8 [DRBW], strain2_rep 16 @0.8 [DRBW], trio 32 @0.55 [DRBW], break 8 @0.9 [DR], trio_final 32 @0.95 [DRBWL] | general practice convention |
| `classical_nocturne` | `night_piece_form` | classical | 12/8 | 58 | 40 | 4.14 (4-5.5) | Nocturne form: Slow compound-metre ternary piece for melody and broken-chord accompaniment. Sections: a1 8 @0.35 [KL], a2 8 @0.4 [KL], b 12 @0.6 [KL], a3 8 @0.45 [KL], coda 4 @0.25 [K] | S017 |
| `classical_prelude` | `prelude_form` | classical | 4/4 | 88 | 24 | 1.09 (1-1.8) | Short prelude: Single-texture keyboard piece moving from opening through sequence to cadence. Sections: opening 8 @0.45 [K], sequence 8 @0.6 [K], climax 4 @0.75 [K], cadence 4 @0.35 [K] | S017 |
| `classical_fugue` | `fugue_form` | classical | 4/4 | 80 | 80 | 4.00 (3-4.5) | Fugue: Exposition, episodes and middle entries, stretto and a closing pedal point. Sections: exposition 16 @0.5 [KS], episode1 8 @0.55 [KS], middle_entry1 12 @0.65 [KSB], episode2 8 @0.6 [KS], middle_entry2 12 @0.7 [KSB], stretto 12 @0.85 [KSB], pedal 8 @0.9 [KSB], final_cadence 4 @0.6 [KSB] | S001 |
| `classical_chorale` | `hymn_form` | classical | 4/4 | 72 | 32 | 1.78 (1-2) | Chorale: Eight four-bar phrases each ending in a cadence. Sections: phrase1 4 @0.5 [SB], phrase2 4 @0.5 [SB], phrase3 4 @0.5 [SB], phrase4 4 @0.5 [SB], phrase5 4 @0.5 [SB], phrase6 4 @0.5 [SB], phrase7 4 @0.5 [SB], phrase8 4 @0.5 [SB] | S048 |
| `classical_passacaglia` | `ground_bass_form` | classical | 3/4 | 72 | 136 | 5.67 (5-6.5) | Passacaglia: Repeated eight-bar ground in the bass under accumulating variations. Sections: statement1 8 @0.5 [BS], statement2 8 @0.5 [BS], statement3 8 @0.5 [BS], statement4 8 @0.5 [BS], variation1 8 @0.65 [BSW], variation2 8 @0.65 [BSW], variation3 8 @0.65 [BSW], variation4 8 @0.65 [BSW], variation5 8 @0.65 [BSW], variation6 8 @0.65 [BSW], variation7 8 @0.65 [BSW], variation8 8 @0.65 [BSW], intensification1 8 @0.85 [BSWR], intensification2 8 @0.85 [BSWR], intensification3 8 @0.85 [BSWR], intensification4 8 @0.85 [BSWR], close 8 @0.6 [BS] | general practice convention |
| `classical_concerto_allegro` | `concerto_form` | classical | 4/4 | 120 | 272 | 9.07 (8.5-10) | Concerto first movement: Orchestral and solo expositions, ritornelli, development, recapitulation, solo cadenza and final tutti. Sections: tutti_exposition 32 @0.75 [SWRB], solo_exposition 48 @0.6 [KSB], tutti_ritornello1 16 @0.8 [SWRB], development 64 @0.75 [KSWB], tutti_ritornello2 16 @0.8 [SWRB], recapitulation 48 @0.65 [KSWB], cadenza 24 @0.5 [K], final_tutti 24 @0.95 [KSWRB] | S017 |
| `classical_symphonic_poem` | `tone_poem` | classical | 4/4 | 92 | 432 | 18.78 (17-19.5) | Symphonic poem: Single-movement programmatic arc: dawn, journey, storm, calm, struggle, apotheosis, dusk. Sections: dawn 32 @0.2 [SW], theme_a 48 @0.5 [SWB], journey 64 @0.65 [SWBR], storm 48 @0.95 [DSWBR], calm 48 @0.3 [SW], theme_b 48 @0.55 [SWBL], struggle 64 @0.85 [DSWBR], apotheosis 48 @1.0 [DSWBRL], dusk 32 @0.2 [SW] | S062 |
| `classical_scherzo` | `scherzo_form` | classical | 3/4 | 176 | 224 | 3.82 (3.5-4.5) | Scherzo and trio: Fast one-to-a-bar triple metre with a calmer trio and da capo. Sections: scherzo_a 32 @0.75 [SWB], scherzo_b 48 @0.8 [SWBR], scherzo_a2 32 @0.75 [SWB], trio 64 @0.45 [SW], scherzo_da_capo 32 @0.8 [SWB], coda 16 @0.9 [SWBR] | S017 |
| `classical_gigue` | `jig_dance_suite` | classical | 12/8 | 120 | 56 | 2.80 (2-3) | Gigue: Compound-metre binary dance movement with both halves repeated. Sections: a 12 @0.6 [KS], a_repeat 12 @0.6 [KS], b 16 @0.7 [KS], b_repeat 16 @0.7 [KS] | S017 |
| `score_trailer_build` | `trailer_form` | score | 4/4 | 120 | 80 | 2.67 (2-3) | Trailer build: Three-stage escalation to a climax, a hit button and a quiet tag. Sections: logo 4 @0.2 [P], setup 16 @0.35 [PS], rise1 16 @0.55 [DPSR], rise2 16 @0.75 [DPSRB], climax 16 @1.0 [DPSRBL], button 4 @0.5 [DR], tag 8 @0.3 [PS] | S062 |
| `score_underscore_cue` | `dialogue_cue` | score | 4/4 | 70 | 48 | 2.74 (2-3) | Underscore cue: Low-energy bed music with one dramatic shift, entering and leaving softly. Sections: enter 8 @0.2 [P], bed 16 @0.3 [PS], shift 8 @0.4 [PSL], bed2 8 @0.3 [PS], exit 8 @0.15 [P] | S062 |
| `score_action_cue` | `chase_cue` | score | 7/8 | 150 | 96 | 2.24 (2-3) | Action cue: Driving 7/8 ostinati and chase sections punctuated by hits and stingers. Sections: hit 4 @0.9 [DRS], ostinato1 16 @0.75 [DSB], chase1 24 @0.9 [DSBR], stinger 4 @1.0 [DRS], ostinato2 16 @0.8 [DSB], chase2 24 @0.95 [DSBRL], resolution 8 @0.5 [SB] | S062 |
| `score_title_theme` | `main_title` | score | 4/4 | 104 | 80 | 3.08 (2.5-3.5) | Title theme: Fanfare, two theme statements, development and a full-orchestra return. Sections: fanfare 8 @0.7 [RDS], theme_a 16 @0.6 [SRBL], theme_b 16 @0.7 [SRBLW], development 16 @0.8 [DSRBL], theme_a_full 16 @0.95 [DSRBLW], ending 8 @0.8 [DSRB] | S062 |
| `score_suspense` | `tension_cue` | score | 5/4 | 80 | 64 | 4.00 (3-4) | Suspense cue: Rising tension over an irregular 5/4 pulse, peak and sudden release. Sections: drone 12 @0.2 [P], pulse 12 @0.35 [PX], creep 12 @0.5 [PXS], swell 12 @0.7 [PXSB], peak 8 @0.9 [PXSBR], release 8 @0.25 [P] | S062 |
| `score_epic_finale` | `finale_cue` | score | 4/4 | 96 | 168 | 7.00 (6.5-8) | Epic finale: Large-scale finale: march, theme, battle, lament and triumph. Sections: prelude 16 @0.4 [SW], march 32 @0.7 [DSRB], theme 32 @0.8 [DSRBL], battle 32 @0.95 [DSRBLW], lament 16 @0.35 [SW], triumph 32 @1.0 [DSRBLW], coda 8 @0.6 [SR] | S062 |
| `score_long_suite` | `film_suite` | score | 4/4 | 104 | 512 | 19.69 (19-20) | Score suite: Twenty-minute concert suite of cues tracing a dramatic arc. Sections: opening_titles 32 @0.6 [DSRBL], home_theme 48 @0.4 [SWL], departure 48 @0.55 [SWB], wilderness 64 @0.35 [PSW], first_conflict 48 @0.85 [DSRB], romance 48 @0.45 [SWL], loss 32 @0.25 [SW], gathering 48 @0.65 [DSRB], final_battle 64 @1.0 [DSRBLW], resolution 32 @0.4 [SWL], end_credits 48 @0.6 [DSRBL] | S062 |
| `score_montage` | `montage_cue` | score | 4/4 | 112 | 80 | 2.86 (2.5-3.5) | Montage: Steadily accumulating layers for a sequence of short scenes. Sections: start 8 @0.4 [KP], layer1 16 @0.5 [DKP], layer2 16 @0.6 [DBKP], layer3 16 @0.75 [DBKPL], peak 16 @0.85 [DBKPLS], settle 8 @0.45 [KP] | general practice convention |
| `score_game_exploration` | `overworld_loop` | score | 3/4 | 96 | 144 | 4.50 (3.5-5) | Exploration loop: Loopable AB AB exploration music in triple metre with a loop transition bar group. Sections: intro 8 @0.3 [PK], a1 32 @0.5 [PKLB], b1 32 @0.55 [PKLBW], a2 32 @0.5 [PKLB], b2 32 @0.6 [PKLBW], transition 8 @0.4 [PK] | general practice convention |
| `score_boss_battle` | `boss_theme` | score | 4/4 | 168 | 128 | 3.05 (2.5-3.5) | Battle loop: Intense three-phase battle loop with a loop-point section. Sections: intro 8 @0.8 [DRS], phase1 32 @0.85 [DSRB], phase2 32 @0.9 [DSRBL], bridge 16 @0.7 [DSB], phase3 32 @1.0 [DSRBLW], loop_point 8 @0.85 [DSRB] | general practice convention |
| `ambient_arc_long` | `long_ambient_arc` | ambient | 4/4 | 66 | 192 | 11.64 (11-12.5) | Ambient arc: Slow arc from silence to a gentle bloom and back. Sections: emerge 32 @0.15 [P], drift1 48 @0.3 [PS], bloom 32 @0.55 [PSL], drift2 48 @0.35 [PSA], dissolve 32 @0.15 [P] | S055 |
| `ambient_drone_long` | `drone_twenty` | ambient | 4/4 | 48 | 240 | 20.00 (19-20) | Long drone: Near-static twenty-minute drone with one overtone episode. Sections: emerge 48 @0.1 [P], hold1 64 @0.2 [P], overtone 48 @0.35 [PL], hold2 64 @0.25 [PS], dissolve 16 @0.1 [P] | general practice convention |
| `ambient_sleep` | `night_long` | ambient | 4/4 | 56 | 252 | 18.00 (17-19) | Sleep piece: Monotonically decreasing energy over eighteen minutes. Sections: settle 32 @0.25 [PK], descent1 64 @0.2 [PK], descent2 64 @0.15 [P], deep 64 @0.1 [P], stillness 28 @0.05 [P] | general practice convention |
| `ambient_generative` | `process_ambient` | ambient | 4/4 | 72 | 256 | 14.22 (14-16) | Generative ambient form: Four long generations of a process framed by seed and fade sections. Sections: seed 32 @0.2 [P], generation1 48 @0.4 [PAL], generation2 48 @0.4 [PAL], generation3 48 @0.4 [PAL], generation4 48 @0.4 [PAL], fade 32 @0.2 [P] | S054 |
| `ambient_piano_form` | `sparse_piano_form` | ambient | 4/4 | 64 | 64 | 4.00 (3.5-5) | Ambient piano form: Sparse ABA piano piece with a long fading coda. Sections: a1 16 @0.3 [K], b 16 @0.4 [KP], a2 16 @0.35 [KP], coda 16 @0.2 [K] | general practice convention |
| `ambient_dark` | `dark_drone_form` | ambient | 4/4 | 54 | 160 | 11.85 (11-13) | Dark ambient form: Low-register drones with a single melodic apparition. Sections: abyss 32 @0.2 [P], rumble 48 @0.35 [PB], apparition 32 @0.5 [PBL], rumble2 32 @0.4 [PB], recede 16 @0.15 [P] | general practice convention |
| `ambient_meditation` | `meditation_twenty` | ambient | 4/4 | 40 | 192 | 19.20 (19-20) | Meditation: Very slow twenty-minute piece in breath-like long sections. Sections: breath_in 32 @0.15 [P], centre 64 @0.2 [PL], breath_out 32 @0.15 [P], stillness 32 @0.1 [P], return 32 @0.15 [PL] | general practice convention |
| `ambient_soundscape` | `landscape_form` | ambient | 4/4 | 70 | 112 | 6.40 (6-7.5) | Soundscape form: Textural scene changes with sparse percussion and arpeggios. Sections: dawn 24 @0.2 [P], motion 32 @0.4 [PAX], clearing 24 @0.5 [PAL], motion2 24 @0.4 [PAX], dusk 8 @0.2 [P] | general practice convention |
| `ambient_triple` | `ambient_three_four` | ambient | 3/4 | 60 | 132 | 6.60 (6-7) | Ambient waltz drift: Slow triple-metre ambient piece. Sections: emerge 24 @0.2 [P], drift1 48 @0.35 [PK], bloom 24 @0.5 [PKL], drift2 24 @0.3 [PK], dissolve 12 @0.15 [P] | general practice convention |
| `ambient_compound_long` | `ambient_six_eight_long` | ambient | 6/8 | 48 | 240 | 15.00 (15-17) | Compound ambient: Long compound-metre drift with one swell. Sections: emerge 32 @0.15 [P], drift1 64 @0.3 [PS], swell 48 @0.5 [PSL], drift2 64 @0.3 [PS], dissolve 32 @0.15 [P] | general practice convention |
| `folk_jig_set` | `jig_aabb_set` | folk | 6/8 | 116 | 128 | 3.31 (2.5-3.5) | Jig set: Two AABB dance tunes each played twice, the second with percussion. Sections: tune1_a1 8 @0.6 [LGB], tune1_a2 8 @0.6 [LGB], tune1_b1 8 @0.65 [LGB], tune1_b2 8 @0.65 [LGB], tune1_a3 8 @0.65 [LGB], tune1_a4 8 @0.65 [LGB], tune1_b3 8 @0.7 [LGB], tune1_b4 8 @0.7 [LGB], tune2_a1 8 @0.75 [LGBX], tune2_a2 8 @0.75 [LGBX], tune2_b1 8 @0.8 [LGBX], tune2_b2 8 @0.8 [LGBX], tune2_a3 8 @0.85 [LGBX], tune2_a4 8 @0.85 [LGBX], tune2_b3 8 @0.9 [LGBX], tune2_b4 8 @0.9 [LGBX] | general practice convention |
| `folk_slip_jig` | `nine_eight_tune` | folk | 9/8 | 112 | 96 | 3.86 (3.5-4.5) | Slip jig tune: AABB tune in 9/8 played three times. Sections: a1 8 @0.6 [LGB], a2 8 @0.6 [LGB], b1 8 @0.65 [LGB], b2 8 @0.65 [LGB], a3 8 @0.7 [LGB], a4 8 @0.7 [LGB], b3 8 @0.75 [LGB], b4 8 @0.75 [LGB], a5 8 @0.8 [LGBX], a6 8 @0.8 [LGBX], b5 8 @0.8 [LGBX], b6 8 @0.8 [LGBX] | general practice convention |
| `folk_reel` | `reel_aabb` | folk | 4/4 | 112 | 96 | 3.43 (2.5-3.5) | Reel set: Duple dance tune AABB three times with growing accompaniment. Sections: a1 8 @0.65 [LGB], a2 8 @0.65 [LGB], b1 8 @0.7 [LGB], b2 8 @0.7 [LGB], a3 8 @0.75 [LGBX], a4 8 @0.75 [LGBX], b3 8 @0.8 [LGBX], b4 8 @0.8 [LGBX], a5 8 @0.85 [LGBX], a6 8 @0.85 [LGBX], b5 8 @0.85 [LGBX], b6 8 @0.85 [LGBX] | general practice convention |
| `folk_waltz_tune` | `folk_waltz_aabb` | folk | 3/4 | 132 | 128 | 2.91 (2-3) | Dance waltz: AABB waltz tune played twice. Sections: a1 16 @0.55 [LGB], a2 16 @0.55 [LGB], b1 16 @0.6 [LGB], b2 16 @0.6 [LGB], a3 16 @0.65 [LGB], a4 16 @0.65 [LGB], b3 16 @0.65 [LGB], b4 16 @0.65 [LGB] | general practice convention |
| `folk_bluegrass` | `bluegrass_form` | folk | 2/4 | 180 | 152 | 1.69 (1.5-2) | Breakdown with breaks: Tune, instrumental breaks by different leads and a tag. Sections: kickoff 16 @0.7 [GBL], tune1 32 @0.75 [GBL], break1 32 @0.8 [GBL], break2 32 @0.85 [GBLW], tune2 32 @0.8 [GBL], tag 8 @0.7 [GBL] | general practice convention |
| `folk_ballad_strophic` | `story_ballad` | folk | 4/4 | 84 | 112 | 5.33 (5-6.5) | Narrative ballad: Long strophic narrative with an instrumental interlude. Sections: intro 4 @0.25 [G], stanza1 16 @0.45 [GL], stanza2 16 @0.45 [GL], stanza3 16 @0.45 [GL], stanza4 16 @0.45 [GL], interlude 8 @0.4 [GW], stanza5 16 @0.5 [GLB], stanza6 16 @0.5 [GLB], outro 4 @0.25 [G] | general practice convention |
| `folk_call_response_work` | `call_response_song` | folk | 4/4 | 100 | 68 | 2.72 (2.5-3.5) | Work-song call and response: Alternating solo calls and group responses over steady percussion. Sections: call1 4 @0.5 [LX], response1 4 @0.7 [LXW], call2 4 @0.5 [LX], response2 4 @0.7 [LXW], call3 4 @0.5 [LX], response3 4 @0.7 [LXW], call4 4 @0.5 [LX], response4 4 @0.7 [LXW], call5 4 @0.5 [LX], response5 4 @0.7 [LXW], call6 4 @0.5 [LX], response6 4 @0.7 [LXW], call7 4 @0.5 [LX], response7 4 @0.7 [LXW], call8 4 @0.5 [LX], response8 4 @0.7 [LXW], outro 4 @0.4 [X] | general practice convention |
| `folk_polka` | `two_four_dance` | folk | 2/4 | 120 | 132 | 2.20 (2-3) | Polka: Duple dance with strains, a trio and a return. Sections: intro 4 @0.6 [GB], a1 16 @0.65 [GBLW], a2 16 @0.65 [GBLW], b1 16 @0.7 [GBLW], b2 16 @0.7 [GBLW], trio 32 @0.55 [GBL], a3 16 @0.75 [GBLW], a4 16 @0.75 [GBLW] | general practice convention |
| `exp_additive_seven` | `seven_eight_form` | experimental | 7/8 | 140 | 120 | 3.00 (3-4) | Additive 7/8: Riff-based form in 2+2+3 grouping. Sections: intro 8 @0.5 [DG], a1 32 @0.65 [DGBL], b 32 @0.75 [DGBLA], a2 32 @0.7 [DGBL], coda 16 @0.6 [DGB] | S021 |
| `exp_progressive_five` | `five_four_prog` | experimental | 5/4 | 120 | 104 | 4.33 (4-5) | Quintuple progressive: Multi-section instrumental in 5/4 with a quiet interlude and climax. Sections: intro 8 @0.5 [DGB], theme 16 @0.65 [DGBL], development 24 @0.75 [DGBLK], interlude 16 @0.4 [KP], theme2 16 @0.7 [DGBL], climax 16 @0.9 [DGBLKS], coda 8 @0.5 [GK] | S021 |
| `exp_eleven_eight` | `eleven_eight_form` | experimental | 11/8 | 160 | 120 | 4.12 (3-4.5) | 11/8 cycle: Cyclic form in 11/8 (3+3+3+2). Sections: intro 8 @0.5 [DX], cycle1 32 @0.65 [DXBL], cycle2 32 @0.75 [DXBLA], break 8 @0.4 [X], cycle3 32 @0.85 [DXBLA], end 8 @0.6 [DX] | S021 |
| `exp_thirteen_eight` | `thirteen_eight_form` | experimental | 13/8 | 160 | 88 | 3.58 (3-4.5) | 13/8 cycle: ABA form in 13/8 (3+3+3+2+2). Sections: intro 8 @0.5 [DB], a 24 @0.65 [DBGL], b 24 @0.75 [DBGLA], a2 24 @0.7 [DBGL], coda 8 @0.55 [DB] | S021 |
| `exp_seven_four` | `seven_four_form` | experimental | 7/4 | 132 | 96 | 5.09 (4-5.5) | 7/4 groove: Long-bar 7/4 groove alternating with theme sections. Sections: intro 8 @0.45 [DB], groove1 24 @0.6 [DBK], theme 16 @0.7 [DBKL], groove2 24 @0.65 [DBK], theme2 16 @0.75 [DBKL], outro 8 @0.4 [DB] | S021 |
| `exp_process_long` | `phase_process_long` | experimental | 4/4 | 144 | 688 | 19.11 (18-20) | Gradual process: Seven long phases of an audible gradual process at constant texture. Sections: phase1 96 @0.5 [KA], phase2 96 @0.5 [KA], phase3 96 @0.5 [KA], phase4 96 @0.5 [KA], phase5 96 @0.5 [KA], phase6 96 @0.5 [KA], phase7 96 @0.5 [KA], resolve 16 @0.3 [K] | S059 |
| `exp_stochastic` | `cloud_form` | experimental | 4/4 | 90 | 176 | 7.82 (7.5-9) | Stochastic sections: Contrasting densities of probabilistic events. Sections: sparse 48 @0.25 [LX], dense 32 @0.85 [LXS], sparse2 48 @0.3 [LX], mixed 32 @0.6 [LXS], silence_like 16 @0.1 [X] | S052 |
| `exp_serial` | `row_form` | experimental | 4/4 | 84 | 88 | 4.19 (4-5.5) | Serial form: Sections presenting the row in its four forms, then combined. Sections: prime 16 @0.5 [LS], inversion 16 @0.55 [LS], retrograde 16 @0.6 [LSK], retrograde_inversion 16 @0.65 [LSK], combination 16 @0.75 [LSKW], coda 8 @0.3 [L] | general practice convention |
| `exp_fractal_growth` | `self_similar_form` | experimental | 4/4 | 100 | 208 | 8.32 (7-9) | Fractal growth: Section lengths double as an L-system grows, then decay. Sections: axiom 8 @0.2 [L], gen1 16 @0.35 [LA], gen2 32 @0.5 [LAB], gen3 64 @0.75 [LABP], gen4 64 @0.9 [LABPS], decay 24 @0.3 [L] | S053 |
| `exp_arch_palindrome` | `palindrome_form` | experimental | 4/4 | 108 | 128 | 4.74 (4-5.5) | Arch form: Symmetric ABCDCBA arch with the energy peak at the centre. Sections: a 16 @0.3 [KP], b 16 @0.5 [KPL], c 24 @0.7 [KPLS], d 16 @0.95 [DKPLSB], c2 24 @0.7 [KPLS], b2 16 @0.5 [KPL], a2 16 @0.3 [KP] | general practice convention |
