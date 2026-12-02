# Data model: MG-584 Information architecture

## Catalogue (docs/round4/ux/ia-catalogue.json)

Top level: `schema_version` (1), `feature` ("MG-584"), `status` (design text), `studio_pages` (ordered list of
`{id, name, key, purpose}`), `panels_groups` (ordered list of `{id, name, purpose}`), `settings_sections` (ordered
list of `{id, name}`), `items` (list of Item).

## Item

| Field | Type | Rule |
|---|---|---|
| `id` | string | unique; inventory id style: `dock:X`, `action:X`, `dialog:X`, `menu:X`, `tab:dock/tab`, `page:X`, `panel:Class` |
| `kind` | enum | `dock`, `tab`, `page`, `dialog`, `menu`, `action`, `panel` (built panel not hosted today) |
| `shells` | list | subset of `studio2`, `classic` |
| `name` | string | user-facing label |
| `purpose` | string | what it does, one sentence, required |
| `users` | list | subset of `new_user`, `composer`, `producer`, `reviewer`, `developer`; non-empty |
| `frequency` | enum | `every_session`, `sometimes`, `rare` |
| `task` | enum | `create`, `edit`, `arrange`, `review`, `song`, `ai_setup`, `status`, `navigate`, `settings`, `help` |
| `primary` | bool | needed for a primary journey |
| `current` | string | where it is today |
| `home` | object | `{type, target}`; type in `studio`, `contextual`, `settings`, `panels`, `palette`, `retire`; target per type (page id; `page/region`; settings section id; panels group id; `-`; replacement) |
| `panels_group` | string or null | required for kind dock, tab, panel; a `panels_groups` id |
| `routes` | list of string | other ways in (menus, keys, palette); informative |
| `keys` | string | keyboard path (shortcut or mnemonic path), required ("none" allowed only for dialogs opened by a command) |
| `help` | string | user help text, <= 200 characters, no object ids; may be empty only when home is retire |
| `moved_by` | string | Round 4 feature id with a heading in docs/round4/round4-plan.md |
| `covers` | list | further inventory ids represented by this item (e.g. the action that shows a dock, MG-399 placeholders) |
| `reachable_today` | bool | false for built panels that no menu opens |

## Coverage relation

Inventory id set I = menus, actions, docks, dialogs of inventory.json; `action:`/`dock:` ids from the static scan;
`tab:` ids from the dock tab tables. Covered set C = item ids plus all `covers`. Orphans = I - C. Controls and local
shortcuts: owner part (`control:<owner>/...`, `shortcut:<owner>/...`) must map to a covered dock or dialog, or be
`central`.
