# Data Model: MG-1227

## ContentScope (orch)
| value | name | meaning |
|---|---|---|
| LiteralNotes (default) | `literal_notes` | every tool of the role's set is offered (today) |
| StatisticsOnly | `statistics_only` | the withheld tools (`song.notes`, `song.plan`, `song.motifs`, `song.propose`) are not offered; drafts are checked without the notes |

CLI spelling: `literal-notes` | `statistics-only` (hyphens map to underscores). Unknown name: no value.

## RoleToolPolicy (orch, existing)
- new field `contentScope` (default LiteralNotes).

## PrivacySummaryInput (ai, existing)
- new field `statisticsOnlyRoleTools` (bool, default false). When true the summary carries statement `content_scope`.

## studio role run result (existing)
- new field `content_scope` (`literal_notes` | `statistics_only`), always present; `tools_offered` counts the filtered list.
