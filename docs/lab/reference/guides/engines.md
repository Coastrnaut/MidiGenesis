# Engines guide

> The public guide [docs/guides/engines.md](../../../guides/engines.md) is the maintained one. This longer lab copy is kept for its
> detail and sources; where the two differ, follow the public guide.

MidiGenesis composes with deterministic algorithmic engines that are always available offline. Optional language
models (Claude over the official API, or a local OpenAI-compatible server) can plan a piece, but the notes are always
written by these engines. Nothing on this page needs a network connection.

## Algorithmic strategies

The catalog holds <!--count:strategies-->292 strategies; each is a distinct, versioned, parameterised generator with
roles, parameter ranges, provenance and a fixture hash. `midigenesis catalog` lists them as `id`, `category`, version
and name, `midigenesis catalog ID` describes one and runs it on the catalog fixture, and `midigenesis strategies`
searches them by text, category, role and seed policy. The full table is
[docs/lab/reference/catalog/strategies.md](../catalog/strategies.md); the [catalog overview](../catalog/README.md) has worked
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
`midigenesis preview ID`, or chain several with a [generator pipeline](generator-pipelines.md).

```console mg-verify
$ midigenesis generate --preset techno --form a:8 --seed 4 --strategy lead=contour_wave --out lead.mid
wrote lead.mid bars=8 ...
...
track lead strategy=contour_wave notes=...
```

## Genre presets and profiles

`--preset` accepts <!--count:presets-->57 genre profiles: the 10 historical presets below (unchanged since the first version)
and the profiles added in MG-250 and MG-635, each with its family, metre, tempo range, form and the strategy for each role.
`midigenesis presets` lists them (id, family, metre, default tempo, name); [genre profiles](genre-profiles.md)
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
`"lead": "contour_arch"`. [Arrangement templates](arrangement-templates.md) describe the section forms.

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
  ([paper-code mismatches](../../round6/paper-code-mismatches.md)). Changing only the seed gives a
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
[API and MCP setup](api-mcp-setup.md) and [provider operations](provider-operations.md).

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
- **MCP.** The `midigenesis_mcp` server lets an MCP host call MidiGenesis tools directly ([API and MCP setup](api-mcp-setup.md)).
- **Specialized neural music models were removed** (MG-138). MidiGenesis does not ship, download or
  connect symbolic-music neural models and has no model tokenizer. The historical candidate list is kept in
  [docs/lab/engineering/rounds/archive/round1-neural-candidates.json](../../engineering/rounds/archive/round1-neural-candidates.json). Old requests or projects
  that name a legacy `neural:*` engine still work: routing uses the track's algorithmic fallback and records
  "legacy neural engine removed (round 2)".
- **SoundFonts / FluidSynth.** None bundled (the package ships no SoundFont and no SoundFont manifest). Audio previews use the built-in oscillator synth by default. A user-installed FluidSynth library and
  a SoundFont approved by SHA-256 can be selected in the studio's instrument preview
  ([instrument-preview.md](instrument-preview.md)); the command-line tool always uses the oscillator.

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
