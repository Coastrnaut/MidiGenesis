# Implementation Plan: MG-598 Command palette

**Branch**: `598-mg-598-command-palette` | **Date**: 2026-12-02 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/598-mg-598-command-palette/spec.md`

## Summary

Extend the MG-401 command palette (Ctrl+K, both shells) from "window commands of the key map" to every inventory
command, every catalogued panel and every catalogued setting, each with the MG-584 catalogue's help text as its
one-line description, a category prefix and its keyboard path. The catalogue JSON is embedded in mg_core at configure
time (same mechanism as the MG-410 design tokens) and parsed by a Qt-free `mg::shell` catalogue model; a Qt-free
builder merges it with the live commands that the studio reads from its QActions at open time. Panels open and
settings open through two replaceable routes (seams for MG-597 Panels tab and MG-601 Settings window); the defaults use
today's commands, docks and tabs. A GUI test in both shells reads the catalogue file from the source tree and fails on
any missing command, panel or setting, any description difference, or a stale embedded catalogue.

## Technical Context

**Language/Version**: C++20 (MSVC, /W4 /WX), CMake presets; Qt 6 Widgets for the studio half

**Primary Dependencies**: mg_core `mg::Json` parser (MG-013); existing `mg::shell::searchPalette`; `KeyActionMap` (MG-527); `ShellPresentation` dispatcher (MG-393)

**Storage**: none (nothing stored; the catalogue is embedded read-only bytes)

**Testing**: core standalone `core.shell_palette_catalogue` (Qt-free, every preset); Qt test `test_palette_catalogue` (offscreen, both shells, RUN_SERIAL); existing `core.shell_palette`, `test_command_palette`, `test_keyboard_journey` stay green

**Target Platform**: Windows x64 desktop

**Project Type**: native desktop application (core library + Qt Widgets studio)

**Performance Goals**: palette build at open time over about 250 entries; no timing benchmark (lead rule), only a functional test

**Constraints**: mg_core Qt-free and network-free; no new strings duplicated from the catalogue in code; no network objects

**Scale/Scope**: 215 catalogue items; about 110 inventory actions per shell; 67 panel items; 28 settings items

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: C++20/CMake/Qt 6 Widgets only |
| II Offline deterministic core | Pass: catalogue model and builder in mg_core use no Qt, no network; deterministic ordering |
| III Safe optional integrations | Pass: opening/searching contacts nothing; a provider panel opened from the palette sends nothing (same as its menu) |
| IV Human control / durable workspace | Pass: entries run the same commands as menus; no new mutation path |
| V Test-first evidence | Pass: red logs for the core check and the GUI test before implementation |
| VI Honest claims | Pass: automated checks only; no usability claim |
| VII Provenance/privacy/license | Pass: no new sources; catalogue text is project-authored |

Re-check after design: unchanged (pass).

## Project Structure

### Documentation (this feature)

```text
specs/598-mg-598-command-palette/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/palette-catalogue-contract.md
├── checklists/requirements.md, checklists/palette.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/shell/ia_catalogue.h        # NEW Qt-free catalogue model + embedded accessor
src/shell/ia_catalogue.cpp                       # NEW parser, shell filter, owner/cover lookup
include/midigenesis/shell/palette.h              # EXTEND PaletteEntry (kind, category, description, catalogueId, covers, section) + buildCataloguePalette
src/shell/palette.cpp                            # EXTEND description scoring + builder
src/CMakeLists.txt                               # embed docs/round4/ux/ia-catalogue.json into mg_core
src/gui/command_palette.h/.cpp                   # EXTEND: catalogue entries, routes, display/spoken text
src/gui/palette_routes.h/.cpp                    # NEW default panel and settings routes (seams)
src/gui/mainwindow.h/.cpp                        # commandPalette() accessor (lazy, same instance)
tests/core_standalone/shell_palette_catalogue_check.cpp   # NEW
tests/gui/test_palette_catalogue.cpp             # NEW
tests/shell.cmake                                # register both
```

**Structure Decision**: The catalogue model lives beside the other Qt-free shell catalogues (`midigenesis/shell/`),
so MG-599 (panel help) and MG-605 (panel reference) reuse it. GUI routing stays in `src/gui`, out of the studio_shell
layout code.

## Interfaces

See [contracts/palette-catalogue-contract.md](contracts/palette-catalogue-contract.md) and [data-model.md](data-model.md).

```cpp
// midigenesis/shell/ia_catalogue.h
struct IaItem { std::string id, kind, name, help, keys, homeType, homeTarget, panelsGroup;
                std::vector<std::string> shells, covers; bool reachableToday = true; bool primary = false;
                bool inShell(std::string_view shell) const; bool isPanel() const; bool retired() const; };
struct IaSection { std::string id, name; };
struct IaCatalogue { std::vector<IaItem> items; std::vector<IaSection> settingsSections, panelsGroups;
                     const IaItem* find(std::string_view id) const;
                     const IaItem* owner(std::string_view inventoryId, std::string_view shell) const; // item itself or a covering item
                     std::vector<std::string> inventoryCommands(std::string_view shell) const; };    // action ids, no "action:" prefix
Result<IaCatalogue> parseIaCatalogue(std::string_view json);
std::string_view embeddedIaCatalogueText();
const Result<IaCatalogue>& embeddedIaCatalogue();   // parsed once

// midigenesis/shell/palette.h (additions)
enum class PaletteKind : std::uint8_t { Command, Panel, Setting };
struct PaletteEntry { ... existing ...; PaletteKind kind; std::string category, description, catalogueId, section;
                      std::vector<std::string> commandIds; };
struct LiveCommand { std::string id, label, menuPath, topMenu, keyPath, reason; bool available = true; };
struct CataloguePalette { std::vector<PaletteEntry> entries; std::vector<std::string> missing, uncatalogued; };
using PanelReason = std::function<std::string(const IaItem&)>;   // "" = can be opened
CataloguePalette buildCataloguePalette(const IaCatalogue&, std::string_view shell, const std::vector<LiveCommand>&, const PanelReason&);
bool isTransientDialog(const IaItem&);   // QFileDialog/QMessageBox/QInputDialog

// src/gui/palette_routes.h
using PanelRoute = std::function<bool(const QString& catalogueId)>;
using SettingsRoute = std::function<bool(const QString& section, const QString& catalogueId)>;
QString panelUnavailableReason(MainWindow&, const mg::shell::IaItem&);
bool openPanelDefault(MainWindow&, const mg::shell::IaItem&);
bool openSettingDefault(MainWindow&, const QString& section, const mg::shell::IaItem&);
// CommandPalette: setPanelRoute(PanelRoute), setSettingsRoute(SettingsRoute), resetRoutes(); MainWindow::commandPalette()
```

## Fixture / oracle

- Oracle: `docs/round4/ux/ia-catalogue.json` read from the source tree in the test (compile definition
  `MG_SOURCE_DIR`), parsed independently by the test with the same core parser but the expected sets computed by the
  test's own loops (not by `inventoryCommands`).
- Core fixture: a small hand-written catalogue JSON in the core check (two shells, a retired item, a panel covering a
  show command, a settings action, a settings dialog, a transient dialog, an uncatalogued live command).
- Negative: catalogue with a changed help text and a missing live command; the builder reports `missing`; the
  comparison helper reports the description difference.

## Thread / transaction boundaries

GUI thread only; building is a pure function over value types. No workspace writes; running an entry runs the same
QAction or dispatcher command as the menu (dispatch source "search").

## Accessibility

Rows carry `Qt::AccessibleTextRole` "category: name, description, keys ..., unavailable: reason"; field, list,
status and popup keep their names (MG-401). Keyboard: unchanged MG-401 key handling.

## Complexity Tracking

None.
