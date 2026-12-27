# Contributing to MidiGenesis

This page is the starting point for a developer: how to build and test, the rules a change must keep, where the
documentation lives and how to report a problem.

## Build and test

MidiGenesis builds with CMake presets and Qt 6. Native Windows x64 with MSVC (`msvc20xx_64` kit) is the primary platform.
Linux x64 (GCC or Clang) and macOS arm64 (AppleClang) are development platforms. MinGW and 32-bit kits are refused at
configure. Prerequisites and build outputs are in the [build guide](docs/guides/build.md).

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release
ctest --preset windows-msvc-release
```

- Visual Studio 2022: use the `windows-msvc-vs2022` presets instead.
- The Qt-free core: `cmake --preset windows-msvc-core`, then the `windows-msvc-core-release` build and test presets.
- Qt tests run with `QT_QPA_PLATFORM=offscreen`. When you run the studio or a Qt test program by hand for a script
  or a check, set the same variable so no window opens.
- The presets set `CMAKE_SUPPRESS_REGENERATION`: re-run `cmake --preset ...` after changing any CMake file.

The documentation and repository checks run with
`ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 8`; run them when you change a documented command
or number.

## Rules a change must keep

- Native Windows x64 (MSVC, CMake and Qt 6) is the primary platform. A change for Linux or macOS
  leaves the Windows output byte-identical.
- `mg_core` (core, MIDI, theory, generators, analysis, evolution, export) never links Qt or opens a network
  connection. See the [architecture overview](docs/architecture/README.md).
- Offline by default: no outbound connection until the person enables and accepts a provider; no telemetry, no
  automatic downloads, no silent fallback from one provider to another. See
  [privacy and security](docs/guides/privacy-security.md).
- No credentials in the repository, in workspaces or in logs.
- Preserve the MIT license and record the license and source of any new dependency in
  `docs/licenses/THIRD_PARTY_NOTICES.md`. No copied songs, corpora or artist imitation.
- Keep fixture hashes stable, or change them explicitly with the reason.
- No AI or co-author attribution lines in commits, pull requests, docs or code.

How a feature is planned, recorded and checked before it merges is described in the
[feature process](docs/lab/process/speckit.md). The full earlier version of this page, with the ledger and check
commands, is kept in [docs/README.md](docs/README.md#contributing-to-midigenesis).

## Where the documentation lives

- [README.md](README.md): what the product is, its status and the quick start.
- [docs/README.md](docs/README.md): the index of user guides and reference pages.
- [docs/architecture/README.md](docs/architecture/README.md): layers, dependency rules and design records.
- `docs/lab`: engineering plans, reports and research. Not needed to build or use the product.

## Reporting problems

Open an issue with the steps, the expected and the actual result, and the version (`midigenesis --version`).
