# Panel help and empty states (MG-599)

Every panel of both shells starts with one line, "<panel name>: <what it is for and when you need it>", taken from
the MG-584 catalogue [ia-catalogue.json](ia-catalogue.json) (the item's `help` text, verbatim). A help button sits
next to it. Tabbed panels (AI composer, Compare candidates, AI providers, Roles) add a second line for the current
tab. When a panel has nothing to show, a guided empty state says why and offers at most one primary action that runs
an existing command. No help text is written in code: the catalogue is embedded in the program at build time, and
CTest `test_panel_help` fails when a panel has no help, when its text differs from the catalogue file, or when a
catalogued panel has no empty-state classification.

## Component for other features (MG-596/597 Panels tab, MG-605 panel reference)

```cpp
#include "panel_help.h"
auto* help = new mg::gui::PanelHelpHeader(QStringLiteral("tab:dockComposer/approvals"), parent);
help->helpText();   // catalogue help, verbatim; help->known() is false for an unknown id (no text shown)
help->setTabId(QStringLiteral("tab:dockComposer/brief"));   // optional current-tab line ("" clears it)
connect(help, &mg::gui::PanelHelpHeader::helpRequested, this, [](const QString& catalogueId) { /* open its reference entry */ });
```

Child object names: `panelHelpText`, `panelHelpTabText`, `panelHelpButton`, `panelHelpEmpty`,
`panelHelpEmptyReason`, `panelHelpPrimary`. The help button is keyboard reachable and named "Help: <panel>". Until
MG-605 exists, it shows the help as a What's-this popup and emits `helpRequested` with the catalogue id (the current
tab's id when a tab is shown).

Docks hold a `PanelScrollArea`. It is still a `QScrollArea` whose `widget()` is the panel, so object names, saved
layouts and the MG-402/MG-534 structure are unchanged. The header sits in a strip above the scrolled panel and stays
visible while the panel scrolls. `installPanelHelp(MainWindow&)` attaches a header to every dock whose catalogue
owner is known (the `dock:<name>` item, or the item that covers it, for example AI setup for the classic Models
dock). Studio 2.0 placeholder docks left behind by MG-399 are skipped. `panelHelpHeader(QDockWidget*)` returns a
dock's header.

## Empty states

| Condition | Panels (catalogue ids in `emptyRules()`) | Reason shown | Primary action |
|---|---|---|---|
| No song workspace open | AI activity, Compare tabs, Roles views (except the catalogue), workspace-hosted AI composer tabs (approvals, plan editor, run controls, ...), prompt history, offline fallback, cost and tokens | No song workspace is open, so there is nothing to show yet. | New song... (else Open...) |
| The song has no notes | Tracks, Chords, Quality, Variations, Evaluation, Track mixer, lanes, Context inspector, Section inspector, Track manager, Region locks | The song has no notes yet. | Compose... |
| No stored songs | Library | No songs are stored on this computer yet. | New song... |
| Never empty (reason recorded) | Generators, Sound, Instrument browser, MGL plan, AI setup and Provider studio, Brief, Templates, Plan card, Composer session and workbench, Compose with AI steps, Jobs and Notifications (an empty list is normal), Role catalogue, Arrangement templates, the AI composer container | - | - |

The button follows the command's availability. When the command is disabled, the button is disabled too, and its
tooltip and spoken description give the reason. Empty states update when the song changes, when a song workspace is
opened, and when the tab changes. Nothing is stored and nothing is contacted.

## Limits

- These are automated, offscreen checks only. No usability study was run (owner decision), and nothing was measured.
- Roles views other than the catalogue exist only when a song session is open. Their help is resolved the same way
  (by the `roleView` page property), but `test_panel_help` checks only the tabs present in a fresh window (29 tabs
  in Studio 2.0).
- Region locks, arrangement templates, timeline comparison and the AI work overlay are not placed in a dock yet.
  Their rules exist, and MG-596 must give them a `PanelHelpHeader` when it places them.
