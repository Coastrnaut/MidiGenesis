# Data model: MG-683

- **Journey**: name (`cli` or `mcp`), ordered steps, golden file tests/journeys/r6/goldens/<name>.txt.
- **Step**: name (`a-...`, `b-...`, `m-...`), command or tool, expected exit (0 unless stated), summary fields.
- **Summary line**: `<step> <field>=<value>`; fields only from the deterministic set (research R1).
- **Golden**: the summary lines of one journey, committed; rewritten only with `-DUPDATE_GOLDENS=ON`.
- **Transcript**: `<work>/<journey>-transcript.txt`, per step `step: command` then its summary lines and exit.
