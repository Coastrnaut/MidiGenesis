# Data model: MG-597 (view state only, nothing stored)

## Anchor
| Field | Source |
|---|---|
| id | catalogue item id (`dock:`, `tab:<dock>/<tab>`, `panel:<Class>`) |
| group | catalogue `panels_group` (8 groups, catalogue order) |
| name, purpose, help | catalogue |
| dock, tab | `mg::shell::panelRefForItem` |

## Held panel (at most one)
`heldFrom` (dock), `held` (its content), `placeholder` (in the dock), `current` (anchor id).

## States
- Studio (default) <-> Panels: Ctrl+Tab, tab click, page keys (to Studio), show commands (to Studio).
- Panel: on page -> held (open in Panels) -> on page (show from page, open another, Reset layout, window closed).

## Studio docks while Panels is in front
`studioDocks_`: names of docks open when Studio was left; shown again on return.
