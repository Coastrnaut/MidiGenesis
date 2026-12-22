# Contract: palette history (MG-2789, extends specs/401-mg-401-command-palette/contracts/palette-contract.md)

- Storage key: `palette/history` in the window's per-user settings file; value: `v1;r=<ids>;u=<id>:<n>,...`.
- Written only when an entry runs from the palette. Opening, typing, selection moves and Escape write nothing.
- Invalid or unknown-version value: treated as empty; overwritten on the next run.
- `searchPalette(entries, query, history)`:
  - empty query: available first; then entries in `history.recent` order; then use count descending; then menu order.
  - non-empty query: available first; then MG-401 score descending; then use count descending; then menu order.
  - With an empty history the result equals `searchPalette(entries, query)` (MG-401/MG-598 order).
- Focus: after a Panel entry opens, focus is inside the opened panel's widget; Command and Setting entries keep MG-598 behaviour.
- Nothing is sent; no song state changes.
