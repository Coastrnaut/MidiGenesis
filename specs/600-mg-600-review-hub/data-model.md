# Data model: MG-600 Review hub

All entities are static, Qt-free tables in `mg::shell` (no persistence except the view preference `ui/review/section`).

## ReviewSection

| Field | Type | Rule |
|---|---|---|
| id | string_view | unique: approvals, proposals, compare, alternatives, analysis, findings, history |
| label | string_view | words shown in the list |
| key | int 1..7 | Alt+key; unique; equals the order |
| purpose | string_view | one line, plain words, at most 200 characters |

## ReviewView

| Field | Type | Rule |
|---|---|---|
| id | string_view | unique across the hub |
| section | string_view | an existing section |
| label | string_view | tab text |
| item | string_view | catalogue id it hosts (for example `dock:dockCompare`) |

## ReviewAction

| Field | Type | Rule |
|---|---|---|
| id | string_view | unique across the hub |
| section | string_view | existing section |
| label | string_view | button text (shown as "[L] label") |
| letter | char A..Z | unique within the section |
| kind | enum | Command (window command by object name), View (shows a view, optional inner tab), Inbox (approval inbox method) |
| target | string_view | command object name, view id, or inbox verb (approve, reject, compare, refresh) |
| subview | string_view | inner tab id for View actions on tabbed hosts (Compare tabs, role views), else empty |
| item | string_view | catalogue id it serves, or empty for helper actions |

## CatalogueRoute (derived)

`reviewRouteFor(itemId)` → section, view or action, steps (1 or 2). Dialog items map to the action or view that opens
them (`dialogRoutes()` table). Every one of the 46 Review catalogue items has exactly one route.
