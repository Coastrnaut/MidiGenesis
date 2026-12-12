# Contract: content scope for role tools (MG-1227)

## Core (mg_core, Qt-free)
- `enum class ContentScope { LiteralNotes, StatisticsOnly }`; `contentScopeName()` -> `literal_notes|statistics_only`;
  `contentScopeFromName()` accepts those names and the CLI spellings `literal-notes|statistics-only`.
- `kNoteEventParams` = {(`song.read`, `include_score`)}: removed from the offered optional parameters under
  StatisticsOnly, and dropped by the workspace handler if present.
- `kNoteEventTools` = {`song.notes`, `song.plan`, `song.motifs`}; `offeredUnderScope(tool, scope)` is false only for a note-event tool under
  StatisticsOnly.
- `RoleToolSession::clientTools` skips entries not offered under `policy().contentScope`.

## MCP workspace binding
- `buildRoleClientTools(registry, role, song, run, scope = ContentScope::LiteralNotes)` skips the same entries.

## Studio CLI `studio role run`
- param `content_scope` (string enum `literal-notes|statistics-only`, default `literal-notes`); other values:
  `studio.usage.content_scope`, exit 2, nothing sent.
- result field `content_scope` (`literal_notes|statistics_only`).

## Privacy summary
- `PrivacySummaryInput::statisticsOnlyRoleTools`; when true and the provider sends, one statement
  `{id: content_scope, sent: false, text: "Role tools share statistics only: note events (song.notes), the plan text (song.plan), motifs (song.motifs) and the full score are not offered to the model."}`
  directly after `score_context`. Default: no statement, text unchanged.

## Tool loop (unchanged)
- A call to any withheld tool (`song.notes`, `song.plan`, `song.motifs`) under statistics only is a call to a tool that was not offered: failure `tool.unknown`, no
  handler runs, the loop stops, nothing is resent.
