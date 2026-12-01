# Data model: MG-538 Shortcut help

| Field | Meaning |
|---|---|
| section | "Commands" (window bindings), "Panel" (panel shortcuts), "Piano roll", "Focus" |
| command | binding label (menu text without '&') or fixed operation text |
| keys | current key in native, translated text; "none" shown when empty |
| path | access-key path from the map (may be empty) |
| id | binding id for live rows; empty for fixed rows |

Derived from the live map on every open and on every `bindingsChanged`; nothing stored. Tooltip hint property
`mgShortcutHint` on actions marks tooltips set by this feature.
