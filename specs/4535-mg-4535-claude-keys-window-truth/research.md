# Research: MG-4535

- **Decision**: say what governs instead of wiring the ring into the studio. **Rationale**: the AC asks for truth; wiring is a capability change (Assumptions).
  **Alternative**: route studio sends through the ring (new id, money path change).
- **Decision**: no characters and no fingerprint. **Rationale**: the label and the line number identify a key within the user's own file; a short hash narrows
  a guess. **Alternative**: SHA-256 prefix (still derived from the secret).
- **Decision**: the summary facts in mg_core. **Rationale**: testable without a window; the date logic is plain. **Alternative**: compute in the panel.
