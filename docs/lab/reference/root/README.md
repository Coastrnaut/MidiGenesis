# MidiGenesis

[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](../../../../LICENSE)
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
[security](../../engineering/security/security.md).

## What it does today

- **Engines.** <!--count:strategies-->292 catalog strategies (melody, harmony, counterpoint and canon, rhythm and
  groove, bass, accompaniment, arpeggio, mathematical, stochastic, automata, spectral, form, orchestration,
  expression, transitions) and <!--count:presets-->57 genre profiles. See the [engines guide](../../../guides/engines.md).
- **MGL.** A plan language with validator, formatter, compiler, decompiler, patches and previews
  ([MGL reference](../../../mgl/README.md)); MGL 1 has <!--count:mgl-constructs-->129 constructs.
- **Evaluation.** <!--count:metrics-->118 explained metrics with calibration, multiobjective ranking and an evaluation
  view ([metrics](../../../metrics/README.md)); evolution, mutation and crossover catalogs and resumable campaigns.
- **Language models (optional).** Claude over the official API, or a local OpenAI-compatible server such as
  LM Studio, plan pieces that MidiGenesis' own engines then compose; budgets, consent, privacy filtering, audit and
  replay apply ([API and MCP setup](../../../guides/api-mcp-setup.md)). A real local-model run is recorded (MG-128).
- **MCP.** A stdio MCP server with <!--count:mcp-tools-->76 tools for inspection, generation, harmony, melody,
  rhythm, arrangement, evaluation, evolution, transactional edits and export, behind explicit grants.
- **Studio.** Timeline, piano roll, chords, tracks with mute, solo and locks, transport, variations, library, MGL
  editor, evaluation dock, provider settings, instrument preview with a user-installed FluidSynth and an approved
  SoundFont ([instrument preview](../../../guides/instrument-preview.md)).
- **Studio 2.0 (Round 3).** Durable song workspaces (a `.mgworkspace` folder over SQLite with versions, branches and
  crash recovery, plus a portable `.mgarchive`), a layered multi-track piano roll, AI-first and professional
  workspaces, and an AI composer with guided, collaborative and autonomous modes, a provider per role (native
  algorithms, Claude, or local Qwen) and approval of every change to the accepted song. Guides:
  [quickstart](../../../guides/quickstart.md), [professional](../../../guides/professional.md),
  [AI composer](../../../guides/ai-composer.md), [privacy and security](../../../guides/privacy-security.md),
  [workspace format](../guides/workspace-format.md), [developer architecture](../../../guides/developer-architecture.md).
- **Export.** MIDI, per-track MIDI, MusicXML (validated against the official 4.0 XSD in CTest), oscillator WAV
  preview, reproducible bundles, audiovisual packages with a frame-accurate visual feed that an optional, locally
  installed projectM can render ([visual bridge](../guides/visual-bridge.md)).

## Status

**Research preview**, version 0.1.0, native Windows x64. **No release has been published: distribution is on hold**
(owner decision OD-4); nothing is tagged or uploaded. The latest declared round in
[`.autonomy/ledger.json`](../../../../.autonomy/ledger.json) is <!--status:round-->Round 6 (the Paper v2 evidence pack, MG-644..MG-869,
[Round 6 plan](../../engineering/autocreator.md), entries in
[round6-plan.md](../../engineering/rounds/round6/round6-plan.md)); the ledger holds
<!--status:records-->869 cumulative records: 136 Round 1, 165 Round 2, 280 Round 3 (Studio 2.0,
[archived plan](../../engineering/rounds/archive/autocreator-round3.md)), 30 Round 4 (the AI-first studio: 29 plan
features and the owner amendment MG-611), 32 Round 5 ([Round 5 plan](../../engineering/rounds/round5/round5-plan.md))
and 226 Round 6 (184 planned plus 8 end-user fixes MG-828..MG-835 from the RP-178 audit and 34 C++/CMake tooling features MG-836..MG-869). Rounds 2 to 5 are implemented and gated and Round 6 is active; two Round 1 records
are blocked (MG-010 withdrawn by the owner, MG-135 the release candidate on hold). Every feature with its tests and
evidence is listed in [feature evidence](../../engineering/reports/feature-evidence.md), the owner's open decisions in the
[owner review](../../engineering/rounds/round2/owner-review.md), the per-area engineering verdict in the
[release readiness report](../../engineering/release/release-readiness.md), and the package, Qt modules and legal holds in
[release and packaging](../../engineering/release/packaging.md). A hosted Windows CI workflow (GitHub Actions) builds and tests main;
its latest recorded verdict is in the release readiness report.

**Not done or not verified (claims we do not make):**

| Area | State |
|---|---|
| Still in progress | Round 6 is active and most of its features are still pending ([Round 6 plan](../../engineering/rounds/round6/round6-plan.md)); Rounds 4 and 5 are complete in the ledger; see the live feature evidence |
| Real provider runs | Owner-approved smoke runs with Claude and local Qwen are recorded (MG-181, MG-298, MG-496), and the owner-approved plan-only versus tool-use full-song comparison with both (MG-375) is recorded as measurements only, with no quality claim; no listening was done |
| Musical quality | Metrics are explained estimates, not judgements; no listening study was run and none is claimed |
| DAW import | REAPER 7.86 import observed (MG-104, MG-295); other DAWs are not checked. See [DAW compatibility](../guides/daw-compatibility.md) |
| Packaging | The release candidate on a clean machine is blocked (MG-135); clean-VM and device checks are owner-only and pending ([release and packaging](../../engineering/release/packaging.md)) |
| Performance | Measured on one development host only; several design targets are missed (see the release readiness report) |
| Removed scope | Specialized neural music models were removed in round 2 (MG-138); none is bundled, downloaded or used |

## Quick start

Full walkthrough: [build guide](../../../guides/build.md). You need Visual Studio 2026 (or 2022) with the C++ workload,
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

Short pieces made this way, with their exact commands and hashes, are in [sample compositions](../../../samples/README.md).
Batch examples: [examples/](../../../../examples/README.md).

## Documentation

| Guide | Contents |
|---|---|
| [Documentation index](../../../README.md) | What docs/ holds; plans, round records, release and security records are in docs/lab/engineering |
| [Build and install](../../../guides/build.md) | Fresh Windows 11 setup, presets, tests, install, ZIP package |
| [Release and packaging](../../engineering/release/packaging.md) | Package contents, Qt modules, legal holds, owner-only clean-VM and device checks |
| [Tutorial](../../../guides/tutorial.md) | Your first song with the command line and in the studio |
| [Engines](../../../guides/engines.md) | Strategy families, genre profiles, seeds and reproduction, optional models, extension SDK |
| [API and MCP setup](../../../guides/api-mcp-setup.md) | Claude and local model providers; registering the MCP server in a host |
| [MGL reference](../../../mgl/README.md) | The plan language, its commands and generated reference pages |
| [Strategy catalog](../catalog/README.md) | Every strategy and genre profile, with fixtures |
| [Metrics](../../../metrics/README.md) | Metric catalog, calibration, ranking and evaluation view |
| [Sample compositions](../../../samples/README.md) | Four short pieces generated by MidiGenesis, reproducible by SHA-256 |
| [Provider operations](../guides/provider-operations.md) | Keys, budgets, resilience, LM Studio, privacy, audit and replay |
| [Instrument preview](../../../guides/instrument-preview.md), [visual bridge](../guides/visual-bridge.md) | FluidSynth preview and the projectM feed |
| [Troubleshooting](../../../guides/troubleshooting.md) | Exit codes, Qt problems, recovery journal, library database |
| [Feature evidence](../../engineering/reports/feature-evidence.md) | Every MG ID with its state, tests and evidence (generated) |
| [DAW compatibility](../guides/daw-compatibility.md) | Automated checks and the manual import procedure |
| [Experimental protocol](../../engineering/protocol/protocol.md) | Frozen round-2 preregistration, sealed holdout prompts, reproducibility manifest |
| [Licenses](../../../licenses/THIRD_PARTY_NOTICES.md) | Third-party notices and [dependencies](../../../licenses/dependencies.json) |

The documentation is checked by `mg_repo_check docs-check` (CTest `docs.check`): verified command examples, counts,
generated MGL pages, sample hashes, links, and the rule that no removed model is described as active.

## Contributing

Contributions are welcome. Start with [CONTRIBUTING.md](../../../../CONTRIBUTING.md): build and test, the repository checks,
how a feature is made and where the documentation lives. Please discuss significant changes first and include tests
and dependency/license provenance. If you change the ledger, regenerate the evidence table
with `build/windows-msvc/Release/mg_ledger.exe evidence`. If you change documented commands or counts, run the documentation
checker (`ctest --preset windows-msvc-release -R "^docs\."`).

## License

[MIT](../../../../LICENSE). Optional third-party components, models and assets are subject to their own licenses.
