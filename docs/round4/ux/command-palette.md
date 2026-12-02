# Command palette (MG-598)

Ctrl+K (Tools > Command palette) in both shells finds every command, panel and setting by name, music word,
description word or category. The palette is built when it opens from two sources only:

- the live window commands (the MG-527 keyboard action map plus menu commands outside it), with their current
  availability and keyboard path;
- the MG-584 catalogue [ia-catalogue.json](ia-catalogue.json), embedded in the program at build time, for the
  description (the item's help text, verbatim), the category and the panels and settings.

Nothing else holds a list of commands, panels, settings or descriptions, so a menu or catalogue change shows up in the
palette, and CTest `test_palette_catalogue` fails when they disagree.

## Entries

| Kind | Category prefix | Comes from | Runs |
|---|---|---|---|
| Command | its menu ("Edit: Undo") | a live command whose catalogue owner is not a panel and not homed in Settings | the same command as the menu item |
| Open panel | "Open panel: Approvals" | each catalogued dock, dock tab and panel of the shell; absorbs the View > Panels / View > Roles command that shows it | the panel route |
| Settings | "Settings: Dark theme" | commands, panels and dialogs the catalogue homes in a Settings section (transient confirmations and file pickers excluded) | the settings route |

Each row shows the category and name, the catalogue description, the keyboard path and, when the entry cannot run
now, "Unavailable: <reason>". Screen readers hear the same text. An unavailable entry never runs; Enter repeats the
reason. A live command with no catalogue item is still listed without a description (the MG-584 checker owns
catalogue coverage).

## Routes for MG-597 and MG-601

```cpp
CommandPalette* p = window->commandPalette();
p->setPanelRoute([](const QString& catalogueId) { /* e.g. open it in the Panels tab */ return true; });
p->setSettingsRoute([](const QString& section, const QString& catalogueId) { /* open that Settings section */ return true; });
p->resetRoutes();  // back to the defaults
```

Defaults (`src/gui/palette_routes.h`): a panel opens through the command it covers, its dock, its tab inside its dock
(page property `mgTab` or `roleView`), a covered dock or a placed widget of its class; otherwise it is listed as
"This panel is not placed in this window yet." A setting runs its command, opens its panel, runs the command with the
same keyboard path as its dialog, or opens the section's place (AI: AI setup panel; Audio and MIDI: Sound panel;
Keyboard: keyboard shortcuts; Advanced: storage and cleanup).

## Limits

- Checked by automated tests only (offscreen, both shells); no usability study (owner decision).
- Panels the catalogue marks as not placed yet (region locks, arrangement templates, timeline comparison, AI work
  overlay) are listed as unavailable until MG-596 places them.
- Nothing is stored: no recent commands and no ranking by use.
