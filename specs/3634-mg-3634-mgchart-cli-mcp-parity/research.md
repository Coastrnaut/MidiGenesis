# Research: MG-3634

- **Decision**: one hand-written C++ table for the parity map, checked by the test against the registry, the CLI usage
  text and the stdio adapter's source. **Rationale**: a reviewer reads one file; drift fails the test. **Alternatives**:
  generating rows from the registry (would hide CLI-only commands and differences).
- **Decision**: compare normalized outcomes (parsed JSON; MIDI SHA-256; refusal code or text). **Rationale**: CLI
  output carries formatting that is not part of the contract. **Alternatives**: byte equality of stdout (fails on
  whitespace and key order without a behaviour difference).
- **Decision**: the CLI half writes raw stdout/stderr bytes to files (OUTPUT_FILE). **Rationale**: CMake variables are
  decoded with the console code page on Windows (commit 675f7f323). **Alternatives**: OUTPUT_VARIABLE (rejected).
- **Decision**: one shared Qt-free run monitor for `experiment status|cancel|resume`, `chart.experiment` and the studio.
  **Rationale**: one reader of the run record means one answer. A lifecycle controller workspace (`run.json`) is
  answered by the controller's own status/cancel. **Alternatives**: separate readers per surface.
- **Decision**: `midigenesis revisions` stays CLI-only. **Rationale**: pointer moves need the title lease and are never
  offered to a model (MG-3632).
- **Decision**: client paths refused by strict tool schemas (`mcp.tool.invalid_arguments`); chart text that looks like a
  path is parsed as text. **Rationale**: no file access from a model.
