# Engines guide

MidiGenesis composes with deterministic algorithmic engines that are always available offline. Optional AI
is an add-on that is off by default. In version 0.1.0 no model is approved and no shipped code path
contacts one.

## Algorithmic strategies

`midigenesis catalog` lists every registered strategy as `id`, `category`, version and name. The last line
is the total (`292 strategies`, checked by the `cli.catalog` test). The full table, with roles, parameter
ranges, provenance and a fixture hash for each strategy, is
[docs/catalog/strategies.md](../catalog/strategies.md). `test_catalog` checks that every strategy is valid
and that no two are aliases (no two produce the same output from the same random stream).

| Family (catalog categories) | Count | Examples |
|---|---|---|
| Melody, motif, phrase, technique | 18 | contour phrases (arch, wave, ...), motif sequences, inversion and retrograde answers, call and response, hocket, tintinnabuli |
| Sequence, math | 20 | Fibonacci, Recaman, Thue-Morse, Collatz and other integer sequences; Fourier contour, Lissajous |
| Stochastic, chaos | 16 | Markov melodies, 1/f, Brownian and Levy-flight walks; logistic-map, Lorenz, Henon melodies |
| Automata, L-system, fractal | 13 | Rule 30/90/110 and Game of Life, L-system dragon curve and plant, Mandelbrot escape melody |
| Rhythm, drums, groove | 13 | Euclidean layers, additive meter, polyrhythms, son clave, drum styles, swung riff |
| Bass, accompaniment, arpeggio | 20 | walking, octave, pedal and tresillo bass; Alberti, block and broken comping; eight arpeggiators |
| Canon, counterpoint, serial, minimalism | 10 | crab and mirror canons, first-species counterpoint, twelve-tone row, isorhythm, phasing |
| Ambient, texture, spectral, transition, search | 8 | drone fifths, voice-led pads, harmonic-series melody, riser build, beam-search melody |

The counts come from the category column of the catalog and add up to 118.

## Genre presets

Each preset sets a form, harmony style, tempo range, track roles and the strategy used for each role. The
presets come from [include/midigenesis/generators/song.h](../../include/midigenesis/generators/song.h) and
`src/generators/song.cpp`. `test_song` checks that all 10 produce valid MIDI.

| `--preset` | Character |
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
`"lead": "contour_arch"`.

## Determinism, seeds and reproduction

- All randomness comes from platform-independent xoshiro256** streams seeded through SplitMix64
  (`test_core_model`, cross-checked by the Python oracle `oracle.rng_reference`). No standard-library
  distributions are used. Time is measured in integer ticks.
- The same request and `--seed` produce byte-identical MIDI. Changing only the seed gives a different
  piece in the same style.
- `generation_settings.json` stores the full request, the engine version, the catalog hash and
  `midiSha256`. `midigenesis reproduce <bundle>\generation_settings.json` composes the song again and exits
  0 with `identical: ...` only when the canonical MIDI matches (`cli.reproduce` test). Otherwise it prints
  `not reproduced: <reason>` and exits 5.
- Release builds are reproducible: two clean rebuilds gave identical `mg_core.lib` and `midigenesis.exe`
  (MG-004).

## Prompts

`generate --prompt` and the studio wizard's *Apply prompt* turn text into a request with an offline,
rule-based parser. Explicit options such as `--preset`, `--tempo` and `--key` override what the parser
reads from the text. No model is involved, and the output always reports `engine=algorithmic`.

## Optional AI (off by default)

Round 2 policy: Claude over HTTPS and explicitly approved general-purpose LLM connections are allowed only through the explicit network modes and allowlist (MG-139), alongside local Qwen. Specialized neural music models were removed from active scope (MG-138). No training or model downloads. See [AutoCreator](../../autocreator.md) and [research](../research/round2-musical-intelligence.md).

- **Local LLM endpoint.** The studio's *Models* panel accepts an OpenAI-compatible endpoint on this machine
  (`127.0.0.1`, `::1` or `localhost`). Networking is off by default: choose *Local only* (or *Approved
  remote*) as the network mode first (MG-139, see [security](../security.md)). Accepting the URL does not
  contact it.
  In 0.1.0 neither the CLI nor the studio sends planning requests to an endpoint. The client and its
  fallback logic exist and are tested against mock servers only. A real run with a local model (Qwen
  profile in [models/profiles/qwen.json](../../models/profiles/qwen.json)) is `blocked` (MG-063
  real-validation).
- **Mock versus real.** Mock providers report `isMock() == true` and the provenance `mock`. Real providers
  record `llm:<model>@<endpoint>`. The ledger never accepts mock-only evidence as a real-model result.
- **Specialized neural music models were removed in round 2** (MG-138). MidiGenesis uses general-purpose
  LLMs (optional local endpoint now, Claude in later round-2 features) to drive its own deterministic engines;
  it does not ship, download or connect symbolic-music neural models, and has no model tokenizer. The
  historical round-1 candidate list is kept in [docs/archive/round1-neural-candidates.json](../archive/round1-neural-candidates.json).
  Old requests or projects that name a `neural:*` engine still work: routing uses the track's algorithmic
  fallback and records "legacy neural engine removed (round 2)". The *Models* panel lists manifest entries
  read-only; entries of a removed kind show as unsupported and can never be enabled.
- **SoundFonts / FluidSynth.** None bundled
  ([models/manifests/soundfonts.json](../../models/manifests/soundfonts.json) stays empty). By default audio
  previews use the built-in oscillator synth. A user-installed FluidSynth library and a SoundFont approved by
  SHA-256 can be selected in the studio's Instrument preview panel (MG-294,
  [instrument-preview.md](instrument-preview.md)); the CLI always uses the oscillator.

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
- Host API (`include/midigenesis/qt/extensions.h`): `discoverExtensions(dir)` only reads manifests.
  `ExtensionHost::enable()` starts a process, and only after an explicit enable. It refuses invalid
  manifests and API versions that do not match. Returned notes are validated. Tested by `test_extensions`.
- The installer copies the sample to `bin\extensions\sample_extension\`. In 0.1.0 the studio has no menu
  for enabling extensions. The SDK is a C++ API for now.
- Experimental algorithms from the discovery lab run in an AppContainer/Job Object sandbox (256 MiB, 5 s
  CPU; `test_sandbox`).
