# Contract: the note on every surface

`midigenesis mgl compile PLAN` and `midigenesis mgl validate PLAN` print the note in their usual diagnostic line on stderr
(`PLAN:LINE:COL: note: [mgl.compile.setting_silences] ...`); `--json` forms carry it in `diagnostics` with severity
"note". MCP `mgl_validate` and the studio's check get it from the same shared check. Exit codes unchanged.
