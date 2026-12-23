# Contract: located facts (MG-4291)

Extends `specs/747-mg-747-critique-check-studio-command-mcp-tool-and-comme/contracts/critique-check.md`. Labels, reasons, exit codes and form names do not change.

- `studio critique check --input SONG --json`: every entry of `result.facts.facts` with kind `located` also holds `first_bar`, `last_bar` and, for a track finding, `track`.
- `studio critique check --facts FILE` and `evaluate.critique_support`: the three members are optional in a given fact. Limits of the tool: bars 1 to 100000, track up to 128
  characters. A fact without them is judged by its section.
- `--sources`: `first_bar` and `last_bar` are those of the finding. The sentence reads "bar 7 (B)" for one bar, "bars 5-8 (B)" for several, and "bars 1-8 (from A)" for a
  finding that goes beyond the section it starts in.
