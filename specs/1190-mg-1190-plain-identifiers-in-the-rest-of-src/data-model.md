# Data Model: Plain identifiers in the rest of src/

## Kept line (`evidence/kept-lines.tsv`)

Same format as MG-1189: `path`, `line`, `reason` (`persisted`, `test-name`, `dated-path`, `other-meaning`, `plan-id`),
`owner` (`MG-1165`, `MG-1195` or `-`), sorted by path then line.

## Command name row (`evidence/commands-before.txt`, `commands-after.txt`)

One sorted line per name: `<program> <command>`, `<program> <command> --<option>`, `mcp <tool>`. The two files must be
identical.
