# MidiGenesis

[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
![Target](https://img.shields.io/badge/target-Windows%20x64-lightgrey)
![C++](https://img.shields.io/badge/C%2B%2B-20-blue)
![Qt](https://img.shields.io/badge/GUI-Qt%206-green)

An open-source, local-first music composition engine for generating original, editable multitrack MIDI
using music theory, procedural algorithms, optional generative AI and evolutionary refinement.

It has three parts: a Qt-free C++20 core (`mg_core`), a command-line tool (`midigenesis`) and a Qt 6
Widgets studio (`midigenesis_studio`). Composition is offline and deterministic: the same request and seed
give byte-identical MIDI. Nothing is downloaded and, by default, no network is used: networking is off until you choose a mode in the studio's Models panel (local only, or explicitly allowlisted HTTPS providers). See [security](docs/security.md).

## Status

Version 0.1.0, native Windows x64. The [AutoCreator plan](autocreator.md) now defines 301 cumulative features: 136 historical (132 passed, 4 blocked at baseline), 165 new pending features. Round 2 focuses on optional Claude and local general-purpose LLM composition, MGL, MCP, musical quality, expanded strategies and evaluation. Networking stays off by default; remote HTTPS providers are possible only through an explicit network mode and allowlist (MG-139), and the Claude transport itself is still being implemented.
Gate states live in [`.autonomy/ledger.json`](.autonomy/ledger.json). Every feature, with its tests and
evidence, is listed in [docs/guides/feature-evidence.md](docs/guides/feature-evidence.md).

**Round 1 passing automated gates (132 of 136, recorded baseline):** MIDI read/write/validate, the score model, theory, 118 algorithmic
strategies, 10 genre presets, analysis and quality metrics, evolution and resumable campaigns, an offline
oscillator renderer, the export bundle, visual-event and audiovisual export, the studio (timeline, piano roll,
chords, tracks, transport, variations, library, extensions), the CLI, fuzzing, the SBOM and the Windows ZIP
package. Hosted Windows CI is green since round 2 (MG-142, run 46370442125; the historical MG-008 record stays as written). Blocked (owner action): formal MusicXML XSD validation (MG-102), historical real LLM/neural model
run (MG-128; active scope replaced by new Claude/Qwen validation) and the release candidate (MG-135). Full status: [final report](docs/final-report.md).

**Not done or not verified (claims we do not make):**

| Area | State |
|---|---|
| DAW import (FL Studio, Ableton, Cubase, REAPER) | Never observed: no DAW on the reference host. See [DAW compatibility](docs/guides/daw-compatibility.md) |
| LLM composition | Claude/MCP and MGL are planned; existing local LLM path mock-tested only. Specialized neural model candidates are legacy, being removed from active scope; none bundled |
| MusicXML | Well-formedness and structure are checked. Formal MusicXML 4.0 XSD validation is pending (MG-102 `blocked`) |
| Audio | The oscillator render is real. Audibility on a local speaker has not been confirmed by a person. FluidSynth/SoundFonts are not approved |
| Packaging | Install and ZIP pass a clean-PATH launch on the dev host. A clean Windows VM run is pending; distribution is on license hold ([review register](docs/licenses/review-register.md)) |
| CI | The workflow is committed but has never run (historically not run; current Actions status must be checked) |
| Listening / accessibility | No human listening test and no manual screen-reader review yet |
| Long runs / visualizers | No overnight campaign run (a 48 s real campaign was measured); no VisualCore/projectM/video integration |

Round 2 research: [literature and experiment plan](docs/research/round2-musical-intelligence.md). All new features are pending; no quality improvement or real Claude run is claimed.

## Quick start

Full walkthrough: [docs/guides/build.md](docs/guides/build.md). You need Visual Studio 2026 (or 2022) with the
C++ workload, CMake 3.25 or newer, and Qt 6.5 or newer for MSVC x64.

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release
ctest --preset windows-msvc-release

$mg = ".\build\windows-msvc\Release\midigenesis.exe"
& $mg generate --preset progressive_trance --tempo 128 --key D:minor --seed 2026 --out song.mid --project song.mgproj
& $mg validate song.mid
& $mg export song.mgproj --dir out --name MySong
& $mg reproduce out\MySong\generation_settings.json      # prints "identical: ..."

$env:PATH = "C:\Qt\6.11.1\msvc2022_64\bin;$env:PATH"    # your Qt kit; the installed package ships Qt
.\build\windows-msvc\Release\midigenesis_studio.exe      # studio: Generate > Compose... (Ctrl+G)
```

Batch examples: [examples/](examples/README.md).

## Documentation

| Guide | Contents |
|---|---|
| [Build and install](docs/guides/build.md) | Fresh Windows 11 setup, presets, tests, install, ZIP package |
| [Tutorial](docs/guides/tutorial.md) | Your first song with the CLI and in the studio |
| [Engines](docs/guides/engines.md) | Strategy families, presets, seeds, optional AI, extension SDK |
| [Troubleshooting](docs/guides/troubleshooting.md) | Exit codes, Qt problems, recovery journal, library database |
| [Feature evidence](docs/guides/feature-evidence.md) | Every MG ID with its state, tests and evidence (generated) |
| [DAW compatibility](docs/guides/daw-compatibility.md) | Automated checks and the manual import procedure |
| [Strategy catalog](docs/catalog/strategies.md) | All 292 strategies with parameters and fixture hashes |
| [Experimental protocol](docs/protocol/protocol.md) | Frozen round-2 preregistration, sealed holdout prompts, reproducibility manifest; human listening evidence pending (owner-run) |
| [Owner review](docs/round2-owner-review.md) | Generated list of blocked features, real-validation sub-gates and autonomous decisions awaiting the owner |
| [Licenses](docs/licenses/THIRD_PARTY_NOTICES.md) | Third-party notices and [dependencies](docs/licenses/dependencies.json) |

## Contributing

Contributions are welcome. Please discuss significant changes first, follow the engineering specifications,
and include tests and dependency/license provenance. If you change the ledger, regenerate the evidence table
with `python scripts/feature_evidence.py`.

## License

[MIT](LICENSE). Optional third-party components, models and assets are subject to their own licenses.
