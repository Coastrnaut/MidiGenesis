# Research: MG-3667

- **Decision**: twists are sheet data (variant table and rule), not a run-time edit. **Rationale**: the sheet hash then covers them, and a changed table is a different sheet. **Alternatives**: a separate twist file per run (rejected: a second input to hash and keep in step); editing prompts after assembly (rejected: the harness gap this closes).
- **Decision**: mod rule over the brief's number, with an explicit map of D entries. **Rationale**: reproduces the harness rule (number mod 4, remainder 0 = none) exactly and makes "none" explicit. **Alternatives**: a fixed "remainder 0 = none" rule (rejected: less general).
- **Decision**: seeded rule from the brief seed and the sheet hash with splitmix64. **Rationale**: the same generator MG-3653 documents; portable; independent of pool order.
- **Decision**: `<<TWIST>>` only in the template. **Rationale**: the system text stays the same for every song of a sheet, which keeps the prompt cache shared across songs.
