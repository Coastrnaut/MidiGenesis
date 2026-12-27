# Contract: located facts (MG-4291)

Extends `specs/747-mg-747-critique-check-studio-command-mcp-tool-and-comme/contracts/critique-check.md`. Labels, exit codes and form names do not change. Two reasons are new.
`track_without_place`, with the label `not_checkable`: a sentence names a track, but no bars and no section. Its source has no fact and reads "The statement names a track but no bars or
section, so it is not clear which value it means."
`no_finding_at_place`, with the label `unsupported`. The source of such a sentence has no fact and reads "The critic has no finding at this place, so the value could not be compared."

- `studio critique check --input SONG --json`: every entry of `result.facts.facts` with kind `located` also holds `first_bar`, `last_bar` and, for a track finding, `track`.
- `studio critique check --facts FILE` and `evaluate.critique_support`: the three members are optional in a given fact. Limits of the tool: bars 1 to 100000, track up to 128
  characters. A fact without them is judged by its section.
- `--sources`: `first_bar` and `last_bar` are those of the finding. The sentence reads "bar 7 (B)" for one bar, "bars 5-8 (B)" for several, and "bars 1-8 (from A)" for a
  finding that goes beyond the section it starts in.
- A critic report (`studio critique run`, `studio critique show`) with `commentary_check` or `diff_check` also holds `checker_version`: 2. A report with one of them and without
  `checker_version` was made by version 1; it is shown as it was stored. A report without checked text has no version; a comment with the state `unchecked` is not checked text.
- `studio critique check`, `evaluate.critique_support`, `studio critique rates` and `studio critique consistency` hold `checker_version`: 2 in every answer.
