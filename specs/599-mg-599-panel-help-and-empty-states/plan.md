# Implementation Plan: MG-599 Panel help and empty states

**Branch**: `599-mg-599-panel-help-and-empty-states` | **Date**: 2026-12-02 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/599-mg-599-panel-help-and-empty-states/spec.md`

## Summary

A reusable `PanelHelpHeader` widget shows, for a catalogue id, "<panel name>: <catalogue help>" plus a help button,
an optional current-tab line, and an optional guided empty state (reason + at most one primary command button). A
`PanelHelpInstaller` attaches one header to every dock of both shells in a strip reserved at the top of the dock's
scroll area (a `PanelScrollArea`, a `QScrollArea` subclass the two existing dock helpers now create, so
`dock->widget()` is still a scroll area holding the panel). Tabbed docks follow their current tab (page property
`mgTab` or `roleView`). An empty-state table classifies every catalogued panel. Text comes only from the embedded
catalogue (MG-598 model). A GUI test in both shells compares every header with the catalogue file in the source tree.

## Technical Context

**Language/Version**: C++20 (MSVC /W4 /WX), Qt 6 Widgets

**Primary Dependencies**: `mg::shell::embeddedIaCatalogue` (MG-598), `StudioDocument` signals (`changed`, `projectOpened`), `MainWindow::shellName`, `mg::shell::isConsolidatedDock` (MG-399)

**Storage**: none

**Testing**: Qt test `test_panel_help` (offscreen, both shells, RUN_SERIAL); existing dock/layout suites (`test_dock_consolidation`, `test_responsive_layout`, `test_composer_workbench`, `test_generator_browser`, `test_mgl_editor`, `test_command_palette`, `test_palette_catalogue`) stay green

**Target Platform**: Windows x64 desktop

**Project Type**: Qt Widgets studio feature

**Performance Goals**: no timing claims (lead rule); headers update on signals only, no polling

**Constraints**: no help text in code; no change to dock object names, scroll-area structure or saved layout format; no network

**Scale/Scope**: about 23 docks (Studio 2.0), 13 (classic); 67 catalogued panels

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass |
| II Offline deterministic core | Pass: core unchanged (catalogue model from MG-598) |
| III Safe optional integrations | Pass: help and empty states contact nothing; primary actions are existing commands |
| IV Human control / durable workspace | Pass: no new mutation path |
| V Test-first evidence | Pass: red log of test_panel_help before implementation |
| VI Honest claims | Pass: automated checks only; no usability claim |
| VII Provenance/privacy/license | Pass: no new sources (R4-D19/R4-D20 already registered) |

Re-check after design: unchanged (pass).

## Project Structure

```text
specs/599-mg-599-panel-help-and-empty-states/  plan.md research.md data-model.md quickstart.md contracts/panel-help-contract.md checklists/ tasks.md
src/gui/panel_help.h, src/gui/panel_help.cpp   # NEW PanelHelpHeader, PanelScrollArea, empty-state table, installer
src/gui/mainwindow.cpp                         # classic dock helper creates PanelScrollArea; installer after shell setup
src/gui/studio_shell.cpp                       # shellDock creates PanelScrollArea (one line)
src/gui/composer_tabs.cpp                      # WorkspacePanelHost inserts its panel above the placeholder stretch (unchanged order otherwise)
tests/gui/test_panel_help.cpp                  # NEW
tests/shell.cmake                              # MG_SOURCE_DIR + RUN_SERIAL for test_panel_help
docs/round4/ux/panel-help.md                   # component API for MG-596/597/605, rules, limits
```

## Interfaces

See [contracts/panel-help-contract.md](contracts/panel-help-contract.md).

```cpp
namespace mg::gui {
class PanelHelpHeader : public QFrame {           // objectName "panelHelpHeader"
    Q_OBJECT
public:
    explicit PanelHelpHeader(const QString& catalogueId, QWidget* parent = nullptr);
    QString catalogueId() const; bool known() const;           // known: id found in the catalogue
    QString panelName() const; QString helpText() const;       // catalogue name / help
    void setTabId(const QString& tabCatalogueId);              // "" clears the tab line
    QString tabId() const; QString tabHelpText() const;
    struct EmptyState { QString reason; QString actionLabel; QString actionId; };
    void setEmptyState(const EmptyState& s, MainWindow* w);    // button runs actionId via runWindowCommand
    void clearEmptyState();
    bool emptyStateShown() const; QString emptyReason() const;
    QPushButton* primaryButton() const; QToolButton* helpButton() const;
signals:
    void helpRequested(const QString& catalogueId);            // MG-605 seam (tab id when a tab is current)
};
class PanelScrollArea : public QScrollArea {      // still a QScrollArea; widget() is the panel
public:
    explicit PanelScrollArea(QWidget* parent = nullptr);
    void setHeader(QWidget* header); QWidget* header() const;
};
enum class EmptyKind { Never, NoWorkspace, NoNotes, NoLibrarySongs };
struct EmptyRule { const char* panelId; EmptyKind kind; const char* never; };   // never: reason for Never
const std::vector<EmptyRule>& emptyRules(); const EmptyRule* emptyRuleFor(std::string_view panelId);
void installPanelHelp(MainWindow& w);              // idempotent; attaches headers to all docks
PanelHelpHeader* panelHelpHeader(QDockWidget* dock);
}
```

## Fixture / oracle

The catalogue file from the source tree (`MG_SOURCE_DIR`), parsed in the test; expected header text = catalogue
`help` of the dock's owner (`dock:<name>`, else the item covering `dock:<name>`); tab text = help of
`tab:<dock>/<key>`. Negative: a dock added at runtime without a catalogue owner gets no header and is reported by the
test helper; a header for an unknown id reports `known() == false` and shows no text.

## Accessibility

Header text label: plain text, word wrap, selectable, accessible name = panel name; help button: accessible name
"Help: <name>", keyboard focusable; empty state: reason label + one button with accessible description equal to the
reason; disabled button carries the command's reason as tooltip and description.

## Complexity Tracking

None.
