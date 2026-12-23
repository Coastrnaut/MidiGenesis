# MidiGenesis documentation

What this is: the index of the documentation for people who use MidiGenesis and for developers who build it.
How to run it: nothing to run; open the page you need from the table below, starting with the quick start.

Pages for people who use MidiGenesis and for developers who build it. New here? Start with the
[quick start](guides/quickstart.md).

| Page | Contents |
|---|---|
| [Quick start](guides/quickstart.md) | First song in the studio (AI-first) and on the command line |
| [Build and install](guides/build.md) | Windows setup, presets, tests, Qt-free core, install and package |
| [Studio guide](guides/professional.md) | Panels, piano roll, arrangement, versions, export, instrument preview, recovery |
| [AI composer](guides/ai-composer.md) | Local or cloud models, modes, consent, cost, connecting a provider |
| [Engines](guides/engines.md) | Strategies, genre profiles, forms, prompt words, pipelines, metrics, engine limits |
| [Privacy and security](guides/privacy-security.md) | What is sent, stored and recorded |
| [Troubleshooting](guides/troubleshooting.md) | Qt problems, crash recovery, library database |
| [Command line](cli/README.md) | `midigenesis`, `midigenesis_ws` and the studio command family, exit codes |
| [MCP server](mcp/README.md) | Setup in Claude Code or Claude Desktop, grants, limits; [tool catalog](../tests/resources/generated/mcp/tool-catalog.md) |
| [MGL](mgl/README.md) | The plan language; [grammar](mgl/grammar.md) |
| [Architecture](architecture/README.md) | Layers, dependency rules, workspace authority |
| [Licenses](licenses/THIRD_PARTY_NOTICES.md) | Third-party notices |

Machine-readable data used by the tools stays next to these pages (`metrics/metric-registry.json`, the JSON
schemas); the strategy fixtures are a test oracle in `tests/catalog/fixtures.json`. The [glossary](#glossary) and the
[reference index](#reference-midigenesis-documentation) are below; the former reference pages are folded into the
page of their topic, each under a "Reference:" heading. Design records, evidence, plans and the research notebook are
in [lab/](lab/README.md).

## Reference: MidiGenesis documentation

Documentation for people who use MidiGenesis and for developers who build or extend it. Start with the
[quickstart](guides/quickstart.md) or the [tutorial](guides/quickstart.md#reference-tutorial-your-first-song).

| Folder | Contents |
|---|---|
| [guides/](guides) | User and developer guides: quickstart, tutorial, AI composer, providers and privacy, workspace, build, troubleshooting |
| [mgl/](mgl/README.md) | The MGL music language: reference, coverage matrix and JSON schema |
| [mcp/](mcp/README.md#reference-midigenesis-mcp-protocol-pin-and-compatibility-matrix) | The MCP tool server: protocol, host configuration, tool catalog and schema |
| [architecture/](architecture/README.md#architecture-boundaries-mg-009) | Module boundaries, dependency rules, portability and architecture decision records |
| [catalog/](#strategy-catalog) | Generator strategy catalog, engine limits and fixtures |
| [metrics/](guides/engines.md#reference-metrics) | Metric catalog, registry, schema, evaluation view, ranking, preferences and calibration |
| [production/](guides/professional.md#production-midi-export-mg-295) | MIDI production export, [lanes of a DAW set](guides/professional.md#reference-songs-on-the-lanes-of-a-daw-set), [piano roll tools](guides/professional.md#piano-roll-tools) and the DAW import checklist |
| [evolution/](guides/engines.md#reference-mutation-catalog-mg-277-mgmutationsv2) | Mutation operators used by evolutionary search |
| [process/](lab/process/speckit.md) | The Spec Kit feature workflow used to develop MidiGenesis |
| [licenses/](licenses/THIRD_PARTY_NOTICES.md) | Third-party notices and the dependency manifest |

Plans, engineering work records, release and security records, the research source register, protocol and benchmark data and
generated reports are in [lab/engineering/](lab/engineering/README.md). The design records of the composer roles and how they coordinate are in
`docs/lab/design/orchestration/` (research/paper, 4dfaf356b), and the cleanup inventories and the scripts
consolidation plan in [lab/process/](lab/process/scripts-consolidation-plan.md). The rest of [lab/](lab) is the research
session's notebook.

<!-- The parts below were pages of their own until 12 December 2026; their text is unchanged except for heading levels and links. -->

### MidiGenesis

[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](../LICENSE)
![Target](https://img.shields.io/badge/target-Windows%20x64-lightgrey)
![C++](https://img.shields.io/badge/C%2B%2B-20-blue)
![Qt](https://img.shields.io/badge/GUI-Qt%206-green)

An open-source, local-first music composition engine for generating original, editable multitrack MIDI
using music theory, procedural algorithms, optional language models and evolutionary refinement.

It has four main parts: a Qt-free C++20 core (`mg_core`), a command-line tool (`midigenesis`), a Qt 6 Widgets studio
(`midigenesis_studio`) and a local MCP server (`midigenesis_mcp`). The install also ships the song-workspace
command line (`midigenesis_ws`), the song-workspace MCP server (`midigenesis_ws_mcp`) and the optional projectM
visualiser host (`midigenesis_visualhost`). Composition is offline and deterministic: the
same request and seed give byte-identical MIDI with the same build. Nothing is downloaded and, by default, no
outbound connection is made: a plain launch contacts nothing, opening AI settings checks only this computer (a
loopback probe for a local model server such as LM Studio), and remote providers are contacted only after you accept
AI generation and choose an explicitly allowlisted HTTPS provider such as the Claude API. See
[security](guides/privacy-security.md).

#### What it does today

- **Engines.** <!--count:strategies-->299 catalog strategies (melody, harmony, counterpoint and canon, rhythm and
  groove, bass, accompaniment, arpeggio, mathematical, stochastic, automata, spectral, form, orchestration,
  expression, transitions) and <!--count:presets-->59 genre profiles. See the [engines guide](guides/engines.md).
- **MGL.** A plan language with validator, formatter, compiler, decompiler, patches and previews
  ([MGL reference](mgl/README.md)); MGL 1 has <!--count:mgl-constructs-->159 constructs.
- **Evaluation.** <!--count:metrics-->153 explained metrics with calibration, multiobjective ranking and an evaluation
  view ([metrics](guides/engines.md#reference-metrics)); evolution, mutation and crossover catalogs and resumable campaigns.
- **Language models (optional).** Claude over the official API, or a local OpenAI-compatible server such as
  LM Studio, plan pieces that MidiGenesis' own engines then compose; budgets, consent, privacy filtering, audit and
  replay apply ([API and MCP setup](mcp/README.md#api-and-mcp-setup)). A real local-model run is recorded (MG-128).
- **MCP.** A stdio MCP server with <!--count:mcp-tools-->102 tools for inspection, generation, harmony, melody,
  rhythm, arrangement, evaluation, evolution, transactional edits and export, behind explicit grants.
- **Studio.** Timeline, piano roll, chords, tracks with mute, solo and locks, transport, variations, library, MGL
  editor, evaluation dock, provider settings, instrument preview with a user-installed FluidSynth and an approved
  SoundFont ([instrument preview](guides/professional.md#instrument-preview-and-the-optional-fluidsynth-backend-mg-294)).
- **Studio 2.0 (Round 3).** Durable song workspaces (a `.mgworkspace` folder over SQLite with versions, branches and
  crash recovery, plus a portable `.mgarchive`), a layered multi-track piano roll, AI-first and professional
  workspaces, and an AI composer with guided, collaborative and autonomous modes, a provider per role (native
  algorithms, Claude, or local Qwen) and approval of every change to the accepted song. Guides:
  [quickstart](guides/quickstart.md), [professional](guides/professional.md),
  [AI composer](guides/ai-composer.md), [privacy and security](guides/privacy-security.md),
  [workspace format](architecture/README.md#reference-song-workspace-format), [developer architecture](architecture/README.md#reference-developer-architecture-guide-mg-577).
- **Export.** MIDI, per-track MIDI, MusicXML (validated against the official 4.0 XSD in CTest), oscillator WAV
  preview, reproducible bundles, audiovisual packages with a frame-accurate visual feed that an optional, locally
  installed projectM can render ([visual bridge](guides/professional.md#reference-visual-bridge-and-audiovisual-export-mg-130-mg-131-mg-296)).

#### Status

**Research preview**, version 0.1.0, native Windows x64. **No release has been published: distribution is on hold**
(owner decision OD-4); nothing is tagged or uploaded. The latest declared round in
[`.autonomy/ledger.json`](../.autonomy/ledger.json) is <!--status:round-->Round 6 (the Paper v2 evidence pack, MG-644..MG-869,
[Round 6 plan](lab/engineering/autocreator.md), entries in
[round6-plan.md](lab/engineering/rounds/round6/round6-plan.md)); the ledger holds
<!--status:records-->869 cumulative records: 136 Round 1, 165 Round 2, 280 Round 3 (Studio 2.0,
[archived plan](lab/engineering/rounds/archive/autocreator-round3.md)), 30 Round 4 (the AI-first studio: 29 plan
features and the owner amendment MG-611), 32 Round 5 ([Round 5 plan](lab/engineering/rounds/round5/round5-plan.md))
and 226 Round 6 (184 planned plus 8 end-user fixes MG-828..MG-835 from the RP-178 audit and 34 C++/CMake tooling features MG-836..MG-869). Rounds 2 to 5 are implemented and gated and Round 6 is active; two Round 1 records
are blocked (MG-010 withdrawn by the owner, MG-135 the release candidate on hold). Every feature with its tests and
evidence is listed in [feature evidence](lab/engineering/reports/feature-evidence.md), the owner's open decisions in the
[owner review](lab/engineering/rounds/round2/owner-review.md), the per-area engineering verdict in the
[release readiness report](../tests/resources/generated/engineering/release/release-readiness.md), and the package, Qt modules and legal holds in
[release and packaging](lab/engineering/release/packaging.md). A hosted Windows CI workflow (GitHub Actions) builds and tests main;
its latest recorded verdict is in the release readiness report.

**Not done or not verified (claims we do not make):**

| Area | State |
|---|---|
| Still in progress | Round 6 is active and most of its features are still pending ([Round 6 plan](lab/engineering/rounds/round6/round6-plan.md)); Rounds 4 and 5 are complete in the ledger; see the live feature evidence |
| Real provider runs | Owner-approved smoke runs with Claude and local Qwen are recorded (MG-181, MG-298, MG-496), and the owner-approved plan-only versus tool-use full-song comparison with both (MG-375) is recorded as measurements only, with no quality claim; no listening was done |
| Musical quality | Metrics are explained estimates, not judgements; no listening study was run and none is claimed |
| DAW import | REAPER 7.86 import observed (MG-104, MG-295); other DAWs are not checked. See [DAW compatibility](guides/professional.md#reference-daw-compatibility-mg-104) |
| Packaging | The release candidate on a clean machine is blocked (MG-135); clean-VM and device checks are owner-only and pending ([release and packaging](lab/engineering/release/packaging.md)) |
| Performance | Measured on one development host only; several design targets are missed (see the release readiness report) |
| Removed scope | Specialized neural music models were removed in round 2 (MG-138); none is bundled, downloaded or used |

#### Quick start

Full walkthrough: [build guide](guides/build.md). You need Visual Studio 2026 (or 2022) with the C++ workload,
CMake 3.25 or newer, and Qt 6.5 or newer for MSVC x64.

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release
ctest --preset windows-msvc-release

$mg = ".\build\windows-msvc\Release\midigenesis.exe"
$env:PATH = "C:\Qt\6.11.1\msvc2022_64\bin;$env:PATH"    # your Qt kit; the installed package ships Qt
.\build\windows-msvc\Release\midigenesis_studio.exe      # studio: Generate > Compose... (Ctrl+G)
```

With `midigenesis` standing for `& $mg`, a first song, checked by the documentation checker against the current
build:

```console mg-verify
$ midigenesis generate --preset progressive_trance --tempo 128 --key D:minor --seed 2026 --out song.mid --project song.mgproj
wrote song.mid bars=160 tracks=7 notes=6970 seconds=300 engine=algorithmic
$ midigenesis validate song.mid
...
$ midigenesis export song.mgproj --dir out --name MySong
bundle ...MySong files=20
$ midigenesis reproduce out/MySong/generation_settings.json
identical: identical canonical MIDI
```

A short sample plan in MGL is [examples/morning_canon.mgl](../examples/morning_canon.mgl).
Batch examples: [examples/](../examples/README.md).

#### Documentation

| Guide | Contents |
|---|---|
| [Documentation index](#midigenesis-documentation) | What docs/ holds; plans, round records, release and security records are in docs/lab/engineering |
| [Build and install](guides/build.md) | Fresh Windows 11 setup, presets, tests, install, ZIP package |
| [Release and packaging](lab/engineering/release/packaging.md) | Package contents, Qt modules, legal holds, owner-only clean-VM and device checks |
| [Tutorial](guides/quickstart.md#reference-tutorial-your-first-song) | Your first song with the command line and in the studio |
| [Engines](guides/engines.md) | Strategy families, genre profiles, seeds and reproduction, optional models, extension SDK |
| [API and MCP setup](mcp/README.md#api-and-mcp-setup) | Claude and local model providers; registering the MCP server in a host |
| [MGL reference](mgl/README.md) | The plan language, its commands and generated reference pages |
| [Strategy catalog](#strategy-catalog) | Every strategy and genre profile, with fixtures |
| [Metrics](guides/engines.md#reference-metrics) | Metric catalog, calibration, ranking and evaluation view |
| [Provider operations](guides/ai-composer.md#reference-provider-operations-budgets-resilience-local-servers-privacy-and-audit) | Keys, budgets, resilience, LM Studio, privacy, audit and replay |
| [Instrument preview](guides/professional.md#instrument-preview-and-the-optional-fluidsynth-backend-mg-294), [visual bridge](guides/professional.md#reference-visual-bridge-and-audiovisual-export-mg-130-mg-131-mg-296) | FluidSynth preview and the projectM feed |
| [Troubleshooting](guides/troubleshooting.md) | Exit codes, Qt problems, recovery journal, library database |
| [Feature evidence](lab/engineering/reports/feature-evidence.md) | Every MG ID with its state, tests and evidence (generated) |
| [DAW compatibility](guides/professional.md#reference-daw-compatibility-mg-104) | Automated checks and the manual import procedure |
| [Experimental protocol](lab/engineering/protocol/protocol.md) | Frozen round-2 preregistration, sealed holdout prompts, reproducibility manifest |
| [Licenses](licenses/THIRD_PARTY_NOTICES.md) | Third-party notices and [dependencies](licenses/dependencies.json) |

The documentation is checked by `mg_repo_check docs-check` (CTest `docs.check`): verified command examples, counts,
generated MGL pages, sample hashes, links, and the rule that no removed model is described as active.

#### Contributing

Contributions are welcome. Start with [CONTRIBUTING.md](../CONTRIBUTING.md): build and test, the repository checks,
how a feature is made and where the documentation lives. Please discuss significant changes first and include tests
and dependency/license provenance. If you change the ledger, regenerate the evidence table
with `build/windows-msvc/Release/mg_ledger.exe evidence`. If you change documented commands or counts, run the documentation
checker (`ctest --preset windows-msvc-release -R "^docs\."`).

#### License

[MIT](../LICENSE). Optional third-party components, models and assets are subject to their own licenses.

### Contributing to MidiGenesis

This page is the starting point for a developer. It covers how to build and test, which checks guard the
repository, how a feature is made and where the documentation lives. The details are in the linked guides.

#### 1. Build and test

MidiGenesis targets native Windows x64 only: MSVC, CMake presets and Qt 6 (`msvc20xx_64` kit). WSL, MinGW and
32-bit kits are refused at configure. Prerequisites and every build output are listed in
[docs/guides/build.md](guides/build.md).

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release
ctest --preset windows-msvc-release
```

- Visual Studio 2022: use the `windows-msvc-vs2022` presets instead.
- The Qt-free core: `cmake --preset windows-msvc-core`, then the `windows-msvc-core-release` build and test presets.
  `mg_core` (core, MIDI, theory, generators, analysis, evolution, export) must never link Qt or open a network
  connection; configure checks the link and CTest `governance.qt_free_core` checks the sources.
- Qt tests run with `QT_QPA_PLATFORM=offscreen`. When you run the studio or a Qt test program by hand for a script
  or a check, set the same variable so no window opens.
- The presets set `CMAKE_SUPPRESS_REGENERATION`: re-run `cmake --preset ...` after changing any CMake file.

#### 2. Checks that guard the repository

Most repository rules are Python checks registered in CTest. They need Python 3.10+ (standard library only, run
with `python -I`) and no build:

```powershell
ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 8
```

- `docs.*` checks verify documented commands, counts, links and generated pages. If you change a documented
  command or number, run them.
- `governance.*` checks verify the ledger, the Qt-free core, privacy and offline rules, generated reports and the
  Spec Kit artifacts.
- GitHub Actions (`windows-ci`) builds Debug and Release, the Qt-free core, and runs the Release suite. Pushes that
  only touch `docs/lab/**`, `specs/rp-*/**` or top-level `*.md` files skip CI.

MidiGenesis is a C++ project: product code, tools and, over time, the repository checks are C++ built by CMake and
run through CTest. Python is kept for research experiments under `docs/lab` and for steps that cannot be done
otherwise. The checks are `mg_repo_check` subcommands, the ledger tool is `mg_ledger`, and the gate, the warm build
slots and the build tokens are CMake scripts (`cmake --workflow --preset gate` or `cmake -P cmake/gate.cmake`,
`cmake -P cmake/agent_slot.cmake`, `cmake -P cmake/build_token.cmake`); [scripts/README.md](../scripts/README.md) lists
the few Python and PowerShell files left and why, and `governance.r6_no_python_tooling` keeps new ones out
([docs/lab/process/scripts-consolidation-plan.md](lab/process/scripts-consolidation-plan.md) is the plan). The
commands on this page are the only ones a contributor needs.

#### 3. Making a feature

Every product change is a ledger feature with an `MG-NNN` id and a Spec Kit folder under `specs/`.

1. Bind the feature: `mg_ledger bind MG-NNN` (`mg_ledger` is `build/windows-msvc/Release/mg_ledger.exe`, built by the Release build or
   `cmake --build --preset windows-msvc-release --target mg_ledger`).
2. Run the eight Spec Kit steps in order: specify, clarify, plan, checklist, tasks, analyze, implement, converge
   (`.specify/` holds the templates and scripts). Review every checklist item before implementing; the ledger
   refuses a feature with unticked items.
3. Build, run the feature's own tests (`ctest --preset windows-msvc-release -R <name>`) and the full Release suite.
4. After a ledger change, validate and regenerate the reports:

   ```powershell
   build/windows-msvc/Release/mg_ledger.exe validate
   build/windows-msvc/Release/mg_ledger.exe evidence
   build/windows-msvc/Release/mg_ledger.exe owner-review --write
   ```

The execution ledger is `.autonomy/ledger.json`; the per-feature state is in
[docs/lab/engineering/reports/feature-evidence.md](lab/engineering/reports/feature-evidence.md). The project
principles are in [.specify/memory/constitution.md](../.specify/memory/constitution.md), and the active plan in
[docs/lab/engineering/autocreator.md](lab/engineering/autocreator.md).

#### 4. Rules a change must keep

- Offline by default: no outbound connection until the person enables and accepts a provider; no telemetry, no
  automatic downloads, no silent fallback from one provider to another. See
  [privacy and security](guides/privacy-security.md).
- No credentials in the repository, in workspaces or in logs.
- Preserve the MIT license and record the license and source of any new dependency in
  [docs/licenses](licenses/THIRD_PARTY_NOTICES.md). No copied songs, corpora or artist imitation.
- Keep fixture hashes stable, or change them explicitly with the reason.
- No AI or co-author attribution lines in commits, pull requests, docs or code.

#### 5. Where the documentation lives

| Folder | Contents |
|---|---|
| [README.md](../README.md) | What the product is, status, quick start and the user guide index |
| [docs/guides](guides) | User and developer guides (build, architecture, CLI, workspace, providers, troubleshooting) |
| [docs/cli](cli), [docs/mgl](mgl), [docs/mcp](mcp) | Command-line, song language and MCP reference |
| [docs/metrics](metrics), `tests/catalog/fixtures.json` | Metric registry and schema; the strategy fixture oracle |
| [docs/architecture](architecture) | Architecture decision records and boundaries |
| [docs/lab](lab) | Engineering plans, engineering work records, reports and research. Not needed to build or use the product |
| `specs/` | One Spec Kit folder per feature |

#### 6. Reporting problems

Open an issue with the steps, the expected and the actual result, and the version (`midigenesis --version`).

### Strategy catalog

The engines that write notes are catalog strategies: deterministic, parameterised generators, each with an id,
category, roles, parameter ranges, provenance and a fixture hash. The catalog currently holds
<!--count:strategies-->299 strategies, and `midigenesis generate --preset` accepts <!--count:presets-->59 genre
profiles that combine them (both numbers are compared with the built tool by the documentation checker).

| Page | Contents |
|---|---|
| [strategies.md](../tests/resources/generated/reference/catalog/strategies.md) | Every strategy with roles, parameters, provenance and fixture hash (generated by `catalog_tool`) |
| [integration.md](../tests/resources/generated/catalog/integration.md) | Catalog integration report: metadata, vocabulary, fixture runs, MGL reachability (MG-252, freshness-tested) |
| [semantic-diversity.md](../tests/resources/generated/catalog/semantic-diversity.md) | Multi-seed diversity, near-duplicates and coverage matrix (MG-253, freshness-tested) |
| [engine-limits.md](../tests/resources/generated/reference/catalog/engine-limits.md) | Measured minimum section bars and register span of every engine, and the per-section fallback chains (MG-636, freshness-tested) |
| [fixtures.json](../tests/catalog/fixtures.json) | Fixture fingerprint of every strategy; `catalog.cli_reachability` reruns each id from the CLI |
| [Genre profiles](guides/engines.md#genre-profiles-mg-250) | Every profile: family, metre, tempo, form and engines |
| [Generator browser](guides/engines.md#generator-browser-mg-256), [pipelines](guides/engines.md#generator-pipelines-mg-254) | Searching, previewing and chaining strategies |

#### Look up and try a strategy

```console mg-verify
$ midigenesis catalog arp_up
id=arp_up
name=Arpeggio: up
category=arpeggio
roles=arpeggio
param=gate min=0.1 max=1 default=0.7
min_section_bars=1
min_register_span=1
fixture_sha256=ff48477712bc1208e3292543e0cab060e884b6ce21dce4d50f37c4d374368903
$ midigenesis strategies --category canon --role lead
canon_at_octave	lead	canon	open	Canon at the octave
crab_canon	lead	canon	open	Crab canon
mirror_canon	lead	canon	open	Mirror canon
3 strategies
$ midigenesis preview arp_up --seed 4 --out arp.mid
preview arp_up v1 role=arpeggio seed=4 bars=0+8 notes=128 sha256=...
wrote arp.mid
```

`catalog ID` runs the strategy on the catalog fixture (D minor, 128 BPM, eight bars, seed 2026), so its
`fixture_sha256` equals the hash in [strategies.md](../tests/resources/generated/reference/catalog/strategies.md). `preview` renders it on its own into a MIDI file;
`generate --strategy ROLE=ID` uses it inside a full song. `min_section_bars` and `min_register_span` are the engine's
measured limits on that fixture ([engine-limits.md](../tests/resources/generated/reference/catalog/engine-limits.md)); the lines `limits.catalogue` and
`limits.song` give them again next to those measured in a section inside a song, each with its input (MG-3789). In a whole song a section where the engine
fails is written by the role's fallback engine and announced (MG-636).

#### List everything

```console mg-verify
$ midigenesis catalog
contour_ascending	melody	v1	Contour phrase (ascending)
...
299 strategies
$ midigenesis presets
progressive_trance	electronic	4/4	128	Progressive trance	historical
...
folk_waltz	acoustic	3/4	96	Folk waltz
...
57 presets
```

Each strategy is distinct: `test_catalog` requires pairwise-different output on a shared random stream, and the
semantic-diversity check compares them across seeds and contexts. Provenance names a technique or source of the
idea; every implementation is original.

## Glossary

What this is: the one shared list of MidiGenesis project words and abbreviations, each with a short plain definition.
Docs either define an abbreviation the first time they use it or rely on this page. Owner: the engineering lead.
The check `mg_repo_check jargon` (test `docs.jargon_check`) keeps the listed docs and this page in step.

### X06

The final closeout step of the current plan: the point after which branches merge, historic spec folders may retire and
the plan's records are closed.

### T6

The research readiness verdict that the last evidence line of the experiments has ended, so engineering may move on.

### EBR

Evidence build record: the record of which build produced a piece of evidence, with its commit and binary digests.

### CHART

The composite score computed from an MG Chart file itself (as opposed to the MIDI score computed from its exported MIDI), as reported by `midigenesis suggest`.

### QUIET

A marker file in the build-token folder: while it exists, no gate, build or test run starts on the machine.

### PCM

Pulse-code modulation: plain sampled audio, as stored in a WAV file.

### gate

A full build and test run on one pinned commit whose logs are recorded as evidence before features are marked passed.

### batch gate

One gate run that covers every feature merged since the last gate, recorded for all of them at once.

### slot

A persistent working folder with its own build tree where one agent builds and tests a group of features.

### build token

A permit that limits how many builds run at once on the machine; a build waits until a token is free.

### test token

A permit that limits how many test runs happen at once on the machine, like the build token for builds.

### ledger

The file `.autonomy/ledger.json` that lists every feature with its state, checks and evidence.

### MGL

MidiGenesis Language: the plain text format for songs, tracks, chords and notes that the tools read and write.

### MCP

Model Context Protocol: the standard way an assistant program calls the musical tools of MidiGenesis.

### Spec Kit

The specification workflow used for every feature: specify, clarify, plan, checklist, tasks, analyze, implement and
converge, each writing files under `specs/`.

### MG

The prefix of engineering feature ids such as MG-1169; each id has one entry in the ledger and one spec folder.

### NE5

The independent endpoint check of the experiment results (written NE5'), a separate program built only from the
independent oracle sources.

### ABC

A plain-text music notation for folk tunes; `midigenesis mgl import` reads it.

### ABI

Application binary interface: how compiled code passes data and calls functions, which must match between libraries.

### ADR

Architecture decision record: a short dated page that states one design decision and why it was taken.

### AI

Artificial intelligence; in MidiGenesis, a language model that plans or edits songs through the musical tools.

### API

Application programming interface: the set of calls one program offers to another, such as the Claude web service.

### ASCII

The basic 128-character text encoding (English letters, digits and punctuation).

### AST

Abstract syntax tree: the parsed structure of a plan or program before it is checked or compiled.

### BOM

Byte order mark: optional bytes at the start of a text file that mark its encoding.

### BPM

Beats per minute: the tempo of a piece.

### BSD

A family of permissive open-source licences, named after the Berkeley Software Distribution.

### CC

Control change: a MIDI message that sets a controller such as volume or sustain.

### CI

Continuous integration: the automatic build and test runs on every push to the shared repository. In statistics
tables, CI means confidence interval instead.

### CLI

Command-line interface: a program you run by typing commands in a terminal.

### CPU

Central processing unit: the main processor of a computer.

### CRLF

Carriage return and line feed: the two-character line ending used by Windows text files.

### CSV

Comma-separated values: a plain text table with one row per line.

### DAW

Digital audio workstation: a music production program such as REAPER, Ableton Live or Logic.

### DLL

Dynamic-link library: a Windows file of compiled code that programs load at run time.

### DPI

Dots per inch: the pixel density of a screen or a screenshot.

### EBNF

Extended Backus-Naur form: a standard way to write down the grammar of a language.

### FDL

Free Documentation License: the GNU licence for documentation text.

### FL

Part of the product name FL Studio, a music production program.

### FLAC

Free Lossless Audio Codec: a compressed audio file format that keeps every sample.

### GCC

The GNU compiler collection: the standard C and C++ compiler on Linux.

### GL

Short for OpenGL, a standard interface for drawing graphics with the graphics card.

### GLEW

A small library that loads OpenGL functions on Windows.

### GM

General MIDI: the standard list of 128 instrument sounds that MIDI program numbers select.

### GNU

A free-software project whose tools and licences (such as the GPL) many programs use.

### GPL

General Public License: the GNU copyleft licence.

### GPU

Graphics processing unit: the graphics card, used here only for the optional accelerated piano roll.

### GUI

Graphical user interface: the windows and buttons of the desktop app.

### HCI

Human-computer interaction: the study of how people use software.

### HEAD

In Git, the commit that is checked out now.

### HTTP

Hypertext transfer protocol: the web's request format; MidiGenesis allows it only to a local server on this computer.

### HTTPS

Encrypted HTTP: the only form MidiGenesis uses to reach a remote model provider.

### IP

Internet protocol; an IP address names a computer on a network.

### ISO

International Organization for Standardization; ISO 14977 is its standard for EBNF grammars.

### ITU

International Telecommunication Union: the standards body whose recommendation BS.1770 says how loudness is measured.

### JSON

JavaScript Object Notation: a plain text data format of objects, lists, strings and numbers.

### LF

Line feed: the one-character line ending used by Linux and macOS text files and by the repository.

### LGPL

Lesser General Public License: a GNU licence that allows linking from programs under other licences.

### LLM

Large language model, such as Claude or Qwen.

### LM

Language model, as in LM Studio: a program that runs a language model on this computer.

### LU

Loudness unit: the step of the loudness scale of BS.1770. A difference of 1 LU is a difference of 1 decibel.

### MIDI

Musical Instrument Digital Interface: the standard for notes and controls sent between music programs and devices.

### MIT

The permissive open-source licence of MidiGenesis, named after the Massachusetts Institute of Technology.

### MP3

A common compressed audio file format.

### MPE

MIDI Polyphonic Expression: a MIDI convention that gives each note its own channel, so each note can bend and change on its own.

### MSVC

Microsoft Visual C++: the compiler used for the Windows builds.

### OS

Operating system, such as Windows, Linux or macOS.

### PCG32

A small, fast random number generator used to make seeded results repeatable.

### PCRE2

A regular-expression library that Qt ships inside its own runtime files.

### PDF

Portable Document Format: a fixed-layout document file.

### PPQ

Pulses per quarter note: the time resolution of a MIDI file.

### REAPER

A music production program (a DAW) whose import script the owner checks by hand.

### RFC

Request for Comments: a numbered Internet standard document, such as RFC 4180 for CSV files.

### RMS

Root mean square: an average size of a signal or of a set of differences, used for loudness and distances.

### RPC

Remote procedure call: a request to run a function in another program; MCP uses JSON messages for this.

### SBOM

Software bill of materials: the list of every third-party component a release ships, with versions and licences.

### SDK

Software development kit: libraries and tools for building programs on a platform.

### SDL3

Version 3 of the Simple DirectMedia Layer library, shipped inside the FluidSynth Windows download.

### SHA

Secure hash algorithm; SHA-256 digests (written sha256) identify files by their exact bytes.

### SMF

Standard MIDI File: the usual file format for MIDI music, with the extension .mid.

### SSE

Server-sent events: the streaming format a web service uses to send a reply in parts.

### SVG

Scalable vector graphics: an image format made of shapes instead of pixels.

### TCP

Transmission control protocol: the connection type most network traffic uses.

### TLS

Transport layer security: the encryption used by HTTPS.

### UDP

User datagram protocol: a connectionless network message type.

### UI

User interface: the windows, menus and controls a person uses.

### URI

Uniform resource identifier: a name for a resource, such as a web address.

### URL

Uniform resource locator: a web address.

### USD

United States dollars, the currency of model provider costs.

### UX

User experience: how the app feels and works for the person using it.

### VC

Visual C++, Microsoft's C++ compiler; the VC++ runtime is the set of its library files a program needs.

### VM

Virtual machine: a computer simulated inside another one, used for clean-machine install checks.

### W3C

The World Wide Web Consortium, which publishes web standards such as PROV.

### PROV

The W3C standard for describing where data came from and how it was made.

### WAV

The usual uncompressed audio file format.

### WSL

Windows Subsystem for Linux: a way to run Linux programs on Windows.

### XKB

The X keyboard extension: Linux keyboard layout support that Qt needs at build time.

### XSD

A schema file format; here, the official file that defines which MusicXML documents are valid.

### ZIP

A common compressed archive file format.

### ANOVA

Analysis of variance: a statistical test that compares the means of several groups.

### AS

The Albrecht-Shanahan key profile: a table of how typical each pitch is in a key, used to guess a passage's key.

### AUC

Area under the curve: a score from 0.5 (chance) to 1 (perfect) of how well a measure separates two groups.

### BH

The Benjamini-Hochberg adjustment of p-values when many tests are run at once.

### HC

Half cadence: a phrase ending on the dominant chord.

### HL

The Hodges-Lehmann estimate: the median of paired differences, a robust size of an effect.

### IAC

Imperfect authentic cadence: a dominant-to-tonic ending without the strongest voicing.

### ICC

Intraclass correlation: how much repeated measurements of the same item agree.

### ITT

Intention to treat: every planned unit counts in the analysis, including failed or refused ones.

### KK

The Krumhansl-Kessler key profile: the classic table of how typical each pitch is in a major or minor key.

### MDE

Minimum detectable effect: the smallest effect a study of a given size can reliably find.

### MTMM

Multitrait-multimethod matrix: correlations that show whether different measures of the same quality agree.

### PAC

Perfect authentic cadence: a dominant-to-tonic ending with the tonic in the top voice.

### RT

Red team: an independent reviewer who tries to find faults in a claim, a check or its expected values.

### SD

Standard deviation: how spread out a set of numbers is.

### SE

Standard error: the expected spread of an estimate from sample to sample.

### TOST

Two one-sided tests: a statistical test that two results are equal within a stated margin.

### AABA

A song form of four sections where the third (B, the bridge) contrasts with the others (A).

### APT

The package installer of Debian and Ubuntu Linux.
