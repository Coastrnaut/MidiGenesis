# Contract: midigenesis mgl transitions (MG-1973)

`midigenesis mgl transitions <path>... [--json] [--out <file>]`

- Paths: files or folders (recursive `*.mgl`, `*.json`, sorted).
- Exit 0 whatever is found; exit 2 for usage errors (no path, unreadable path, `--out` equal to an input).
- Text: one line per song; songs with none end in "(information)"; final summary line.
- JSON `mg.transition_report/1`: {"schema", "entries":[{"file","status","code"?,"sections","changes":[{"from","to","engines":[...]}],"none"}], "summary":{"songs","with","without","notChecked"}}.
- Writes nothing except `--out`. Tests: `mgl.transition_report`, `cli.mgl_transitions_set`, `cli.mgl_transitions_out_refused`.
