# Data model: MG-598 Command palette

## IaItem (read-only, from the catalogue)

| Field | Source key | Notes |
|---|---|---|
| id | `id` | `action:actionUndo`, `dock:dockTracks`, `tab:dockComposer/approvals`, `panel:RegionLockPanel`, `dialog:...`, `menu:...` |
| kind | `kind` | dock, tab, page, area, dialog, menu, action, panel |
| shells | `shells` | studio2 and/or classic |
| name | `name` | entry label for panels and settings items |
| help | `help` | the description (at most 200 characters) |
| keys | `keys` | keyboard path text from the catalogue (dialog-to-command matching) |
| homeType / homeTarget | `home.type` / `home.target` | settings sections: ai, audio_midi, appearance, keyboard, advanced |
| panelsGroup | `panels_group` | unused here (MG-597/MG-599) |
| covers | `covers` | inventory ids covered by this item |
| reachableToday | `reachable_today` | false: not placed in the window yet |

Validation: parse fails (error `shell.catalogue.parse`) on invalid JSON, missing `items`, or an item without id or kind.

## PaletteEntry (built at open time; nothing stored)

| Field | Meaning |
|---|---|
| kind | Command, Panel, Setting |
| id | command id for commands and settings commands; catalogue id for panels and settings items |
| category | top menu name ("Edit"), "Open panel", or "Settings" |
| label | live command label (commands, settings commands) or catalogue name |
| description | catalogue help of the owner item; empty only for uncatalogued live commands |
| keyPath | live keyboard path (key map) when the entry runs a command |
| catalogueId | owner item id (empty when uncatalogued) |
| section | settings section id (Settings only) |
| commandIds | inventory command ids this entry reaches |
| available / reason | live command state, or panel route reason |
| aliases | MG-401 aliases plus covered command labels |

Rules: one entry per command id; panel entries absorb their covered commands; settings items that are transient dialogs
(QFileDialog, QMessageBox, QInputDialog) and menu items are not entries; retired items are not required.

## CataloguePalette

`entries`, `missing` (inventory commands of the shell with no entry), `uncatalogued` (live commands without a catalogue
owner; informational).
