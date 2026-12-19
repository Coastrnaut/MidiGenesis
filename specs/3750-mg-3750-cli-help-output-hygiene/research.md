# Research: MG-3750

- **Decision**: The command help block is cut from the one general usage text (lines starting `  midigenesis CMD ` and
  their six-space continuation lines). **Rationale**: one source of truth; no second copy to drift. **Alternatives**:
  per-command help strings (rejected: duplicate text).
- **Decision**: `--help` gives the command block for every command in the general option table; wrong calls print the
  block on stderr only for the listed commands. **Rationale**: help is harmless everywhere; changing the wrong-call
  stream of other commands is outside scope. **Alternatives**: all commands (rejected: wider test impact).
- **Decision**: JSON results printed with `dump(2)`. **Rationale**: every consumer (review scripts, MCP parity check)
  parses the whole stdout; indentation does not change values. Checked: chart_review.py, morph.py, catalog_review.py,
  experiment.py, chart_cli_parity_check.cpp read whole-document JSON.
- **Decision**: With `--out`, `source` is dropped and `out` added. **Rationale**: the file holds the bytes and
  `source_sha256` names them; consumers that pass `--out` read the file (chart_review.py, morph.py).
- **Decision**: midi-export warnings on the funk fixture stay on stderr. **Rationale**: they are chart diagnostics, not
  noise (spec Edge Cases); AC-2's planted runs are extract, write, morph, replace and list, which are already quiet.
- Measured before (slot binary): chart-morph --catalog 126154-byte line; chart-write --out 13253; chart-extract 6301.
