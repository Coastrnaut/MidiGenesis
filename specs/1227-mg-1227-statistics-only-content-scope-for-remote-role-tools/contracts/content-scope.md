# Contract: content scope for role tools (MG-1227)

## Core (mg_core, Qt-free)
- `enum class ContentScope { LiteralNotes, StatisticsOnly }`; `contentScopeName()` -> `literal_notes|statistics_only`;
  `contentScopeFromName()` accepts those names and the CLI spellings `literal-notes|statistics-only`.
- `kStatisticsOnlyTools`: the allowed tools. `isWithheldTool(tool)` is true for every other name, known or not.
- `kNoteEventTools` = {`song.notes`, `song.plan`, `song.motifs`} and `kFullScoreTools` = {`song.propose`} record why a known
  tool is withheld. `unclassifiedTools(sets)` names the tools of the role sets that are on none of the three lists, or on
  more than one; it must be empty.
- The optional parameters of registry tools that read the song (`song.*`) are not offered under StatisticsOnly; the
  workspace handler passes an empty input on.
- Handles: `song.summary` adds `themes: [{name: theme_N, tracks}]` and `harmonies: [{name: harmony_N, bars, sections}]` in plan
  order. `replace_motif.theme` and `revise_chord.harmony` take these handles only.
- `song.propose_change` with kind `plan`: refused with one fixed sentence (`orch.songtool.change`).
- `entryUnderScope(entry, scope)` -> the entry as offered: nothing for a withheld tool under StatisticsOnly, otherwise the
  entry without the withheld parameters; LiteralNotes returns the entry unchanged.
- `songWithoutNotes(project)`: the copy the draft check and the propose tool use (no notes, controller events, motif
  contents, patches or phrase transforms; each theme is one placeholder note; structure, chords and locks stay).
- `song.check_draft` (kinds transaction, plan) answers `{kind, accepted, issues, regions, note}`; `regions` is a list of
  `{what: notes|track|chords|song, track?, from_bar, to_bar}` (what the change addresses, at most 40); no `footprint`, no
  metrics. `song.propose_change` answers its receipt with `regions` and `checked` instead of `footprint`.
- Issues are general sentences with the codes `orch.songtool.locked` or `orch.songtool.change`.
- `RoleToolSession::clientTools` skips entries not offered under `policy().contentScope`.
- `roleToolGuidance(role, names, scope)` and `studio role run` add the sentence of `statisticsOnlyGuidance`.

## MCP workspace binding
- `buildRoleClientTools(registry, role, song, run, scope = ContentScope::LiteralNotes)` skips the same entries.
- Under StatisticsOnly `song.read` returns `{branch, revision, plan_state, summary}` and `song.history` returns per version
  `{id, sequence, author, planState, createdAt}`; an error of either is one general sentence.

## Studio CLI `studio role run`
- param `content_scope` (string enum `literal-notes|statistics-only`, default `literal-notes`); other values:
  `studio.usage.content_scope`, exit 2, nothing sent.
- result field `content_scope` (`literal_notes|statistics_only`).

## Privacy summary
- `PrivacySummaryInput::statisticsOnlyRoleTools`; when true and the provider sends, one statement
  `{id: content_scope, sent: false, text: "Role tools share statistics only: note events (song.notes), the plan text (song.plan), motifs (song.motifs) and the full score are not offered to the model."}`
  directly after `score_context`. Default: no statement, text unchanged.

## Tool loop (unchanged)
- A call to any withheld tool (`song.notes`, `song.plan`, `song.motifs`, `song.propose`) under statistics only is a call to a tool that was not offered: failure `tool.unknown`, no
  handler runs, the loop stops, nothing is resent.
