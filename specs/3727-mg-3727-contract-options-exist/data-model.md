# Data model: MG-3727

- **Command line**: contract (path relative to --specs), line (1-based), command, options[].
- **Finding**: contract, tool (`mg_evidence`), command, option (`-` for an unknown command), line.
- **Known entry**: contract, command, option, reason (text after the third tab).
- **Result** `mg.evidence.contract_options/1`: contracts, lines, raw_lines, findings, known, stale (arrays of objects).
