# Research: Every question of the merge window has a command option

## The window's questions

Read in `src/gui/merge_dialog.cpp`: the source (combo), the scope (whole song, active track, bar range), the first and last bar, one choice per conflict (keep current, take incoming, take base; default keep current), and the Merge button. The window's bar range is `[barToTick(min-1), barToTick(max))` on the current version's time map with chords and sections; its track scope is the active track's number.

## Where the answers go

- **Decision**: into `MergeActionRequest`, resolved inside `runMergeAction` with `conflictRows` and `resolveConflicts`.
- **Rationale**: both command lines and the MCP tools share this action (MG-690); the window uses `resolveConflicts` too, so the answered merge is the window's merge.
- **Alternatives considered**: parsing and resolving in each command line (two copies of the rule).

## Unanswered conflicts

- **Decision**: answers are applied only when every conflict has one (named or `*`); otherwise nothing is resolved and the existing refusal (`ws.merge.conflicts`, exit 7) stands, with `answered` in the report. Unknown or duplicate keys and choices not allowed for a row are refused with `ws.merge.resolution` before anything is written.
- **Rationale**: `resolveConflicts` needs exactly one answer per conflict; a half-answered merge must not be stored.

## Option names

- **Decision**: `--track ID`, `--bars FROM-TO`, `--answers KEY=CHOICE,...` (with `*`).
- **Rationale**: the keys and choice names are the ones the report and the conflict contract already print (`note:42`, `keep_current`), so a dry run tells the person what to type.

## Promotion and MCP

- **Decision**: not changed (see the spec's clarifications).

## Chart path and Music lane

- **Decision**: no effect; neither merges workspace versions.
