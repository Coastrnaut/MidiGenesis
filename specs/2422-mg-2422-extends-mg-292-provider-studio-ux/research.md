# Research: MG-2422

## R1. Where keyboard paths come from
- Decision: the IA catalogue (`IaItem::keys`, ia_catalogue.h) is the single source; journey steps hold catalogue ids.
- Rationale: MG-584/598/599 already read it for the palette and panel help; duplicating key text would drift.
- Alternatives: keys inside the journey table (rejected: two sources).

## R2. What counts as a keyboard path
- Decision: a keys text is a keyboard path when every comma-separated part is a key chord (`Ctrl+K`, `Alt+F`, `Space`,
  `Enter`) or a quoted/plain word typed into a named field after a palette or dialog chord; any part containing
  "click", "drag", "hover" or "mouse" (ASCII case-insensitive) is a pointer path. "none (retired)" is no path.
- Alternatives: requiring shortcuts only (rejected: the palette route is the documented keyboard route for panels).

## R3. Provider studio route
- Decision: "Ctrl+K, Provider studio, Enter"; the palette opens panels and tabs by name (palette_routes.cpp:221).
  The window walk of the GUI split confirms it live.

## R4. Menu-bar clash
- Decision: menu-bar keys are the `menu:*` items whose keys are a single `Alt+<letter>` (File F, Edit E, Generate G,
  Tools T, Transport N, View V, Help H). A start-screen mnemonic or a step's own Alt access key equal to one fails.
  "Compose offline" is Alt+O: no clash.

## R5. Action count
- Decision: count per R2 parts: start (Alt+O) 1, palette (Ctrl+K, text, Enter) 3, reading the status 0 (focus lands on the studio),
  new song (Ctrl+1, Tab) 2, generate (description, Ctrl+Enter) 2, play (Alt+N, P) 2, save (Ctrl+S, file name, Enter) 3,
  export (Alt+X, folder, Enter) 3 = 16 <= 16 (corrected 2026-12-25 after the walk in the real window).

## R6. Offline words
- Decision: `connectionStateText(OfferMode::Offline, "", false, "")` must say the studio is offline in words and contain
  no percentage; the provider-studio status step's announcement is the MG-292 offline status ("nothing is contacted").
