# MidiGenesis

[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
![Target](https://img.shields.io/badge/target-Windows%20x64-lightgrey)
![C++](https://img.shields.io/badge/C%2B%2B-20-blue)
![Qt](https://img.shields.io/badge/GUI-Qt%206-green)

What this is: the main page of MidiGenesis, an offline song and album studio that writes MIDI files, with optional
help from a language model.
How to run it: build it as described under Quick start below (or in docs/guides/build.md), then start the studio app or the
`midigenesis` command line; the quick start in docs/guides/quickstart.md walks through a first song.

An open-source, local-first music composition engine for generating original, editable multitrack MIDI
using music theory, procedural algorithms, optional language models and evolutionary refinement.

It has four main parts: a Qt-free C++20 core (`mg_core`), a command-line tool (`midigenesis`), a Qt 6 Widgets studio
(`midigenesis_studio`) and a local MCP server (`midigenesis_mcp`). The install also ships the song-workspace
command line (`midigenesis_ws`), the song-workspace MCP server (`midigenesis_ws_mcp`) and the optional projectM
visualiser host (`midigenesis_visualhost`). Composition is offline and deterministic: the
same request and seed give byte-identical MIDI with the same build. Nothing is downloaded and, by default, no
outbound connection is made: a plain launch contacts nothing, opening AI settings checks only this computer (a
loopback probe for a local model server such as LM Studio), and remote providers are contacted only after you accept
AI generation and choose an explicitly allowlisted HTTPS provider such as the Claude API. If you turn on Claude Code with
your own subscription, that separate program makes its own connection to Anthropic. See
[security](docs/guides/privacy-security.md).

## What it does

- **Engines.** <!--count:strategies-->299 catalog strategies and <!--count:presets-->59 genre profiles
  ([engines guide](docs/guides/engines.md)).
- **MGL.** A plan language with validator, formatter, compiler and decompiler ([MGL reference](docs/mgl/README.md));
  MGL 1 has <!--count:mgl-constructs-->159 constructs.
- **Evaluation.** <!--count:metrics-->153 explained metrics, ranking and evolutionary refinement.
- **Studio.** Song workspaces with versions, branches and crash recovery, a multi-track piano roll, and an AI composer
  with guided, collaborative and autonomous modes that asks before any change to the accepted song
  ([professional guide](docs/guides/professional.md), [AI composer](docs/guides/ai-composer.md)).
- **Language models (optional).** Claude over the official API, Claude Code with your own subscription, or a local server
  such as LM Studio. They plan pieces that the built-in engines then compose, and they can write or change parts.
  Claude and Claude Code ask for your consent first. You can set cost limits for the Claude API and usage limits for Claude Code.
- **MCP.** A stdio MCP server with <!--count:mcp-tools-->103 tools behind explicit grants ([MCP setup](docs/mcp/README.md)).
- **Export.** MIDI, per-track MIDI, MusicXML, WAV preview and reproducible bundles.

## Status

**Research preview**, version 0.1.0, native Windows x64. **No release has been published: distribution is on hold**;
nothing is tagged or uploaded. Development is tracked in [`.autonomy/ledger.json`](.autonomy/ledger.json): the latest
round is <!--status:round-->Round 8 and the ledger holds <!--status:records-->3940 records on 2026-12-22 (136 Round 1,
165 Round 2, 280 Round 3, 30 Round 4, 32 Round 5, 350 Round 6 with the Round 7 amendment, 287 Round 8 and 2660 backlog). Package and readiness records:
[release and packaging](docs/lab/engineering/release/packaging.md),
[release readiness](tests/resources/generated/engineering/release/release-readiness.md). Metrics are explained estimates, not
judgements of quality; no listening study was run. What is not done or not verified is listed in the
[full project overview](docs/README.md#status).

## Quick start

Full walkthrough: [build guide](docs/guides/build.md). You need Visual Studio 2026 (or 2022) with the C++ workload,
CMake 3.25 or newer, and Qt 6.5 or newer for MSVC x64.

### Build and open the studio

Run these in PowerShell from the repository folder:

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release
ctest --preset windows-msvc-release

# Let PowerShell find the programs you just built and your Qt kit (change the Qt path to match your install;
# the installed package already includes Qt):
$env:PATH = "$PWD\build\windows-msvc\Release;C:\Qt\6.11.1\msvc2022_64\bin;$env:PATH"

midigenesis_studio    # opens the studio; make a song with Generate > Compose... (Ctrl+G)
```

### Make your first song from the command line

`midigenesis` is the command-line program you just built. In the same PowerShell window, these four commands make a
five-minute progressive trance track, check the MIDI file, export the project as a bundle of files, and confirm that
the saved settings rebuild exactly the same MIDI. Lines with `...` are shortened output. The documentation checker
runs these commands against every build, so the output shown is what you should see:

```console mg-verify host=windows,linux,macos
$ midigenesis generate --preset progressive_trance --tempo 128 --key D:minor --seed 2026 --out song.mid --project song.mgproj
wrote song.mid bars=160 tracks=7 notes=6970 seconds=300 engine=algorithmic
$ midigenesis validate song.mid
...
$ midigenesis export song.mgproj --dir out --name MySong
bundle ...MySong files=20
$ midigenesis reproduce out/MySong/generation_settings.json
identical: identical canonical MIDI
```

A short sample plan in MGL is [examples/morning_canon.mgl](examples/morning_canon.mgl).
Batch examples: [examples/](examples/README.md).

## Documentation

| Page | Contents |
|---|---|
| [Quick start](docs/guides/quickstart.md) | First song in the studio and on the command line |
| [Build and install](docs/guides/build.md) | Windows setup, presets, tests, install, package |
| [Studio guide](docs/guides/professional.md) | Piano roll, arrangement, versions, export, recovery |
| [AI composer](docs/guides/ai-composer.md) | Providers, modes, consent, cost |
| [Privacy and security](docs/guides/privacy-security.md) | What is sent, stored and recorded |
| [CLI](docs/cli/README.md), [MCP](docs/mcp/README.md), [MGL](docs/mgl/README.md) | Command-line, MCP and plan-language reference |
| [Architecture](docs/architecture/README.md) | Layers and dependency rules |
| [All pages](docs/README.md) | Documentation index; research and engineering records are in [docs/lab](docs/lab/README.md) |

## Contributing

Contributions are welcome. Start with [CONTRIBUTING.md](CONTRIBUTING.md). If you change documented commands or
counts, run the documentation checks (`ctest --preset windows-msvc-release -R "^docs\."`).

## License

[MIT](LICENSE). Optional third-party components are subject to their own licenses
([third-party notices](docs/licenses/THIRD_PARTY_NOTICES.md)).
