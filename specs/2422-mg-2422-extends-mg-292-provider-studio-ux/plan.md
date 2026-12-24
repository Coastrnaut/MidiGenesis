# Implementation Plan: The whole offline journey by keyboard and screen reader (MG-2422)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements later) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The pieces exist in mg_core: the start screen choices with their Alt mnemonics (`startItems`, src/shell/start_screen.cpp:72,
"Compose offline" = Alt+O), the connection-state words (`connectionStateText`, include/midigenesis/shell/start_screen.h),
the IA catalogue with every command's keyboard path (`embeddedIaCatalogue`, include/midigenesis/shell/ia_catalogue.h:77,
data in resources/ux/ia-catalogue.json: `action:actionNewSong` "Alt+F, W", `action:actionPlay` "Space",
`action:actionSave` "Ctrl+S", `action:actionExportProductionMidi` "Alt+F, P", `action:actionCommandPalette` "Ctrl+K",
menu-bar keys Alt+F/E/G/T/N/V/H) and the MG-465 pattern of a Qt-free accessibility table walked later by a GUI test
(include/midigenesis/shell/composer_access.h). The gap: `tab:dockProviders/providerStudio` gives "Header connection
status, then Provider studio" and `dock:dockProviders` "Click the connection status in the header", which are pointer
paths. The provider studio's widgets already carry accessible names (src/gui/provider_studio.cpp:68-78 `named()`:
`studioMode` "Provider mode", `studioStatus` "Provider status").

This feature adds a Qt-free journey table and checker in mg_core (`include/midigenesis/shell/offline_journey.h`,
`src/shell/offline_journey.cpp`): `offlineJourney()` returns the 8 steps; `checkJourney(steps, catalogue, startItems)`
returns pass or the first failing step with a `journey.*` code. Keyboard paths are catalogue ids (or the start item id),
resolved through the catalogue so no key text is duplicated. The catalogue entry for the provider studio tab gets the
palette path "Ctrl+K, Provider studio, Enter" (the palette opens panels by name, src/gui/palette_routes.cpp:221
`openPanelDefault`). A checked-in copy of the MG-292-era entry text is the planted revert.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang dev builds)
**Primary Dependencies**: mg_core shell (ia_catalogue, start_screen, composer_access pattern); resources/ux/ia-catalogue.json
(embedded at configure time by cmake/MidiGenesisResources.cmake)
**Storage**: none (no stored preference added; the start-screen and studio preferences keep their MG-586/MG-292 keys)
**Testing**: new Qt-free program `offline_journey_check` (tests/core_standalone/) registered in tests/privacy_provider.cmake
as `backlog.r8_149.ac01` (catalogue journey passes, 8/8 steps, <= 16 actions, offline words) and
`backlog.r8_149.ac01_planted` (four planted broken journeys plus the MG-292-era catalogue text each fail with their code);
existing `core.composer_access`, `core.shell_settings`, `core.shell_levels`, `core.shell_review_hub` and the catalogue's
own checks (MG-584) stay green after the catalogue edit
**Target Platform**: Windows x64 of record; Linux/macOS dev builds
**Project Type**: desktop app with a Qt-free core, CLI and MCP
**Performance Goals**: n/a (check under 5 s)
**Constraints**: mg_core Qt-free; no network, no provider, no consent prompt in the journey; announcement words never carry
song content, paths or provider text
**Scale/Scope**: about 150 lines (table, checker), one catalogue line, one test program

## Constitution Check

- I/II Qt-free, offline core: table and checker in mg_core. PASS
- III Safe integrations: the offline journey sends nothing; no consent asked because nothing leaves the computer. PASS
- IV Accessibility (Studio 2.0 rules: accessible keyboard equivalent): every step keyboard-reachable and named. PASS
- V Proportionate verification: one program, existing shell checks as regression; the live window walk is a split. PASS
- No fabricated human evidence: real screen-reader listening is not claimed. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/2422-mg-2422-extends-mg-292-provider-studio-ux/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/offline-journey.md
└── checklists/requirements.md, checklists/journey.md
```

### Source Code (repository root)

```text
include/midigenesis/shell/offline_journey.h, src/shell/offline_journey.cpp   # journey table + checker (new)
resources/ux/ia-catalogue.json                                               # providerStudio tab keys: palette path
tests/core_standalone/offline_journey_check.cpp                              # backlog.r8_149.ac01, ac01_planted
tests/resources/offline_journey/mg292-catalogue-entry.json                   # planted MG-292-era entry
tests/privacy_provider.cmake, tests/governance/gate_core_step/core-step-dropped-tests.tsv (if dropped)
tests/resources/generated/engineering/rounds/round4/ux/ia-catalogue.md, .../panel-reference.md  # regenerate if checked
```

**Structure Decision**: a sibling of composer_access in src/shell; no CLI or MCP name.

## Splits

- GUI split (proposed new id, studio window slot): an offscreen QTest that walks the live studio window along
  `offlineJourney()` by keyboard only (start screen, palette, provider studio, wizard, transport, save, export dialogs),
  reads each control's accessible name and the announced texts through the accessibility interface, and counts zero
  transport attempts and consent prompts (MG-292 counters). Registered as `backlog.r8_149.ac01_window` in tests/gui. If
  the walk finds a path missing in the window, that split wires it.
- `dock:dockProviders` keeps its header text; it is not on the journey (the tab is), so it is not changed here.

## Results

2026-12-24, slot-2b at e184ec5595 (feat/group-3-studio-window after its merge of main), Release:
- Step 1: backlog.r8_149.ac01 and backlog.r8_149.ac01_planted pass (C:/GIT/MidiGenesis-tmp/group-logs/g3/test-green-1.log).
- Step 2: core.composer_access, core.shell_settings, core.shell_levels and core.shell_review_hub pass (same log).
- Step 3: governance.interface_index and governance.r6_test_honesty fail, for causes outside this feature
  (group-logs/g3/test-gov-2.log): the interface index finds five studio command rows changed on main (studio private
  add, list, remove, settle; studio storage cleanup), a generated list to renew; test honesty names 17 pass-pattern
  tests of other areas without a reason and two stale reasons. None of them is offline_journey_check.

## Complexity Tracking

None.
