# Contract: IA catalogue format and checker rules

Consumers: MG-596 (layout), MG-597 (Panels tab), MG-598 (command palette descriptions), MG-599 (panel help), MG-601
(settings), MG-605 (panel reference). They read `docs/round4/ux/ia-catalogue.json` (schema in
[../data-model.md](../data-model.md)) and must not keep their own copy of names, purposes or help text.

## Checker rules (`scripts/ia_catalogue_check.py`)

| Rule | Fails when |
|---|---|
| `orphan` | an inventory id (menu, action, dock, dialog, dock tab) is neither an item id nor in any `covers` |
| `owner` | an inventory control or local shortcut has an owner that is not covered (and is not `central`) |
| `duplicate` | an id appears twice as item id or in `covers` |
| `missing` | `purpose`, `home`, `home.type`, `home.target`, `users`, `frequency`, `task` or `keys` is empty or invalid |
| `home` | home type unknown, studio page / settings section / panels group unknown |
| `group` | a dock, tab or panel item has no valid `panels_group` |
| `view_only` | a primary item has home type `panels`, `palette` or `retire`, or a home target starting with `View >` (routes are secondary paths and are not checked) |
| `help` | non-retired item with empty help, help over 200 characters, or help naming an object id (camelCase identifier or `dock:`/`action:` prefix) |
| `feature` | `moved_by` is not a `#### MG-NNN` heading in docs/round4/round4-plan.md |
| `stale_md` | the committed ia-catalogue.md differs from the rendering |
| `input` | an input file is missing or malformed |

Output: one line per defect, then `ia catalogue: N items, M inventory ids covered, K orphans, D defects`; exit 1 when
K + D > 0.
