# Contract: groups in `factory cells` (MG-4164, extends MG-3526)

`factory cells --run DIR`: as MG-3526; the line of a cell whose last attempt is an answer after a safety stop adds
`"group":"answered_after_safety_stop"`; an answer of the Claude Code route without a mark whose stream is missing, unreadable or
over 64 MiB, or empty, adds `"group":"safety_stop_unknown"`. Other lines are unchanged.

`factory cells --check FILE [--json]`: as MG-3526. When a group count is above zero the object adds
`"groups":{"answered_after_safety_stop":A,"safety_stop_unknown":U}` and
`"without_groups":{"lines":L,"old":O,"states":{"done":..,"not_run":..,"refused":..,"stopped":..}}`; with `--json` `groups` also holds
`answered_after_safety_stop_cells` and `safety_stop_unknown_cells` (arrays of cell numbers, file order, lengths A and U).
Without a group the output is byte for byte MG-3526's. A `group` of another value: exit 2, `factory.cell_incomplete`, line N,
field `group`. Neither command prints request, reply, system or stream text.
