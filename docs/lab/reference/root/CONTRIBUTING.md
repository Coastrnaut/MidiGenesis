# Contributing to MidiGenesis

This page is the starting point for a developer. It covers how to build and test, which checks guard the
repository, how a feature is made and where the documentation lives. The details are in the linked guides.

## 1. Build and test

MidiGenesis targets native Windows x64 only: MSVC, CMake presets and Qt 6 (`msvc20xx_64` kit). WSL, MinGW and
32-bit kits are refused at configure. Prerequisites and every build output are listed in
[docs/guides/build.md](../../../guides/build.md).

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

## 2. Checks that guard the repository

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
`cmake -P cmake/agent_slot.cmake`, `cmake -P cmake/build_token.cmake`); [scripts/README.md](../../../../scripts/README.md) lists
the few Python and PowerShell files left and why, and `governance.r6_no_python_tooling` keeps new ones out
([docs/lab/process/scripts-consolidation-plan.md](../../process/scripts-consolidation-plan.md) is the plan). The
commands on this page are the only ones a contributor needs.

## 3. Making a feature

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
[docs/lab/engineering/reports/feature-evidence.md](../../engineering/reports/feature-evidence.md). The project
principles are in [.specify/memory/constitution.md](../../../../.specify/memory/constitution.md), and the active plan in
[docs/lab/engineering/autocreator.md](../../engineering/autocreator.md).

## 4. Rules a change must keep

- Offline by default: no outbound connection until the person enables and accepts a provider; no telemetry, no
  automatic downloads, no silent fallback from one provider to another. See
  [privacy and security](../../../guides/privacy-security.md).
- No credentials in the repository, in workspaces or in logs.
- Preserve the MIT license and record the license and source of any new dependency in
  [docs/licenses](../../../licenses/THIRD_PARTY_NOTICES.md). No copied songs, corpora or artist imitation.
- Keep fixture hashes stable, or change them explicitly with the reason.
- No AI or co-author attribution lines in commits, pull requests, docs or code.

## 5. Where the documentation lives

| Folder | Contents |
|---|---|
| [README.md](../../../../README.md) | What the product is, status, quick start and the user guide index |
| [docs/guides](../../../guides) | User and developer guides (build, architecture, CLI, workspace, providers, troubleshooting) |
| [docs/cli](../../../cli), [docs/mgl](../../../mgl), [docs/mcp](../../../mcp) | Command-line, song language and MCP reference |
| [docs/catalog](../../../catalog), [docs/metrics](../../../metrics), [docs/samples](../../../samples) | Strategy catalog, metrics and sample pieces (partly generated) |
| [docs/architecture](../../../architecture) | Architecture decision records and boundaries |
| [docs/lab](../..) | Engineering plans, engineering work records, reports and research. Not needed to build or use the product |
| `specs/` | One Spec Kit folder per feature |

## 6. Reporting problems

Open an issue with the steps, the expected and the actual result, and the version (`midigenesis --version`).
