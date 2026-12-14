# Engines guide

MidiGenesis composes with deterministic algorithmic engines that are always available offline. Optional language
models (Claude over the official API, or a local OpenAI-compatible server) can plan a piece, but the notes are always
written by these engines. Nothing on this page needs a network connection.

## Algorithmic strategies

The catalog holds <!--count:strategies-->292 strategies; each is a distinct, versioned, parameterised generator with
roles, parameter ranges, provenance and a fixture hash. `midigenesis catalog` lists them as `id`, `category`, version
and name, `midigenesis catalog ID` describes one and runs it on the catalog fixture, and `midigenesis strategies`
searches them by text, category, role and seed policy. The full table is in the
[strategy catalog](../../tests/resources/generated/reference/catalog/strategies.md). The families are melody and phrase, harmony and voice
leading, counterpoint and canon, rhythm, drums and groove, bass, accompaniment and arpeggio, mathematical and
generative (sequences, Markov chains, cellular automata, L-systems), minimalism, spectral and texture, and form,
energy, orchestration and expression.

Pick a strategy for a role when composing with `generate --strategy ROLE=ID[,ROLE=ID]`, or preview one with
`midigenesis preview ID`.

```console mg-verify
$ midigenesis generate --preset techno --form a:8 --seed 4 --strategy lead=contour_wave --out lead.mid
wrote lead.mid bars=8 ...
...
track lead strategy=contour_wave notes=...
```

## Genre presets and profiles

`--preset` accepts <!--count:presets-->57 genre profiles: 10 historical presets (such as `progressive_trance`, the
default, `techno`, `ambient`, `classical` and `jazz`) and newer profiles, each with its family, metre, tempo range,
form and the strategy for each role. `midigenesis presets` lists them (id, family, metre, default tempo, name).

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

A profile's parameters are widely taught, generic stylistic conventions chosen as starting points. They are not
definitions of a genre, none is modelled on an artist, composer, work or recording, and no claim of authenticity or
listening outcome is made. Every pair of profiles differs in several descriptor fields (family, metre, tempo band,
groove, harmony grammar, form, roles and engines). Section energies come from the section label (for example `intro`
0.3, `verse` 0.5, `chorus` 0.8, `drop` 0.95), and a role sounds only in sections whose energy reaches its threshold.
`generation_settings.json` in every bundle records which strategy played each role, for example
`"lead": "contour_arch"`. More detail: [genre profiles](../lab/reference/guides/engines.md#genre-profiles-mg-250).

## Forms

`--form` takes either explicit sections (`verse:8,chorus:8`) or the id or alias of one of 108 arrangement templates
(8 historical ones such as `pop`, `rock` and `jazz_aaba`, and 100 newer ones such as `song_radio_single`,
`dance_club_extended` or `song_waltz_ballad`); AI plans use the same names. A template section is
`label:bars:energy:ROLES`: energy (0..1) drives the section's intensity and ROLES lists the roles that play (D drums,
B bass, K piano, C chords, P pad, S strings, A arpeggio, G guitar, L lead, W winds, R brass, X percussion). Each
template declares a duration window between 1 and 20 minutes at its nominal tempo; other tempi scale the length.
Templates are generic form conventions; none reproduces the structure of a specific song or recording. More detail:
[arrangement templates](../lab/reference/guides/engines.md#arrangement-templates-mg-251).

## Determinism, seeds and reproduction

- All randomness comes from xoshiro256** streams seeded through SplitMix64, integer arithmetic that
  gives the same stream with any compiler (`test_core_model`, cross-checked by the Python oracle
  `oracle.rng_reference`). No standard-library distributions are used. Time is measured in integer ticks.
- The same request and `--seed` produce byte-identical MIDI with the same build: the same compiler
  version, compiler flags and floating-point mode. Several generators also call floating-point library
  functions (`std::sin`, `std::exp`, `std::pow`, `std::log` and others), whose results can differ between
  compilers and runtime libraries, so MIDI from a different build is not claimed to be identical.
  Cross-compiler results are tracked by the Round 6 E01 determinism census
  ([experiments](../lab/round6/experiments-r6.md)) and mismatch item 16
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

- **Genre.** One alias table maps words to presets: whole words only, case ignored (`lo-fi`, `Lo Fi` and `LOFI`
  read the same). When several phrases match, the earliest wins, then the longest; the others are reported as "also
  matched". With no genre word the default `progressive_trance` is used and a notice says so.
- **Key.** A note letter with an optional accidental and a mode ("E minor", "B-flat", "C-sharp dorian"), or a bare
  capital tonic after "in", "key" or "key of" ("in E" is E major).
- **Tempo.** A number with a unit or tempo word ("120 bpm", "tempo 140"); a range is read as its midpoint. Words such
  as "slow" or "fast" are not read. Tempi outside 40-200 BPM are clamped, and the line says so.

The command always prints the key and tempo it used and why. `midigenesis aliases` lists the alias table and
`midigenesis aliases --resolve "TEXT"` shows how a prompt is read without generating. More detail:
[prompt aliases](../lab/reference/guides/prompt-aliases.md).

## Generator pipelines

A pipeline chains catalog strategies and transformations as a JSON document: generate a melody with one strategy,
develop it with motif transforms (transpose, invert, retrograde, augment, sequence and others), let a bass follow it on
chord tones, or take the rhythm of a drum pattern with the pitches of a melody. Pipelines are data, no code is loaded,
and the result is deterministic for a given document and seed. A pitch outside 0..127 is an error, never clamped
silently. Run one with `midigenesis pipeline PIPELINE.json [--seed N] [--project FILE.mgproj] [--out FILE.mid]
[--json]`; with `--project` the outputs go to that project's tracks (the project file is not modified), and a
change of locked material is refused: a locked track, section or region lock. Locked notes are kept. More detail: [generator pipelines](../lab/reference/guides/engines.md#generator-pipelines-mg-254).

## Metrics

Metrics are explained estimates of measurable properties of a score: pitch and interval statistics, harmony, voice
leading, tension, rhythm, groove, texture, form, development, expression, originality and prompt adherence. They are
not judgements of taste or quality. The registry holds <!--count:metrics-->133 metrics. `midigenesis analyze FILE`
reports the baseline metrics with an explanation each, a composite score against a genre weight profile and a
structural validity check; `--all` reports every metric. Unknown metrics are left out of the composite, never counted
as zero. In the studio, the Evaluation view shows self-similarity, tension and energy curves. More detail:
[metrics](../lab/reference/metrics/README.md).

## Engine limits

Each engine has a measured minimum section length (in bars) and a minimum register span; below them it fails with an
error such as `gen.bad_range`. `midigenesis catalog ID` prints both limits for one engine. When an engine fails for one
track in one section, MGL compile and `midigenesis generate` try the role's fallback engines and announce the switch
(MGL warning `mgl.compile.engine_fallback`, a `fallback:` line from `generate`); if none succeeds the section stays
silent, also announced. To keep the engine you chose, lengthen the section, widen the track's register, or choose
another engine. The limits are measured in one context, so harmony-dependent engines can still fail above them. The
full table is in [engine limits](../../tests/resources/generated/reference/catalog/engine-limits.md).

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
- The installer copies the sample to `bin\extensions\sample_extension\`. In the studio, **Tools > Extensions...**
  lists the extensions found and enables one, and **Tools > Generate into selected track (extension)** runs an
  enabled extension on the selection.
