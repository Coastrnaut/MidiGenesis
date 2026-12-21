# Contract: left-key warning

- `relationReportText` ends with one line `warning: <text>` when a note qualifies; otherwise its text is unchanged.
- `studio edit apply`: `warnings[]` of the result gets `op <i>: <text>` for a `transpose` or `move` operation.
- Exit codes, the written notes and the `changed` ids are unchanged.
- No warning: percussion role, channel 10, song without a declared key, unknown scale.
