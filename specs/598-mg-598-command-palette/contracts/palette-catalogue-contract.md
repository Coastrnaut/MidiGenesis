# Contract: catalogue-driven command palette (MG-598)

## Building

`buildCataloguePalette(catalogue, shell, live, panelReason)`:

1. Inventory commands C(shell) = ids of `action:` items in the shell and `action:` ids in `covers` of non-retired items
   in the shell, minus retired action items.
2. For every live command L (palette itself excluded by the caller):
   - owner O = item `action:L.id` if present, else the first non-retired covering item in the shell.
   - O is a panel kind (dock, tab, panel): L is absorbed into O's panel entry (commandIds += L.id, aliases += L.label).
   - O homed in settings: one Setting entry (id L.id, label L.label, category "Settings", section O.homeTarget,
     description O.help, keyPath L.keyPath, availability L).
   - otherwise one Command entry (category L.topMenu, description O.help or empty, availability L); no owner: also
     listed in `uncatalogued`.
3. For every non-retired panel item P in the shell: one Panel entry (id P.id, label P.name, category "Open panel", or
   "Settings" with section when homed in settings; description P.help; available when panelReason(P) is empty).
4. For every non-retired settings item S in the shell that is a dialog (not transient) and is not an action: one
   Setting entry (id S.id, label S.name, section S.homeTarget, description S.help).
5. `missing` = C(shell) minus the union of all entries' commandIds (a Command or Setting entry for L has
   commandIds = {L.id}).
6. Order: commands in live order, then panels, then settings items, catalogue order; `order` field is that index.

## Searching

MG-401 ranking classes unchanged; additions: category word prefix scores as menu word (400); description word prefix
scores `kScoreDescription` = 300; in-order letters still 100..199. Available before unavailable.

## Running

- Command: dispatcher command (source search) when registered, else `QAction::trigger`.
- Panel: panel route(catalogueId). Default: trigger the first covered live command; else show the dock; else select the
  tab (property `mgTab` or `roleView`) in its dock and show it; else show the dock of a covered dock id; else find the
  panel class. Unavailable reason when none resolves: "This panel is not placed in this window yet."
- Setting: settings route(section, catalogueId). Default: an action runs as its command; a dialog runs the action item
  with the same `keys` in the same shell; a panel opens through the panel route; otherwise the section fallback (ai:
  AI setup panel; audio_midi: Sound panel; keyboard: keyboard shortcuts; advanced: storage clean-up; appearance: none).
- Unavailable entries never run; the status line repeats the reason.

## Display

Row text: `<category>: <label>  -  <description>  -  <keys>` (+ `  -  Unavailable: <reason>`). Spoken text:
`<category>: <label>, <description>, keys <keys>[, unavailable: <reason>]`.

## Drift test (test_palette_catalogue)

For both shells, against the source-tree file: 0 missing; every entry with a catalogueId has description == that
item's help; every panel item and every non-transient settings dialog/action of the shell has an entry; embedded text
== file text; uncatalogued live commands printed (not failing; MG-584's checker owns catalogue coverage).
