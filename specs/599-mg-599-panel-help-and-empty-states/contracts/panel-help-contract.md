# Contract: panel help header and empty states (MG-599)

## Component (for MG-596/597 Panels-tab anchors and MG-605)

```cpp
auto* h = new mg::gui::PanelHelpHeader(QStringLiteral("tab:dockComposer/approvals"), parent);
// h->panelName() == catalogue name; h->helpText() == catalogue help (verbatim); h->known()
connect(h, &mg::gui::PanelHelpHeader::helpRequested, ...);   // catalogue id of the panel (or current tab)
```

Child object names: `panelHelpText` (QLabel "<name>: <help>"), `panelHelpTabText` (QLabel, hidden without a tab),
`panelHelpButton` (QToolButton "?"), `panelHelpEmpty` (QFrame), `panelHelpEmptyReason` (QLabel),
`panelHelpPrimary` (QPushButton).

## Installer

`installPanelHelp(MainWindow&)` (called once after the window and its shell are built; idempotent):

1. For every `QDockWidget` of the window whose widget is a `PanelScrollArea`: skip Studio 2.0 consolidated placeholder
   docks; owner = catalogue owner of `dock:<objectName>` in the window's shell; if found, create a header for the
   owner and set it on the scroll area; otherwise no header (the test reports the dock).
2. Tabbed docks: the first `QTabWidget` inside the panel that has a page with `mgTab` or `roleView`; on
   `currentChanged` and on show the header's tab id becomes `tab:<dock>/<key>`.
3. Empty state: evaluated for the current target (tab id if set, else the dock owner) on `StudioDocument::changed`,
   `projectOpened`, tab changes and show; rule per data-model.

## Test (test_panel_help)

Both shells: every dock (minus placeholders) has a header; header help == source-file catalogue help of its owner;
for every tab page present, selecting it makes the tab line equal to the catalogue help of `tab:<dock>/<key>`; every
catalogued panel id has exactly one empty rule; with no song, the Approvals tab (Studio 2.0) and the Tracks dock show
an empty state with a reason and at most one button; with a song with notes, the Tracks empty state is gone; the help
button is focusable, named, and emits `helpRequested` with the id; a header for an unknown id is `known() == false`
with no text; dock widgets are still `QScrollArea`s holding their panels.
