# Data model: MG-311 (screens.json)

```text
{ "schema": 1,
  "screens": [ {
     "id": "compose",                      # one of compose, edit, arrange, analyze, history, first-run, recovery
     "title": "Compose workspace",
     "header": "full" | "reduced",
     "workspace": "Compose" | null,
     "regions": { "left": [...], "centre": [...], "right": [...], "bottom": [...] },   # element lists
     "callouts": [ { "n": 1, "target": "<element id>", "action": "...", "result": "...", "capability": "actionSave" | "new:<name>" } ]
  } ] }
```

Element: `{ "id": str, "kind": "panel"|"button"|"list"|"text"|"roll"|"timeline"|"tabs"|"banner", "label": str, "collapse": bool (hidden at 1280, shown as tab) }`.

Rules: callout numbers 1..N contiguous; targets exist; capability exists in capability-map.md or starts with `new:`; header elements are drawn by the renderer from the fixed list (MG-309).
